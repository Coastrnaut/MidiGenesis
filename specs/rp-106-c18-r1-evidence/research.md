# Research: Evidence C18-R1

Phase 0 decisions. Pre-check (2026-12-03, read-only): the scout entry's `cache_sha256`
(3fb51fc5790cce02411a85c43336f8126418fba7fcd1c8590ae8492367294e22) matches
`docs/pdf/smc2009-flexer-album-artist-effects.pdf`. No new download is expected.

## D1 Identity source
- **Decision**: OpenAlex W2170096380 plus DOI resolution of the Zenodo concept DOI 10.5281/zenodo.849592 and the
  version record 849593 (DataCite-registered, not in Crossref); compare title, authors (Flexer; Schnitzer), year 2009,
  venue SMC 2009 Porto.
- **Rationale**: worker brief; Crossref does not hold Zenodo DOIs; the round-2 reviewer used DataCite the same way for
  Mandel and Ellis.
- **Alternatives**: Semantic Scholar (blocked).

## D2 Bearing and list
- **Decision**: `links`, if verified: the nearest-timbre-neighbour album precision (27.9%) above the artist level is a
  measurable within-album timbral consistency in real collections.
- **Rationale**: matches the narrowed reason; the rhythm feature's near-absent album effect is kept as
  `counterevidence` (scope limit), not a separate contrary entry.

## D3 Directness and music_domain
- **Decision**: "direct" (C18 lead definition: measured on music; audio noted in `limitations`), `music_domain: true`.
- **Rationale**: spec Clarifications; consistent with the reviewer's "direct" for Mandel and Nasrullah (audio).

## D4 Independence
- **Decision**: separate link; the note does not present it as independent-group confirmation of Flexer 2007.
- **Rationale**: same first author; different dataset (254,398 web-shop previews, 18,386 albums) and question.

## D5 Argument note
- **Decision**: keep the reviewed sentences (album effect framing; training-composition caveat; Kim et al.
  hypothesis with one example); add Flexer and Schnitzer's web-scale album > artist precision and its timbre-only
  scope; keep the conclusion (measurable, not caused by a shared palette; MIDI analogue untested); 4 sentences max.
- **Rationale**: round-2 review "sound with edits" (edits already applied in f274dff4, to be confirmed).

## D6 Concurrency on `lit/C18.json`
- **Decision**: Phase B only after "proceed"; reload the file immediately before each edit and change only C18-R1
  keys.
- **Rationale**: another agent edits the file in Phase A; sibling features edit other reasons.
