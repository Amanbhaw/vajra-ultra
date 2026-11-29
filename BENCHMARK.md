# Benchmark (measured, reproducible)

Real Wikipedia page ("Web scraping", 248 KB HTML), vs `trafilatura`, tokens via tiktoken `o200k_base`, on one CPU machine.

| metric | vajra_stream (C) | trafilatura (Python) |
|---|---|---|
| tokens out | 6,113 | 6,096  (≈ parity) |
| extraction time / page | **~1.3 ms** | ~77 ms  (**~59× faster**) |
| peak RSS | **~1.9 MB** | ~51 MB  (**~27× less**) |
| token reduction vs raw HTML | ~92% | — |

**Honest scope:** static/server-rendered HTML only (no JS execution, no anti-bot bypass).
Quality is on par with trafilatura on article pages; the edge is speed + RAM for bulk.
Sanskrit names (Vajra/Panini/Pingala) are branding; techniques are standard streaming-parser
+ FNV-1a hashing + link-density heuristics. Compile: `gcc -O3 vajra_stream.c -o v`.
