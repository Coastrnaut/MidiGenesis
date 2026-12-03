# Research: Evidence C13-R1

Phase 0 decisions. Pre-check (2026-12-03, read-only): all 3 scout entries carry a `cache_sha256` that matches the
recomputed hash of a file in `docs/pdf/` (Huang et al. -> `arxiv-2503.16669.pdf`; Yin et al. ->
`doi-10.1007_s10994-023-06309-w.pdf`; Urbano et al. 2013 -> `urbano2013-jiis.pdf`). No new download is expected.

## D1 Identity source
- **Decision**: Crossref for the DOIs (Yin et al. Machine Learning 2023; Urbano et al. JIIS 2013); OpenAlex for the
  arXiv-only work (Huang et al. 2503.16669, W4417150325), checking for a published version.
- **Rationale**: worker brief; Semantic Scholar is blocked; no arXiv API.
- **Alternatives**: arXiv API (not allowed).

## D2 Accepted-manuscript PDF for a published DOI
- **Decision**: Urbano et al. 2013 is cached as the UPF repository accepted manuscript; accept if title and authors
  match Crossref and the locator exists in the manuscript; record manuscript pagination in `version` as the scout did.
- **Rationale**: umbrella rule: read a lawful OA copy; prefer the published record for identity.

## D3 Bearing decides the list
- **Decision**: all three go to `links` if verified; Huang et al.'s partly contrary result (MAD tau 0.62) stays in its
  `counterevidence` field.
- **Rationale**: each finding answers "why believe metrics capture selected constructs?"; none is contrary overall.

## D4 Directness and music_domain
- **Decision**: keep scout labels as proposals (Huang direct, Yin direct, Urbano 2013 direct), all
  `music_domain: true`; the re-review label wins.
- **Rationale**: round-2 precedent labelled music-evaluation studies outside symbolic generation direct (Urbano 2011)
  and labelled argument-based music-evaluation surveys direct (Lerch et al.); clarification in spec.
- **Alternatives**: label Huang and Urbano 2013 indirect under a strict symbolic-only reading (left to the reviewer).

## D5 Argument note
- **Decision**: at most 4 sentences: (1) Lerch et al. and Yang and Lerch frame objective features as formative
  descriptions of selected facets, and Theis et al. show metrics are largely independent; (2) newly merged Huang et al.
  show the most used audio metric barely tracks preference while another tracks it moderately, and Yin et al. call
  metrics necessary but not sufficient (merged, awaiting re-review); (3) concede Jazz Transformer and Sequence Tutor
  (directional agreement in narrow settings); (4) conclusion: diagnostics, not universal quality measures.
- **Rationale**: owner's counterargument rule; reviewer judged the current note sound, so changes are additive.

## D6 Concurrency on `lit/C13.json`
- **Decision**: Phase B only after "proceed"; re-read the file (commit f274dff4 state or later) immediately before each
  edit and change only C13-R1 keys.
- **Rationale**: another agent edits the file in Phase A; sibling features edit other reasons.
