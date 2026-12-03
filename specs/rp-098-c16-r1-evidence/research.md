# Research: Evidence C16-R1 (RP-098)

## R1. Baseline
- Decision: matrix baseline 3 counted / 3 direct (Huang 2020, Makris 2019, FIGARO); ledger says 2/2.
- Rationale: FIGARO was counted in the round-2 re-review (`independent-rereview-round2-c`) after the ledger baseline
  was set. Ledger baselines are lead-owned; the difference is reported, not edited.
- Alternatives: edit the ledger (rejected: lead-owned).

## R2. Candidate BEAT (arxiv:2604.19532)
- Decision: verify identity via OpenAlex W7155158103 and the arXiv record; prefer the ICML 2026 (PMLR 306) record for
  venue; verify the cached PDF hash (recorded prefix `40f8d4d9eac4`); read Sec 4.3/Table 2 (pp. 5, 8), Table 4c (p. 9)
  and Table 5 (p. 30).
- Rationale: FR-002; the finding carries numbers (JS divergence 0.039 vs 0.55-0.68) that must be read in the text.
- Alternatives: accept the scout record (rejected: unverified).

## R3. Directness and verdict
- Decision: direct (symbolic generation, tokenization tested), `music_domain: true`; verdict supports, with the
  limitation that it is a learned representation, not rule-based meter-aware patterns, and groove consistency is a
  fidelity measure (bar-to-bar onset similarity), not quality.
- Rationale: umbrella definition; reviewer labelled Pop Music Transformer and FIGARO (same kind of evidence) direct.
- Alternatives: indirect (rejected: the mechanism is tested on symbolic music).

## R4. Argument note
- Decision: keep the reviewer-fixed FIGARO wording; add BEAT as "pending re-review"; keep the concession (grid tokens
  over-regularise timing; syncopation measures approximate perception; Theme Transformer generators exceed human
  grooving consistency). BEAT's closer-to-real groove consistency also bears on over-regularisation and is stated as
  such only if the text supports it.
- Rationale: FR-006; the note must follow from counted links and merged items.

## R5. No new search
- Decision: only verification queries (tag RP-098); no topical search.
- Rationale: the reason meets 3 counted / >= 1 direct.

## Audit trace (filled in Phase B)

| Work | Identity (registry, id) | sha256 match | Locator read | Directness | Decision | Reason |
|---|---|---|---|---|---|---|
| arxiv:2604.19532 BEAT | OpenAlex W7155158103; PMLR v306 qian26a (ICML 2026); title, 4 authors, year match | yes (40f8d4d9...) | Table 2 p. 6, Table 4c p. 8, Table 5 p. 12 (scout said p. 30; corrected) | direct | merged (revision 3, scout-music), pending re-review | JS 0.039 vs 0.552-0.677 confirmed; naive piano-roll JSGC 0.051 added; counterevidence restated with Table 2 values |

## Round-3 review (review-round3-C16.json) applied

- BEAT: supports, direct; counts as fidelity of onset regularity, not control. Entailment now marks the "grid carries
  the groove-consistency effect" reading as the curator's reading of the JSGC column; REMI meter-aware and AMT
  released-model caveats added to limitations; lead_fix set.
- Argument note revised (identical 150M models, AMT aside; form of the grid matters; BEAT's two-sided metric vs Pop
  Music Transformer and Theme Transformer over-regularisation; "pending" dropped).
- Round-3 counts: C16-R1 4 counted, 4 direct (was 3/3). Matrix update is lead-owned (not edited here).

## Red team RP-153 (redteam-C16.json) answered

- Verdict narrow accepted: C16-R1 `revised_text` set to the red team's proposed wording (wording_log), status narrowed.
- Verified merges (contrary, `merged_from` "redteam-RP-153", revision 3, awaiting re-review):
  - Fradet et al. 2023: OpenAlex W4387635857, DataCite match; docs/pdf/2310.08497.pdf sha256 303791d2...; Table 2
    time-error ratios 0.113 and 0.127 read.
  - Jazz Transformer (Wu and Yang 2020): OpenAlex W3047325651; docs/pdf/arxiv-2008.01307.pdf sha256 81a86b0c...;
    Table 2 GS 0.76/0.69/0.75/0.76/0.76 vs 0.86 read.
  - Pop Music Transformer Baseline 3 contrast: Crossref match; docs/pdf/2002.00212.pdf sha256 fc12c621...; Table 3
    rows and the "strong baseline" sentence read.
  - Oore et al. Sec 3.1 Metric Abstraction: DataCite match; docs/pdf/ax-1808.03715.pdf sha256 aa1d0a6a...; read.
- Huang link finding narrowed (downbeat salience only; beat STD equal to same-grid Baseline 3); FIGARO entailment
  narrowed (joint ablation); beat-tracker note added.
- `redteam_response` recorded for every audit item, the verdict, must_answer and the claim-level counterargument.
- Counts unchanged: C16-R1 4 counted, 4 direct; contrary 3 + 4 merged pending re-review.

## Review round 4 (review-round4-C16.json, 2026-12-03)

- Huang et al. Table 3 re-read (pdftotext layout): Baseline 2 (10 ms time-shift, no 16th grid) 0.0394/0.1372 equals
  Baseline 3 (16th grid) 0.0396/0.1383, so the grid had no effect; only duration tokens lowered beat/downbeat STD.
  Link entailment, limitations and counterevidence corrected; Table 5 listener preference (92 vs 60, p = 0.044) noted;
  source_url added; counting fields kept (access full_text, cache_sha256).
- revised_text: '(grid resolution, ...)' replaced by 'bar/position or beat-step grids' (no counted link varies grid
  resolution); wording_log entry.
- Fradet et al.: TSEtime is impossible by construction for TimeShift (table dash), not a measured zero; the error is
  invalid backward or stationary positions (11-13% of predicted tokens), not timing regularity; generation data POP909
  (verified in Sec 4 text); classification gaps stated.
- Pop Music Transformer Baseline 3 contrary bearing: grid contributes nothing; most ablated REMI row over-regularises.
  Jazz Transformer kept as a qualifier (different data and models). source_url added to all 4 R1 merges.
- argument_note Fradet and Huang sentences and the cherry_picking, must_answer, Fradet and Huang redteam_responses
  corrected; answer_type codes (a-d, reconcile-brief legend) added to every R1 response item.
- Directness: Huang direct under the paper's music-claim rule (lead decision 2026-12-03), recorded in directness_note.
- Counts unchanged: C16-R1 4 counted, 4 direct.

## Review round 5 (review-round5-C16.json, 2026-12-03)

- Huang limitations: Table 5 re-read in 2002.00212.txt: REMI without Chord vs Baseline 3, 92 vs 60, p = 0.0187 (0.044
  is the Baseline 3 vs Baseline 1 row). Corrected; counting fields kept.
- revised_text: 'timing statistics (downbeat salience, groove consistency, metre adherence)' (wording_log).
- Huang directness_note cites the umbrella definition (specs/rp-001-evidence-round2/spec.md).
- Note: pdftotext -layout misaligns the Table 5 p-values; -raw output gives REMI vs Baseline 3 0.0187 and Baseline 3 vs
  Baseline 1 0.0440 (the source of the round-4 slip).

## Review round 7 (review-round7-C16.json, 2026-12-03)

- **T037.** The four R1 red-team contrary entries (Pop Music Transformer Baseline 3, Fradet, Jazz Transformer, Oore grid) were reviewed in rounds 4-5 but still read 'awaiting re-review'. They now read 'reviewed (review rounds 4-5)'. Counts unchanged: R1 4/4.
