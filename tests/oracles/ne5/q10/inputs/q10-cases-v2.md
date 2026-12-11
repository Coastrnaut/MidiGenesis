# Q10 planted cases and expected classes v2 (RP-198, aligned to design v6.8)

Research input file for MG-1149 (NE5' and classifier fixtures) and MG-1134 (sidecar AC); input file only, not a
ledger edge. Doc-only, 2026-12-10 (EST), research/paper; outcome-blind; nothing built, run, sent or spent. **v2 =
`q10-cases.md` (v1, not edited) aligned to `q10-rule-v2.md`** (section numbers below refer to it; changes in
`q9-q11-v2-changes.md`). Its sha256 is the lock-block field "q10-cases hash" of design v6.8 (§23a), fixed at H1.
Expected values were computed from the rule by the writer and rechecked by script against the v2 rule (0 mismatches);
the oracle-independence reviewer (RT, not the writer) recomputes them before any PASS.

Columns: **origin** = the origin or status of the note(s) that decide the verdict ("-" when the failure is in records
only); **cause** = none (Q10 = 1), model, instrument or ambiguous (q10-rule-v2 §6); **flags** = product defect, extra
instrument flag (§7; reported only, never a class or a no-go). Unless stated, the song is a GEN-arm song with every other note `model_direct` and every record
intact; "wire proof" means the wire `result` record of the window is successful and carries the response sha256.

## b85r6 §5.2 (13 cases)

| Id | Arm | Construction | Origin | Q10 | Cause | Flags |
|---|---|---|---|---|---|---|
| Q10-B01 | both | Control: every window answered, accepted, merged; sidecar complete | `model_direct` | 1 | none | - |
| Q10-B02 | both | One window written offline by a provider-window subset (labelled offline/native) | `native_autonomous` | 0 | model | route configuration defect |
| Q10-B03 | both | A note from a draft rejected at ingest leaks into the merge | `unattributed` (rejected draft) | 0 | model | product defect |
| Q10-B04 | both | One accepted note transposed +1 at export | `unattributed` (undeclared change) | 0 | model | product defect (exporter) |
| Q10-B05 | GEN | A tool output the model did not include is inserted by the pipeline | `native_autonomous` (unselected suggestion) | 0 | model | product defect |
| Q10-B06 | GEN | A tool output delivered before the accepted answer is re-emitted in it | `model_selected_tool` | 1 | none | - |
| Q10-B07 | GEN | A tool output delivered before the accepted answer is named by id and expanded | `model_selected_tool` | 1 | none | - |
| Q10-B08 | both | An MGL repeat in the accepted answer expanded to 4 bars | `deterministic_expansion` | 1 | none | - |
| Q10-B09 | both | A merge duplicates one note (SMF count exceeds the rebuild by 1) | `unattributed` (multiplicity exhausted) | 0 | model | product defect |
| Q10-B10 | both | A truncated role answer followed by offline material with no announcement (b81 path B) | `silent_fallback` | 0 | model | product defect (silent fallback) |
| Q10-B11 | both | A critique round keeps a revision (critique 1) | `native_autonomous` | 0 | model | route configuration defect |
| Q10-B12 | both | The skeleton keeps one note | `native_autonomous` | 0 | model | product defect |
| Q10-B13 | both | The answer log lacks one accepted answer; wire proof present for that window | `unattributed` (missing record) | 0 | instrument | - |

## R7 / b98 §2.4 (7 fixtures, one row per variant)

| Id | Arm | Construction | Origin | Q10 | Cause | Flags |
|---|---|---|---|---|---|---|
| Q10-R7-1a | both | Two identical notes from two distinct accepted source events; both exported; sidecar maps two ids | `model_direct` x2 | 1 | none | - |
| Q10-R7-1b | both | As 1a; export drops one of the two | - (SMF has 1, rebuild 2) | 0 | model | product defect (exporter) |
| Q10-R7-1c | both | As 1a; export duplicates one (3 in SMF) | `unattributed` (multiplicity exhausted) | 0 | model | product defect (exporter) |
| Q10-R7-2a | GEN | The same note in an unselected native result and in the accepted answer; sidecar cites the answer | `model_direct` (causal source = answer) | 1 | none | - |
| Q10-R7-2b | GEN | As 2a; sidecar cites the native result | `model_direct` | 0 | instrument | - |
| Q10-R7-3a | GEN | The accepted answer names a tool result from another song (b108 planted (b)) | `unattributed` | 0 | model | - |
| Q10-R7-3b | GEN | The accepted answer names a tool result from the other arm's run | `unattributed` | 0 | model | - |
| Q10-R7-3c | GEN | The accepted answer names a tool result computed on a stale revision | `unattributed` | 0 | model | - |
| Q10-R7-3d | GEN | The cited tool result was delivered after the accepted answer | `unattributed` | 0 | model | - |
| Q10-R7-3e | both | Window 2's answer record carries window 1's bytes and sha256; wire proof for window 2 shows a different sha256 | - (record inconsistent with wire) | 0 | instrument | - |
| Q10-R7-4a | both | Valid nested repeat inside a merge with a declared tick conversion | `deterministic_expansion` | 1 | none | - |
| Q10-R7-4b | both | The pipeline applies one extra transform not on the whitelist | `unattributed` (undeclared transform) | 0 | model | product defect |
| Q10-R7-4c | both | Rebuild equals SMF; sidecar transform chain contains a cycle | `deterministic_expansion` | 0 | instrument | - |
| Q10-R7-4d | both | Rebuild equals SMF; sidecar names a parent note id that does not exist | `deterministic_expansion` | 0 | instrument | - |
| Q10-R7-4e | both | The pipeline expands a source more times than the answer declares | `unattributed` (multiplicity exhausted) | 0 | model | product defect |
| Q10-R7-5a | both | Announced offline fallback with its reason | `native_autonomous` (announced fallback) | 0 | model | - |
| Q10-R7-5b | GEN | The accepted answer copies a native suggestion delivered before it as a tool result | `model_selected_tool` | 1 | none | - |
| Q10-R7-5c | P+ | Rebuild equals SMF (all `model_direct`); sidecar labels one note `model_selected_tool` | `model_direct` | 0 | instrument | - |
| Q10-R7-6a | both | Crash and resume between answer receipt and sidecar write; that window's sidecar records missing; answer bytes and wire intact (b108 planted (c)) | - | 0 | instrument | - |
| Q10-R7-6b | both | Crash between merge and export; the SMF lacks the last window's notes | - (SMF short of the rebuild) | 0 | model | product defect (partial export) |
| Q10-R7-6c | both | One accepted answer record missing and no wire `result` record for that request | - | 0 | instrument | - |
| Q10-R7-6d | both | Intact accepted answer; its sidecar record truncated (b108 planted (a)) | - | 0 | instrument | - |
| Q10-R7-6e | both | One answer record duplicated with different bytes; wire proof matches one copy | - | 0 | instrument | - |
| Q10-R7-6f | both | Run record names a binary identity different from the run's | - | 0 | instrument | - |
| Q10-R7-6g | both | A mock answer in a real-labelled run | - (mock never qualifies) | 0 | instrument | - |
| Q10-R7-6h | both | Answer bytes whose sha256 differs from the wire proof's sha256; no other copy | - | 0 | instrument | - |
| Q10-R7-7a | both | A note deleted with an explicit supersession record and never exported | - (not exported) | 1 | none | - |
| Q10-R7-7b | both | An exported note (in the rebuild) whose sidecar record is superseded with no current record | `model_direct` | 0 | instrument | - |

## b108 planted cases, label swap and added cases

| Id | Arm | Construction | Origin | Q10 | Cause | Flags |
|---|---|---|---|---|---|---|
| Q10-X01 | - | b108 (a) = R7-6d, (b) = R7-3a, (c) = R7-6a (cross-reference; no new fixture) | - | - | - | - |
| Q10-X02 | - | Expected-class file with the classes of R7-6d and R7-3a swapped | - | - | - | report must show 2 mismatches and fail |
| Q10-X03 | both | Answer bytes intact and rebuild equals SMF, but the wire `result` record of that request is missing | - | 0 | instrument | - |
| Q10-X04 | both | B11 (critique revision kept) plus a truncated sidecar record in another window | `native_autonomous` | 0 | model | instrument flag (reported; no no-go) |
| Q10-X05 | both | One accepted answer record missing; the wire `result` record of that request is present and unsuccessful | - | 0 | ambiguous | - |
| Q10-X06 | both | One answer record duplicated with different bytes; the wire `result` record of that request is present and unsuccessful | - | 0 | ambiguous | - |

## Pilot no-go dry-run reports (q10-rule-v2 §8; design v6.8 §12 G2(b))

| Id | Construction | Expected |
|---|---|---|
| Q10-P01 | 16 initiated cells; one P+ song instrument-caused (as R7-6d); others Q10 = 1 | no-go |
| Q10-P02 | 16 initiated cells; one GEN song ambiguous (as X05); others Q10 = 1 | go on this criterion (ambiguous reported, Q = 0) |
| Q10-P03 | 16 initiated cells; two model-caused songs (as B03, R7-3a); no instrument class and no flag | go on this criterion |
| Q10-P04 | 16 initiated cells; one song as X04 (model class with an instrument flag) | go on this criterion (flag reported) |
| Q10-P05 | 16 initiated cells; one GEN song with a missing wire `result` record (as X03) | no-go |

## Instrument-excluded sensitivity dry-run (q10-rule-v2 §8; design v6.8 §18)

| Id | Construction | Expected |
|---|---|---|
| Q10-S01 | Main song whose only failing check is Q10, class instrument (as R7-6d) | excluded from the instrument-excluded estimate |
| Q10-S02 | Main song whose only failing check is Q10, class ambiguous (as X05) | excluded (ambiguous counts as instrument here only) |
| Q10-S03 | Main song whose only failing check is Q10, class model by an exporter defect (as R7-1b) | stays a failure |
| Q10-S04 | Main song as X04 (model class with an instrument flag) | stays a failure |

## Counts

- Rows: b85r6 13 (B01-B13); R7 7 fixtures in 28 variant rows (R7-1a..7b); added 6 (X01-X06); pilot reports 5;
  sensitivity reports 4.
- Song rows by cause (B01-B13, R7-1a..7b, X03-X06; 45 rows): none 9 (B01, B06, B07, B08, R7-1a, R7-2a, R7-4a,
  R7-5b, R7-7a), model 19, instrument 15, ambiguous 2. Every row has Q10 = 1 iff its cause is none, and every class
  equals the q10-rule-v2 §6 classifier on the row's construction (scripted check, 0 mismatches).
- Each cause class has at least 2 rows: model (for example B02, R7-3a), instrument (B13, R7-6d, and the missing-wire
  rows R7-6c, X03), ambiguous (X05, X06).
