# Vajra-Ultra RAG Crawler — ultra-low-RAM HTML → clean text

Turn web pages into clean, LLM-ready text at a fraction of the usual CPU and memory.
A zero-dependency streaming **C core** reads each page in a single pass (no DOM tree),
strips scripts / styles / nav / footer, decodes HTML entities to UTF-8, removes
boilerplate by link-density, deduplicates repeated lines, and returns compact
**Markdown or JSON** ready for a RAG / LLM pipeline.

> **You pay only for pages that are actually extracted** — failed or empty pages are free.

---

## Why use it

| Metric (real Wikipedia page, vs `trafilatura`, tokens via tiktoken `o200k_base`) | Vajra-Ultra (C core) | trafilatura |
|---|---|---|
| Tokens out | 6,113 | 6,096 (**≈ parity**) |
| Extraction time / page | **~1.3 ms** | ~77 ms (**~59× faster**) |
| Peak RAM | **~1.9 MB** | ~51 MB (**~27× less**) |
| Token reduction vs raw HTML | **~92%** | — |

The quality is on par with trafilatura on article pages; the edge is **speed and RAM**,
which is what matters when you are extracting thousands or millions of pages into an LLM
pipeline and paying for every CPU-second and gigabyte.

## Features

- **Single-pass streaming C core** — constant, tiny memory per page (no DOM tree).
- **Clean RAG output** — scripts/styles/nav/footer removed, entities decoded, boilerplate
  stripped, repeated lines deduplicated.
- **Markdown or JSON** output, your choice.
- **~92% token reduction** vs raw HTML → smaller, cheaper LLM context.
- **Honest failure flags** — JS/Cloudflare-challenged pages are marked, never passed off as
  real content.
- **Zero Python dependencies beyond the Apify SDK + httpx** — the extractor is pure C.

## Use cases

- Building a **RAG knowledge base** from docs, blogs, wikis and help centers.
- **Bulk/cost-sensitive** page cleaning where RAM and CPU are the bottleneck.
- Pre-processing pages before embedding, so you embed clean text, not HTML noise.
- Feeding **AI agents** fresh page content (callable as an MCP tool, see below).

## Input

```json
{
  "startUrls": [
    { "url": "https://en.wikipedia.org/wiki/Web_scraping" }
  ],
  "maxPages": 100,
  "deduplicateBoilerplate": true,
  "outputFormat": "markdown"
}
```

| Field | Type | Default | Description |
|---|---|---|---|
| `startUrls` | array | — (required) | Static / server-rendered page URLs to extract. |
| `maxPages` | integer | 100 | Maximum number of pages to process. |
| `deduplicateBoilerplate` | boolean | true | Collapse repeated boilerplate lines. |
| `outputFormat` | string | `markdown` | `markdown` or `json`. |

## Output

Each page is pushed as one dataset item:

```json
{
  "url": "https://en.wikipedia.org/wiki/Web_scraping",
  "status": 200,
  "raw_bytes": 248013,
  "clean_chars": 24310,
  "reduction_pct": 90.2,
  "markdown": "Web scraping is the process of ...",
  "note": ""
}
```

## How to use

- **Apify Console:** paste your URLs into the input form and click **Start**.
- **API:** run it with the Apify API / client and read the dataset — see the **API** tab.
- **MCP (AI agents):** once on Apify Store this Actor is callable as a tool through Apify's
  MCP server, so an AI assistant can fetch and clean a page on demand.

## Pricing

**Pay-per-event.** You are charged **$0.003 per page successfully extracted**
(= **$3 per 1,000 pages**). Pages that fail or return empty are **not** charged.

## Honest scope — what this is NOT

- **Static / server-rendered HTML only.** It does **not** execute JavaScript, so
  client-rendered single-page apps (React/Vue) return little. Use a browser/proxy layer
  upstream for those.
- **No anti-bot bypass.** Pages behind Cloudflare / anti-bot may return a challenge page;
  the record is **flagged**, not passed off as content.
- Extraction quality is **on par with** trafilatura on articles; trafilatura's main-content
  detection may still win on unusual layouts. The edge here is **speed + RAM** for bulk.
- The Sanskrit names (Vajra / Panini / Pingala / Brahmagupta) are **branding**; the
  techniques are standard streaming-parser + FNV-1a hashing + link-density heuristics.

## Benchmark (reproducible)

Real Wikipedia page ("Web scraping", 248 KB HTML), vs `trafilatura`, tokens via tiktoken
`o200k_base`, on one CPU machine. Numbers are from one page on one machine — run the
benchmark on your own pages to confirm. Compile the core: `gcc -O3 c_core/vajra_stream.c -o v`.

---

Dual-licensed: AGPL-3.0 (free, open source) OR a commercial license for closed/proprietary/SaaS use. See LICENSE. Commercial: https://github.com/Amanbhaw · https://fiverr.com/amanbhawsar198
