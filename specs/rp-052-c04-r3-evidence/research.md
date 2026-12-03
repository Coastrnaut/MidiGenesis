# Research: Evidence C04-R3

Pre-check (2026-12-03, read-only): the 3 candidates' `cache_sha256` match files in `docs/pdf/` (CriticGPT ->
`arxiv-2407.00215.pdf`; Self-critiquing -> `arxiv-2206.05802.pdf`; EvalGen -> `arxiv-2404.12272.pdf`).

## D1 Identity
- **Decision**: OpenAlex for the two arXiv-only works (check for a published version); Crossref for EvalGen's UIST
  2024 DOI with the arXiv preprint recorded as the read copy.

## D2 Bearing and directness
- **Decision**: all three indirect links. CriticGPT and Self-critiquing support the first clause (a critic with a
  capability the unaided reviewer lacks exposes more errors, read by humans); EvalGen supports the second clause
  (unaligned LLM evaluators are unreliable).
- **Alternatives**: EvalGen as contrary (rejected; see spec clarification).

## D3 Link count above 3
- **Decision**: merge all verified; each entry states the method it adds; the lead applies the "fourth link" rule.

## D4 Argument note
- **Decision**: keep the reviewed structure (verdict "sound"); add the new links to the entailment sentence only if it
  stays <= 4 sentences; keep the concession (Huang; Smit; Wang) and the absence of a music critic study.

## D5 Labels
- **Decision**: Olausson stays "direct" as reviewed; the mismatch with the music-only definition is reported to the
  lead in the final report, not changed here.
