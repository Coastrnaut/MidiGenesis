# Research: Evidence C02-R1

## R1. Are the candidates' cached copies present and intact?

- **Decision**: Use the cached files in `docs/pdf/`. Both were found on 2026-12-03, and their sha256 prefixes match
  the scout records: `arxiv-2109.00663.pdf` 22730e83, `arxiv-2102.09794.pdf` 9f788712. The full hash is re-checked at
  implementation.
- **Rationale**: The brief requires a cached PDF with sha256; refetching would waste arXiv requests.
- **Alternatives considered**: `out/paper-cache` in the research worktree holds identical copies. It is the round-1
  cache, but this round's brief names `docs/pdf`.

## R2. Which key identifies MusicFrameworks?

- **Decision**: Resolve both Zenodo DOIs (10.5281/zenodo.5574609 used in C01-R1; 10.5281/zenodo.5625667 from the
  scout) via DataCite. Keep the key that resolves to the ISMIR 2021 paper record, preferring the C01 key if both do,
  and note the other.
- **Rationale**: Same study, one key across the paper; the integration counts per work key.
- **Alternatives considered**: Use the arXiv ID as key. Rejected because the published version is preferred
  (worker brief).

## R3. Directness of each candidate

- **Decision**: MusicFrameworks is provisionally direct: song-level structure labels, then per-phrase basic melody
  and rhythm, then melody, rated against generation without the frameworks. Hierarchical RNN (IJCNN 2021) is
  provisionally indirect: bar-level then beat or note-level tiers, with no whole-song layer. Both are confirmed when
  the locators are read.
- **Rationale**: The C02-R1 directness rule (spec FR-012) requires a whole-song upper layer and a flat comparison.
- **Alternatives considered**: Accept the scout's labels unchecked. Rejected because the brief requires the worker's
  own verification.

## R4. Strongest counterevidence for the note

- **Decision**: Concede that explicit structure labels or graphs given to flat generators did not help (Jazz
  Transformer SI15 0.12 vs 0.14; PopMNet 2.31 vs 2.41; Museformer-extension negative results). Answer it by noting
  that the supporting studies credit the hierarchical generator, not the labels. Concede that implicit priors
  (Museformer) also improve repetition, and that the evidence is association across trained models.
- **Rationale**: These are the counted contrary entries with direct music evidence (counterarguments.md C02).

## R5. No-direct fallback

- **Decision**: If MusicFrameworks fails verification and Compose & Embellish remains partial, write
  `no_direct_search` from at least 6 logged queries across at least 2 sources. Earlier targeted queries in
  `search-log-C02.jsonl` (for example "hierarchical planning full song structure symbolic music generation") plus new
  OpenAlex and Crossref queries meet this.

## Round 5 results (review-round5-C02, 2026-12-03)

- Wang 2024 survey sentence now the authors' claim (structural criteria, especially accompaniment). MELONS: tests reported for MELONS vs others and for generated vs real graphs (n.s., covering PopMNet 2.31 vs 2.54); no PopMNet vs CP-Transformer test. argument_note, R1-F1, R1-F5, R1-F7 updated; review_response added. Counts unchanged: R1 3 counted, 3 direct.
