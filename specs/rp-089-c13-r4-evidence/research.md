# Research: Evidence C13-R4

Phase 0 decisions. Pre-check (2026-12-03, read-only): all 3 scout entries carry a `cache_sha256` matching the
recomputed hash of a file in `docs/pdf/` (Urbano et al. 2013 -> `urbano2013-jiis.pdf`; Yin et al. ->
`doi-10.1007_s10994-023-06309-w.pdf`; Madaan et al. -> `arxiv-2406.10229.pdf`).

## D1 Identity source
- **Decision**: Crossref for Urbano et al. 2013 (10.1007/s10844-013-0249-4) and Yin et al. (10.1007/s10994-023-06309-w);
  OpenAlex for Madaan et al. (arXiv 2406.10229, W4399759481), checking for a published version.

## D2 Bearing and directness
- **Decision**: all three to `links`; Urbano 2013 proposed direct (`music_domain: true`, MIR evaluation, matching the
  round-2 label for Urbano 2011); Yin et al. proposed direct (`music_domain: true`; uncertainty of listener ratings,
  stated in `limitations`); Madaan et al. indirect (`music_domain: false`).
- **Rationale**: each answers "why must metric comparisons carry uncertainty?"; none is contrary.

## D3 Same work under R1 and R4
- **Decision**: Urbano 2013 and Yin et al. get separate R4 entries with their R4 locators (Sec. 4.1; Bayesian testing
  pp. 1793-1794 and 1807-1808); duplicates are checked within R4 only.

## D4 Missingness search
- **Decision**: at least 6 queries over OpenAlex and Crossref, e.g. "missing values evaluation metrics music
  generation", "undefined metric symbolic music evaluation", "missing data music information retrieval evaluation",
  "incomplete annotations MIR evaluation bias", "complete case analysis benchmark evaluation", "metric not applicable
  missing music features"; screen titles and abstracts; read the full text of any plausible OA hit; log every query.
- **Rationale**: the round-2 claim comment names non-music missingness as the gap; a bounded search either fills it or
  documents it.
- **Alternatives**: no search (rejected: the gap would be asserted without a trail).

## D5 Argument note
- **Decision**: at most 4 sentences: (1) Agarwal et al. and Urbano 2011 (counted) plus Urbano 2013, Yin et al. and
  Madaan et al. (merged, awaiting re-review) show that score differences need intervals or tests before they mean
  anything; (2) Sterne et al. show complete-case aggregates can be biased; (3) concede Urbano 2011's sign stability
  for properly tested differences; (4) state the missingness domain gap (or the new music hit).

## D6 Concurrency
- **Decision**: Phase B only after "proceed"; reload `lit/C13.json` before each edit; change only C13-R4 keys.
