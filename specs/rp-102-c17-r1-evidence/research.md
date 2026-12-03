# Research decisions: RP-102 (C17-R1)

## D1 Verification order
- **Decision**: identity (DataCite/OpenAlex for the Zenodo DOI of StructureNet; Crossref and OpenAlex for the IJCAI
  DOI of NotaGen, arXiv ID 2502.18008 via OpenAlex) → cached PDF in `docs/pdf/` and sha256 compare (fallback
  `out/paper-cache`) → read the locator in extracted text → merge.
- **Rationale**: cheapest failure first; the brief requires all three before merging.
- **Alternatives**: trusting the scout's verification (rejected: brief demands own check).

## D2 StructureNet placement and directness
- **Decision**: `links`, `directness: direct`, `music_domain: true`, pending re-review. Locator Sec 5.3-5.4, Table 1,
  Figs 2 and 4: an LSTM alone vs the same LSTM steered by a structure network (repeat statistics, KL divergence).
- **Rationale**: the mechanism of the reason (local generation under-produces repetition; explicit coordination
  restores it) is tested on symbolic melodies; scale is phrase-level (16 bars), stated in `limitations`.
- **Alternatives**: `indirect` because of the short span (rejected: the umbrella definition is about the mechanism and
  domain, not span; the span limit is recorded instead).

## D3 NotaGen placement
- **Decision**: `contrary`, keep scout `bearing` and `rebuttal_hint`, `music_domain: true`. Confirm Sec 4.3, Fig. 4
  (41.7% vs 50.0% preference vs human, 92 listeners) and Sec 4.1 criteria.
- **Version**: IJCAI 2025 published; arXiv 2502.18008 read (cached); both IDs recorded.

## D4 Directness alignment
- **Decision**: set `directness` to `indirect` for Jazz Transformer, Theme Transformer (matrix, independent-review-4)
  and de Berardinis et al. (round-2 review); record old/new values in `trace.md`.

## D5 Argument note (<= 4 sentences)
- (1) Jazz Transformer and Dai et al. 2022 measure missing long-range repetition in learned generators; Theme
  Transformer shows drift from a prompted theme; StructureNet (pending re-review) shows a separate structure layer
  restoring repeat statistics in a melody model.
- (2) De Berardinis et al. (partial, not counted) add only shallower multi-level segmentation of older RNN outputs.
- (3) Jointly: distant-section relations are not reliably produced by local generation and an explicit layer can
  supply them.
- (4) Conceded: Museformer, Music Transformer and NotaGen (pending re-review) narrow the gap by architecture or scale,
  Yin et al. found parity over 30 s; the reason holds for full-song spans of general-purpose LLM output.

## D6 No-direct search trail
- **Decision**: >= 6 queries over >= 2 sources (OpenAlex works search, Crossref), e.g. "large language model music
  generation long-term structure repetition", "LLM symbolic music full song structure evaluation", "ABC notation
  language model repetition structure", "GPT-4 music composition form coherence", "symbolic music generation
  section-level repetition evaluation 2024", "text-to-MIDI long-range structure", plus one OpenAlex `cites:` step from
  Dai et al. 2022 (arxiv:2209.00182) filtered 2023-2026. Notes tag `RP-102 no-direct`; hits screened at
  title/abstract; a direct counted-candidate found is reported to the lead, not merged unverified.
- **No_direct_search string**: "<n> queries, OpenAlex+Crossref, 2026-12-03: no counted direct link; StructureNet
  (direct) merged pending re-review; trail tagged RP-102 in search-log-C17.jsonl".
