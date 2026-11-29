# Show HN / Reddit posts

## Show HN
Title: Show HN: Streaming HTML->clean-text in C — 59x faster, 27x less RAM than trafilatura

Body:
I kept hitting RAM limits cleaning HTML into RAG text at scale, so I wrote a single-pass
C extractor (no DOM tree): it strips script/style/nav/footer, decodes entities to UTF-8,
removes boilerplate by link-density, dedups repeated lines, and streams out compact text.

Measured on a real Wikipedia page vs trafilatura (tokens via tiktoken o200k_base):
- tokens out: 6,113 vs 6,096 (parity)
- time/page: ~1.3 ms vs ~77 ms (~59x faster)
- peak RAM: ~1.9 MB vs ~51 MB (~27x less)

Honest scope: static/server-rendered HTML only — no JS, no anti-bot bypass. Quality is on
par with trafilatura on articles; the win is speed + RAM for bulk/cost-sensitive pipelines.
The Sanskrit names are just branding; the techniques are standard. Repo + benchmark: [link]

## r/LocalLLaMA / r/C_Programming (one-liner)
"Single-pass C HTML->RAG cleaner: 59x faster, 27x less RAM than trafilatura at parity token
count, for bulk scraping into LLM pipelines. Static HTML only. [repo]"
