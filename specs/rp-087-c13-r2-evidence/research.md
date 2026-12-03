# Research: Evidence C13-R2

Phase 0 decisions. Pre-check (2026-12-03, read-only): both scout entries carry a `cache_sha256` matching the recomputed
hash of a file in `docs/pdf/` (Kumar and Sarmento -> `arxiv-2304.08953.pdf`; Pop Music Transformer ->
`ax-2002.00212.pdf`). No new download is expected.

## D1 Identity source
- **Decision**: OpenAlex for Kumar and Sarmento (arXiv 2304.08953, W4366459490), checking for a published version;
  Crossref for Pop Music Transformer (10.1145/3394171.3413671) only to log the screening decision.
- **Rationale**: worker brief; no arXiv API.

## D2 Re-offered removed link (Pop Music Transformer)
- **Decision**: exclude; screening row cites the revision-2 `removed_links` entry; `removed_links` unchanged.
- **Rationale**: the scout's own limitations say "again a model-mediated effect", which is the reviewer's objection.
- **Alternatives**: re-merge as evidence for encoding effects (rejected: would widen the conceded wording without new
  support).

## D3 Kumar and Sarmento scope
- **Decision**: merge to `links`, proposed direct, `music_domain: true`; `entailment` rests on Tables 2-4 real-data
  reference values differing by corpus; tokenization effect recorded in `limitations` as model-mediated, small samples
  (20 songs), no significance tests, preprint.
- **Rationale**: matches the narrowed reason; the encoding gap stays conceded.

## D4 McKay and Fujinaga directness
- **Decision**: set `directness: "indirect"` and add `lead_fix` "directness aligned with review-round2-C04-C05-C06-C13.json
  (indirect)".
- **Rationale**: standing lead decision: review labels win over worker fields; the matrix already says indirect.

## D5 Argument note
- **Decision**: at most 4 sentences: (1) Yang and Lerch and MusPy show per-metric genre and corpus differences; (2) Kumar
  and Sarmento (merged, awaiting re-review) add corpus-specific reference values for the same metrics; (3) McKay and
  Fujinaga show joint feature sets differ (not per-metric); (4) no contrary found; concede that encoding alone is not
  shown (Kumar's tokenization effect is model-mediated).
- **Rationale**: keeps the lead's 2026-12-03 narrowing.

## D6 Concurrency
- **Decision**: Phase B only after "proceed"; reload `lit/C13.json` before each edit; change only C13-R2 keys.
