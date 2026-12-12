# Record-source a/b rows: direct review v1 (2026-12-11)

## Rule (Codex 11.7.90, accepted)

- A row whose source passage only records something asks for nothing. Records include a result, a literature reading, a log, a register entry or a generated report. The row's a or b coverage claim is unsupported unless the passage itself asks for a behaviour.
- The inferred behaviour gets a provisional b child row only when all three of these are present:
  1. a traceable musician or operator action;
  2. a concrete observable change;
  3. a counterexample that would refute it.
- The record stays with its RP (`r:<RP>`), and the child row links to it (`child_b=yes`, with the action, observable, counterexample and nearest item).
- If no action can be stated, the open question stays with the RP under its reopen condition.
- Each row keeps the split and the dissent (the prior verdict and its basis). No third-reader vote was used.

The RP home follows the source folder (rp-findings-design.md):
- paper/evidence/literature goes to RP-252;
- other paper files (x8-results) go to RP-253;
- engineering round files go to RP-254;
- docs/lab other (cycles, mg621-sentence, promoted.json) goes to RP-258.

Rows were not re-homed to a thematic RP (RP-239..250). That is left to the RP-252/258 findings-table step.

## Files

| file | content |
|---|---|
| receipt-v1.tsv | One line per reviewed row, with the passages read at feb9b2842. Columns: row_id, owner, source path@sha:lines, prior_verdict, new_verdict, rp, child_b, action, observable, counterexample, nearest_item, reason, dissent, part. Eng and Codex row_ids are written `<finding>|<crosswalk file>:<line>`. |
| apply-eng.tsv | The eng and Codex rows whose verdict changes or that gain a child b, for the lead to apply on review/discovery. |
| remaining-eng-codex.tsv | The eng and Codex rows in scope that the pilot did not review. The lead and research will split these. |

## Part A: six reopened blocks

All three calibration readers said none for these six blocks, and the prior verdict was a or b.

| row | prior | new | child b |
|---|---|---|---|
| CX012-0005 | codex b (new item) | r:RP-258 | no |
| codex-wave-009:470 | codex b (new item) | r:RP-252 | no |
| RR12-0015 | eng b (new item) | r:RP-254 | yes, nearest MG-1063: downbeat-only lead delay |
| codex-wave-009:37 | codex a:MG-1069 (crosswalk already r:RP-258) | r:RP-258 | yes, nearest MG-1069: evidence grade on promotion |
| codex-wave-009:488 | codex a:MG-1054 (crosswalk already r:RP-252) | r:RP-252 | no (the anchor does not support the inferred behaviour) |
| R-IDEA-43900 | research b:new | r:RP-258 | yes, nearest MG-255: distinct-fingerprint count |

## Part B: counts

The scope is rows whose source is a record-type file and that currently hold an a or b verdict. Record-type files are:
- literature evidence JSON;
- results.json, report.json, *-sources.json and promoted.json.

Current verdicts were taken from merged/ideas.tsv after the result-0*.tsv overrides, and from the review/discovery crosswalks.

- **In scope: 1,159 rows.** That is 792 research rows and 367 eng/Codex rows (2 eng, 365 Codex). codex-wave-009:37 and :488 were already r on the crosswalk, so Part A reviews them but they are not counted here.
- Part A takes 4 of these rows (CX012-0005, codex-wave-009:470, RR12-0015 and R-IDEA-43900). That leaves 1,155 Part B rows: 791 research and 364 eng/Codex.
- The total is over 400, so the review covered:
  - all 791 research rows;
  - a seeded uniform sample of 150 of the 364 eng/Codex rows (Python `random.Random(20261218).sample` over the rows sorted by id). All 150 sampled rows are Codex, because only one eng row is left in Part B.
- **The 150-row eng/Codex review is a PILOT, not an estimate.** E3 closes only when all of them have been reviewed directly. The 214 unreviewed rows are listed in remaining-eng-codex.tsv.

| set | reviewed | r | kept a/b | child b |
|---|---|---|---|---|
| Part A | 6 | 6 | 0 | 3 |
| Part B research | 791 | 788 | 3 | 53 |
| Part B eng/Codex pilot | 150 | 150 | 0 | 2 |
| **total** | **947** | **944** | **3** | **58** |

- **Kept rows.** In each of these the cited passage itself asks for the behaviour:
  - R-IDEA-43200 stays b:new. The co-cited technical-report.md "Follow-up C" asks for an opt-in theme_reuse setting.
  - R-IDEA-20900 stays b:new. The C11 entry says "Engineering task: add the fields to the dispatch record".
  - R-IDEA-22507 stays b:MG-660. The review engineering_proposal asks for tool-result redaction. The reviewer noted that this might be a for MG-660; that question is open.
- **Child b rows.** Most come from review records that verify a concrete code gap: MusicXML export drops, the overlap screen with no product caller, resend after a provider error, lock checks on note content, duplicate lab fingerprints and similar. The literature finding, bearing and entailment fields never gave a child.
- **Review method.** The passages were split into ten shards and reviewed by parallel readers under one brief. Their reason fields are often one sentence per source type.
- **Search-log paths.** Some search-log paths are missing at feb9b2842 (they are .jsonl, or were moved), and not every reader read them. All of them are search-log records, so they are r with no child.

## 9/45 is not a population estimate

9/45 is a figure from the calibration v2 result (audit-calib-v2/result.md): the raw block agreement between reader R1 and the prior verdicts. The 45 blocks were a purposive calibration packet, not a random sample of the inventory. So 9/45, and the other calibration rates, describe those 45 blocks only. They do not estimate how many inventory rows are mis-mapped. The same applies to this receipt: the Part B rates describe only the rows reviewed here. The eng/Codex pilot rate in particular must not be extrapolated to the 214 remaining rows. Those rows need their own direct review.

**v1.1 (2026-12-11).** receipt-v1.1.tsv supersedes receipt-v1.tsv.
- **Reasons:** every row now has its own reason (947 distinct of 947), and 31 cut-off source fields are repaired.
- **Re-read changes:** two rows lost their child b.
  - R-IDEA-22436: the cited checks only confirm the paper text.
  - R-IDEA-22526: the detail sits outside the cited lines.
  - Both are now r:RP-252, recorded in the `changed` column.
- **Child b count:** 56 in v1.1 plus 6 in v1b, 62 in all.
- **rebuttal_hint fields:** these suggest a check on the paper's argument, not a product behaviour, so they produce no child (R-IDEA-20601, 20903, 21519).

**Lead disagreements on apply-eng-b (2026-12-11).** Research re-read both sources at feb9b2842 and agrees with the lead on both.
- **CX007-0165: child b withdrawn.** x8-results.json:195-198 lists P004 and P013 under `bare_tonic_p_text_hits_seed2026`, meaning the key was kept. So the child's counterexample cites the wrong cells.
  - The cells that defaulted (P007, P011, P017, P018, P024) would support a child only if the record showed a silent default. The cited lines don't show that.
  - The parent stays r:RP-253.
- **CX008-0046: child b withdrawn.** The c08 report.json shortlist (lines 884-890) lists only 024 and 026, not 025 or 027. The identical pairs were not offered as separate options, which contradicts the counterexample.
  - The parent stays r:RP-258.
- **CX007-0189 and CX013-0317:** the lead's corrected reasons are accepted.
- **Child b count after this:** 56 in v1.1 plus 4 in v1b.
