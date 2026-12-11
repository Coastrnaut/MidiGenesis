# RP-200: research review of the 12 F0 sub-check receipts

Doc-only research record, 2026-12-10 (EST). Spec: `specs/rp-200-12-f0-sub-check/`. Inputs (read only): b103 part 2 §4.3
(`docs/lab/research-review-audit/agents-1210b/b103/part-2-endpoint-coverage-residuals.md`, 6470ba5b5), design v6.5 §21
and §25 (`agents-1210b/b105/part-1-design-v6.5.md`, f8ed5578f), steer.md §6, §8, §9 (844e3741f). Outcome-blind: no RC1
or lane result, cells file, MidiGenesis-out folder or rulings file was read; no holdout path was searched or opened.

**Writer**: the RP-200 feature agent wrote the rule text and expected values below. It is the table writer, not a
reviewer: it records no PASS or FAIL. Research owns rule text and expected values; the engineering lead owns receipts.

**Closure rule** (spec FR-004): a row is PASS only when the receipt columns name a committed file (path, commit,
sha256), the sha256 recomputed from that file (`git show <commit>:<path> | sha256sum`) equals the recorded value, the
expected value is met, and the reviewer wrote neither the receipt nor this table. Prose closes nothing (design v6.5
§25). The reported state is b103's engineering-reported status, kept verbatim and apart from the research verdict.

**Common run conditions** (design v6.5 §21 items 1 and 3), written "RC" below: produced on the exact candidate binary
whose hash the receipt records, mock provider, zero sends (0 provider requests in the receipt's wire or journal log).

## Rows 1-12

| # | Sub-check | Rule text (source) | Expected value | Predecessors | Reported state (b103 §4.3) | Receipt (path, commit, sha256) | Reviewer role | Reviewer | Verdict | Missing piece |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | GEN census within limits, pins, no leakage | The GEN tool census is within the serialized caps, pinned and leak-free (b103 §4.3 row 1; v6.5 §21 item 4; steer §6 G1, G4) | Census JSON per role with schema and description hashes, handler digests, optional and union counts on the serialized request; planted over-cap, hidden-state, write-capable and prior-cell-state tools each refused (refused count = planted count); RC | MG-1145..1147 (GEN adapter, B2) | FAIL | - | EL, RT (Arm fairness); Q9R for leakage | to be done by a non-writer reviewer | OPEN | receipt absent |
| 2 | Context injection (key, meter, start bar) | Window context reaches the model as read-only facts (b103 §4.3 row 2; steer §6 G3) | Adapter test log: planted D-minor window gives D-minor output; tempo and seed bound; replay byte-identical; RC | MG-1145..1147 (GEN adapter, B2) | FAIL | - | EL, RT (Arm fairness) | to be done by a non-writer reviewer | OPEN | receipt absent |
| 3 | P+/GEN parity F1-F5 + 13.R7 cases | Both arms get identical facts, check and repair (b103 §4.3 row 3; steer §6 MG-1133 AC) | MG-1133 spec and ctest log: spy counts equal; identical bytes for the fixed prompt, facts, check and repair; P+ no-tools spy count = 0; tuning-symmetry log present; RC | MG-1133 | FAIL | - | EL, RT (Arm fairness) | to be done by a non-writer reviewer | OPEN | receipt absent |
| 4 | N = 3 including the final turn | A window gets at most N = 3 requests including the final turn (b103 §4.3 row 4; v6.5 §21 item 1, N11) | Test log: never_ends gives exactly 3 sends; last-capacity refusal logged; 0 requests numbered N+1; RC | MG-1101, MG-1133 | FAIL | - | RT, ST (Guards) | to be done by a non-writer reviewer | OPEN | receipt absent |
| 5 | MG-1101 provider conformance | The pinned API/SDK contract is proven, else the row stays BLOCKED (b103 §4.3 row 5; v6.5 §21 item 5) | Dated official contract for the pinned API/SDK version plus the offline serialized-payload test log; or the owner-authorised P-A/P-B probe receipt (cost <= 0.01 USD, paid from V per v6.5 §13.3); MG-1101 pass alone does not close it | MG-1101 + probe | BLOCKED-UNKNOWN | - | ST, RT (Money, V pot) | to be done by a non-writer reviewer | OPEN | receipt absent; owner action (probe authorisation) if the probe route is used |
| 6 | Song cap U, reserve before every send | Every send is reserved against the song cap U first (b103 §4.3 row 6; steer §6 MG-1127 AC) | MG-1127 ctest log + wire.jsonl: crossing request refused before send (0 sends past U); next song unaffected; cap exactly U accepted and U - 1 micro-USD short refused; RC | MG-1127 | FAIL | - | ST, RT, EL (Money) | to be done by a non-writer reviewer | OPEN | receipt absent |
| 7 | Pair reservation 2U, survives crashes | The pair driver holds 2U across kills and restarts (b103 §4.3 row 7; steer §6 NE6') | NE6' journal tests: kill child mid-pair, crash before/after reserve and before/after send, restart with unique ids, two-process contention for the last 2U; hold kept in every case; 0 double reservations; RC | MG-1150, MG-1151 (NE6', B4) | FAIL | - | ST, RT, EL (Money) | to be done by a non-writer reviewer | OPEN | receipt absent |
| 8 | Uncertain hold, no resend | An uncertain request is held, settled exactly once, never resent or freed (b103 §4.3 row 8; steer §9 journal) | MG-1079 (or PB-36) spec settles the scope; journal log shows hold, settle exactly once, 0 frees and 0 resends without definitive reconciliation; RC | MG-1079 | BLOCKED-UNKNOWN | - | ST, RT, EL (Money) | to be done by a non-writer reviewer | OPEN | receipt absent |
| 9 | Tokenizer bound E >= billed | The estimated bound E is never below the billed tokens (b103 §4.3 row 9) | Offline report over a recorded-usage corpus (cost fields only): E >= billed on every row (violations = 0), margin reported; actual E_avail used | MG-1153 (tokenizer bound, B6) | BLOCKED-UNKNOWN | - | ST (Money) | to be done by a non-writer reviewer | OPEN | receipt absent |
| 10 | Q10 sidecar + NE5' checker | Lineage sidecar and the independent checker catch every planted case (b103 §4.3 row 10; steer §6 NE5', MG-1134 AC) | Checker report on the 13 + 7 planted cases (caught = 20 of 20) and the b103 §4.1 instrument/model classes; checker links no mg_core product code | MG-1148, MG-1149 (NE5', B3), MG-1134 | FAIL | - | oracle-independence reviewer, ST (Endpoint) | to be done by a non-writer reviewer | OPEN | receipt absent |
| 11 | Q11 window outcome + wire linkage | Window outcome records link to the wire log (b103 §4.3 row 11; steer §6 MG-1134 AC) | result.json negatives (missing; truncated accepted answer) each fail closed; every window outcome links to a wire record | MG-1134 | FAIL | - | Q9R, ST (Endpoint) | to be done by a non-writer reviewer | OPEN | receipt absent |
| 12 | Halt whole song | A halt stops the whole song (b103 §4.3 row 12) | H1-H5 ctest log: remaining windows `not_attempted`, Q = 0, 0 sends after the halt; RC | MG-1134 AC H1-H5 (halt tests, B7) | FAIL | - | RT (Guards) | to be done by a non-writer reviewer | OPEN | receipt absent |

## Row 13 (outside the 12)

| # | Sub-check | Rule text (source) | Expected value | Predecessors | Reported state (b103 §4.3) | Receipt (path, commit, sha256) | Reviewer role | Reviewer | Verdict | Missing piece |
|---|---|---|---|---|---|---|---|---|---|---|
| 13 | MG-1096 pop milestone | Pilot prerequisite outside the 12 F0 counts (b103 §4.3 note; steer §6) | Ledger record of MG-1096 as pass from a gate: gate id and manifest path; predecessors recorded first | 1056, 1066, 1073, 1060, 1041, 1077, 1092, 1045 | FAIL | - | RT, PM | to be done by a non-writer reviewer | OPEN | MG-1096 not recorded |

Counts: PASS 0 / FAIL 0 / OPEN 12 of 12; row 13: OPEN. Reported state (b103): FAIL 9, BLOCKED-UNKNOWN 3 of 12.

## Review log

One line per verdict change: date (EST), row, old verdict, new verdict, reviewer, receipt sha256.

- (none yet)
