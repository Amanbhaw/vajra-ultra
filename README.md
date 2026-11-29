# vajra-ultra-rag-crawler

**Ultra-fast, ultra-low-RAM HTML → clean RAG text.** A zero-dependency C core streams
each page in a single pass (no DOM tree), strips scripts/styles/nav/footer, decodes
entities to UTF-8, removes boilerplate, deduplicates repeated lines, and returns compact
text ready for an LLM/RAG pipeline.

## Measured (real Wikipedia page, vs `trafilatura`, o200k_base)
| metric | this actor (C core) | trafilatura |
|---|---|---|
| tokens out | 6,113 | 6,096 (≈ parity) |
| speed / page | ~1.3 ms | ~77 ms (**~59× faster**) |
| peak RAM | ~1.9 MB | ~51 MB (**~27× less**) |
| token reduction vs raw HTML | ~92% | — |

Numbers are from one page on this machine; run the benchmark on your own pages.

## Honest scope — what this is NOT
- **Static / server-rendered HTML only.** It does **not** run JavaScript, so single-page
  apps (React/Vue) that render content client-side return little. Toggle a browser/proxy
  layer upstream for those.
- **No anti-bot bypass.** Sites behind Cloudflare/anti-bot may return a challenge page
  (e.g. "Just a moment…") to a plain fetch; the record is flagged, not real content.
- Extraction quality is **on par with** trafilatura on article pages, but trafilatura’s
  main-content detection may win on unusual layouts. The edge here is **speed + RAM**,
  for high-volume/cost-sensitive bulk extraction.
- The Sanskrit names (Vajra/Panini/Pingala/Brahmagupta) are **branding**; the techniques
  are standard streaming-parser + FNV-1a hashing + link-density heuristics.

## Pricing
Pay-per-event: one `page_extracted` event per page.
