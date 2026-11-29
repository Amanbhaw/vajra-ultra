#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>
#define DEDUP_SLOTS 2048
typedef struct { uint64_t hash; size_t offset; size_t len; int used; } DedupEntry;
static inline uint64_t fnv1a_hash64(const char* s, size_t len) {
    uint64_t h = 14695981039346656037ULL;
    for (size_t i = 0; i < len; i++) { h ^= (uint8_t)s[i]; h *= 1099511628211ULL; }
    return h;
}
static int dedup_check(DedupEntry* t, const char* buf, size_t off, size_t len) {
    uint64_t h = fnv1a_hash64(&buf[off], len);
    size_t idx = (size_t)(h & (DEDUP_SLOTS - 1));
    for (int p = 0; p < 16; p++) {
        size_t slot = (idx + (size_t)p) & (DEDUP_SLOTS - 1);
        if (!t[slot].used) { t[slot].used = 1; t[slot].hash = h; t[slot].offset = off; t[slot].len = len; return 0; }
        if (t[slot].hash == h && t[slot].len == len) {
            if (memcmp(&buf[t[slot].offset], &buf[off], len) == 0) { return 1; }
        }
    }
    return 0;
}
static size_t encode_utf8(uint32_t cp, char* d, size_t cap) {
    if (cp <= 0x7F) { if (cap < 1) { return 0; } d[0] = (char)cp; return 1; }
    if (cp <= 0x7FF) { if (cap < 2) { return 0; } d[0]=(char)(0xC0|((cp>>6)&0x1F)); d[1]=(char)(0x80|(cp&0x3F)); return 2; }
    if (cp <= 0xFFFF) { if (cap < 3) { return 0; } d[0]=(char)(0xE0|((cp>>12)&0x0F)); d[1]=(char)(0x80|((cp>>6)&0x3F)); d[2]=(char)(0x80|(cp&0x3F)); return 3; }
    if (cp <= 0x10FFFF) { if (cap < 4) { return 0; } d[0]=(char)(0xF0|((cp>>18)&0x07)); d[1]=(char)(0x80|((cp>>12)&0x3F)); d[2]=(char)(0x80|((cp>>6)&0x3F)); d[3]=(char)(0x80|(cp&0x3F)); return 4; }
    return 0;
}
static size_t decode_entity(const char* h, size_t pos, size_t end, char* ob, size_t oc, size_t* w) {
    *w = 0;
    size_t scan = pos + 1;
    size_t lim = (pos + 14 < end) ? (pos + 14) : end;
    while (scan < lim && h[scan] != ';' && h[scan] != '<' && !isspace((unsigned char)h[scan])) { scan++; }
    if (scan >= lim || h[scan] != ';') { if (oc >= 1) { ob[0] = '&'; *w = 1; } return pos + 1; }
    size_t el = scan - (pos + 1);
    const char* e = &h[pos + 1];
    uint32_t cp = 0;
    if (el == 3 && strncmp(e, "amp", 3) == 0) { cp = '&'; }
    else if (el == 2 && strncmp(e, "lt", 2) == 0) { cp = '<'; }
    else if (el == 2 && strncmp(e, "gt", 2) == 0) { cp = '>'; }
    else if (el == 4 && strncmp(e, "quot", 4) == 0) { cp = '"'; }
    else if (el == 4 && strncmp(e, "apos", 4) == 0) { cp = '\''; }
    else if (el == 4 && strncmp(e, "nbsp", 4) == 0) { cp = ' '; }
    else if (el == 5 && strncmp(e, "mdash", 5) == 0) { cp = 0x2014; }
    else if (el == 5 && strncmp(e, "ndash", 5) == 0) { cp = 0x2013; }
    else if (el == 5 && strncmp(e, "rsquo", 5) == 0) { cp = 0x2019; }
    else if (el == 5 && strncmp(e, "rdquo", 5) == 0) { cp = 0x201D; }
    else if (el == 5 && strncmp(e, "ldquo", 5) == 0) { cp = 0x201C; }
    else if (el == 6 && strncmp(e, "hellip", 6) == 0) { cp = 0x2026; }
    else if (el >= 2 && e[0] == '#') {
        if (e[1] == 'x' || e[1] == 'X') { cp = (uint32_t)strtoul(e + 2, NULL, 16); }
        else { cp = (uint32_t)strtoul(e + 1, NULL, 10); }
    }
    if (cp > 0) { *w = encode_utf8(cp, ob, oc); }
    else if (oc >= 1) { ob[0] = ' '; *w = 1; }
    return scan + 1;
}
static inline int is_delim(char c) { return (c == '>' || c == '/' || isspace((unsigned char)c)); }
static size_t parse_tag(const char* h, size_t pos, size_t end, char* out, size_t cap, int* close) {
    *close = 0;
    if (pos < end && h[pos] == '/') { *close = 1; pos++; }
    while (pos < end && isspace((unsigned char)h[pos])) { pos++; }
    size_t n = 0;
    while (pos < end && !is_delim(h[pos])) { if (n + 1 < cap) { out[n++] = (char)tolower((unsigned char)h[pos]); } pos++; }
    out[n] = '\0';
    return pos;
}
static int is_skip(const char* t, int* heavy) {
    if (strcmp(t,"script")==0||strcmp(t,"style")==0||strcmp(t,"svg")==0) { *heavy=1; return 1; }
    if (strcmp(t,"nav")==0||strcmp(t,"footer")==0||strcmp(t,"header")==0||strcmp(t,"aside")==0||strcmp(t,"noscript")==0) { *heavy=0; return 1; }
    return 0;
}
static int is_heading(const char* t) { return (t[0]=='h' && t[1]>='1' && t[1]<='6' && t[2]=='\0'); }
static int is_block(const char* t) {
    return (strcmp(t,"p")==0||strcmp(t,"div")==0||strcmp(t,"br")==0||strcmp(t,"hr")==0||strcmp(t,"li")==0||strcmp(t,"tr")==0||strcmp(t,"td")==0||strcmp(t,"th")==0||strcmp(t,"section")==0||strcmp(t,"article")==0||strcmp(t,"blockquote")==0||is_heading(t));
}
static int is_boiler(const char* line, size_t len, size_t lc, int in_prose, int heading) {
    if (len == 0) { return 1; }
    if (strncmp(line,"Jump to content",15)==0||strncmp(line,"Main menu",9)==0||strncmp(line,"Toggle the table",16)==0||strncmp(line,"This article has multiple issues",32)==0||strncmp(line,"Learn how and when to remove",28)==0||strncmp(line,"Cookie ",7)==0) { return 1; }
    if (heading) { return 0; }
    char last = line[len - 1];
    int se = (last=='.'||last=='!'||last=='?'||last==')');
    if (in_prose > 0 && len >= 35) { return 0; }
    if (se && len >= 45) { return 0; }
    double lr = (double)lc / (double)len;
    if (lr > 0.65 && !se) { return 1; }
    if (len < 20 && !se) { return 1; }
    return 0;
}
static void commit(char* out, size_t oc, size_t* op, size_t* bs, size_t* btc, size_t* blc, int* ls, int* ln, int in_prose, int heading, int dedup, DedupEntry* dt) {
    if (*op <= *bs) { return; }
    while (*op > *bs && out[*op - 1] == ' ') { (*op)--; }
    size_t bl = *op - *bs;
    if (bl >= 6 && memcmp(&out[*op - 6], "[edit]", 6) == 0) {
        *op -= 6;
        while (*op > *bs && out[*op - 1] == ' ') { (*op)--; }
        bl = *op - *bs;
    }
    if (is_boiler(&out[*bs], bl, *blc, in_prose, heading)) { *op = *bs; }
    else if (dedup && bl > 24) { if (dedup_check(dt, out, *bs, bl)) { *op = *bs; } }
    if (*op > *bs && *op < oc - 1) { out[(*op)++] = '\n'; *ln = 1; *ls = 1; }
    *bs = *op; *btc = 0; *blc = 0;
}
size_t vajra_extract_clean_rag(const char* html, size_t hl, char* out, size_t oc, int dedup) {
    if (!html || !out || oc < 2) { return 0; }
    DedupEntry* dt = calloc(DEDUP_SLOTS, sizeof(DedupEntry));
    if (!dt) { return 0; }
    int skip_depth = 0, skip_script = 0; size_t skipped = 0;
    int in_link = 0, in_pre = 0, in_prose = 0, in_heading = 0, ls = 1, ln = 1;
    size_t op = 0, bs = 0, btc = 0, blc = 0, i = 0;
    while (i < hl && op < oc - 4) {
        if (i+3 < hl && html[i]=='<' && html[i+1]=='!' && html[i+2]=='-' && html[i+3]=='-') {
            i += 4;
            while (i+2 < hl) { if (html[i]=='-'&&html[i+1]=='-'&&html[i+2]=='>') { i += 3; break; } i++; }
            continue;
        }
        if (html[i] == '<') {
            char tag[32]; int close = 0;
            parse_tag(html, i + 1, hl, tag, sizeof(tag), &close);
            i++;
            char q = 0;
            while (i < hl) {
                char tc = html[i];
                if (q) { if (tc == q) { q = 0; } }
                else { if (tc=='"'||tc=='\'') { q = tc; } else if (tc=='>') { i++; break; } }
                i++;
            }
            int heavy = 0;
            if (is_skip(tag, &heavy)) {
                if (!close) { if (skip_depth==0) { skip_script=heavy; skipped=0; } skip_depth++; }
                else if (skip_depth>0) { skip_depth--; }
                continue;
            }
            if (skip_depth > 0) { continue; }
            if (strcmp(tag,"a")==0) { if (!close) { in_link++; } else if (in_link>0) { in_link--; } }
            else if (strcmp(tag,"pre")==0||strcmp(tag,"code")==0) { commit(out,oc,&op,&bs,&btc,&blc,&ls,&ln,in_prose,in_heading,dedup,dt); if (!close) { in_pre++; } else if (in_pre>0) { in_pre--; } }
            else if (is_heading(tag)) { commit(out,oc,&op,&bs,&btc,&blc,&ls,&ln,in_prose,in_heading,dedup,dt); if (!close) { in_heading = 1; } else { in_heading = 0; } }
            else if (strcmp(tag,"p")==0) { commit(out,oc,&op,&bs,&btc,&blc,&ls,&ln,in_prose,in_heading,dedup,dt); if (!close) { in_prose++; } else if (in_prose>0) { in_prose--; } }
            else if (is_block(tag)) { commit(out,oc,&op,&bs,&btc,&blc,&ls,&ln,in_prose,in_heading,dedup,dt); }
            continue;
        }
        if (skip_depth > 0) {
            i++; skipped++;
            size_t ms = skip_script ? 65536U : 4096U;
            if (skipped > ms) { skip_depth = 0; skipped = 0; }
            continue;
        }
        if (html[i] == '&') {
            char seq[8] = {0}; size_t w = 0;
            i = decode_entity(html, i, hl, seq, sizeof(seq), &w);
            for (size_t k = 0; k < w && op < oc - 1; k++) { out[op++] = seq[k]; btc++; if (in_link>0) { blc++; } }
            ls = (w == 1 && seq[0] == ' '); ln = 0;
            continue;
        }
        char ch = html[i++];
        if (in_pre > 0) { out[op++] = ch; btc++; ls = (ch==' '); ln = (ch=='\n'); }
        else if (isspace((unsigned char)ch)) { if (!ls && !ln) { out[op++] = ' '; ls = 1; } }
        else { out[op++] = ch; ls = 0; ln = 0; btc++; if (in_link>0) { blc++; } }
    }
    commit(out,oc,&op,&bs,&btc,&blc,&ls,&ln,in_prose,in_heading,dedup,dt);
    if (op >= oc) { op = oc - 1; }
    out[op] = '\0'; free(dt);
    return op;
}
int main(int argc, char** argv) {
    if (argc < 2) { return 1; }
    FILE* f = fopen(argv[1], "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char* html = malloc(n + 1); if (fread(html, 1, n, f) != (size_t)n) {} html[n] = 0; fclose(f);
    char* out = calloc(n + 1, 1); size_t cl = vajra_extract_clean_rag(html, n, out, n + 1, 1);
    FILE* o = fopen("/tmp/v4_out.txt", "w"); fwrite(out, 1, cl, o); fclose(o);
    printf("raw %ld -> clean %zu (%.1f%% reduction)\n", n, cl, (1.0 - (double)cl/n) * 100.0);
    free(html); free(out); return 0;
}
