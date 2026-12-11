# b105 part 1: open items design v6 cannot close (CR-17)

Doc-only research note, 2026-12-10 (EST), beside `b105/part-1-design-v6.md`. Outcome-blind; nothing built, run, spent,
registered or committed; no existing file edited. v6 carries the text for all 48 scored rows and 2 notes (b101, b82,
b89; b102/b103 dispositions) plus the owner floor (rulings §93). Text alone closes nothing: every row still needs its
non-writer PASS (v6 §25). The items below need inputs v6 cannot supply. Labels: **I** proposal, **U** unknown.

## A. Needs F0b-4 (built route, dated price, zero-send; engineering produces, research reviews)

| # | Item | Blocks |
|---|---|---|
| A1 | C, kappa (dated price per class), U = ceil(kappa C) + rho, E_avail, and n_G from the v6 §14 table; no-go if n_G < 100 | B1, B2, M10, M13 |
| A2 | G1 receipt: 40 synthetic ordinary paths per arm, cap-stops <= 4/40 in each arm, per-path stop class and B_ue | B1 item 5, C-14 |
| A3 | Proven serialized-input token bound for w_ue with the pinned tokenizer, worst-case fixtures | m12, B2 |
| A4 | N = 3 vs N = 4 (both arms, before seal); at N = 4 regenerate G1 at 192 requests and recompute U, n_G | V4-2, N4 |
| A5 | Exact GEN tool subset from the F0a-1 census and the Q9 screen | M1, M2, M12 |
| A6 | Q9 thresholds and 9c fallback decision from synthetic calibration (R provenance) | M2, m11 |
| A7 | Q11 variant A or B (wire schema qualified on the candidate build) | V4-3 |
| A8 | Wall deadline and latency threshold values from mock/local route timing | M4, 82-M4 |
| A9 | Same-ceiling mock: pilot and main harness configs hash-equal on C/U/N/tools/deadline/repairs/stops | B1 item 4 |

## B. Needs the owner (through the PM; never from realized differences)

| # | Item | Blocks |
|---|---|---|
| B1o | Contingency X (micro-USD) inside the 400, before registration; E_avail = 400 - 40 - X | B2, C-06 |
| B2o | Principle confirmations before F0b-4 pricing, each timestamped with RC1 exposure: V3-2 GEN, option A extension, retry none, content-refusal rule, onset rule, clustering yes/no | M6, M9, m3 |
| B3o | Revision cap K per arm (before the first F0 dev iteration) | M7 |
| B4o | Legacy owner choices 1-3, 6-11 (model id/effort, dated cap, per-lane key for this study under 7A) | §9 row 1, §23 |
| B5o | Any second pilot after a no-go (only within the remaining total, E_avail reduced) | M5 |
| B6o | Registration, cap, keys and publication: separate later approvals (rulings §93 5A) | all paid steps |
| B7o | Scope of "4A bounded MG-1135" as it applies to the title/MCP wording: §93 gives the label only (U) | m9, §1 |
Done: floor n_G >= 100, 120 preferred, 2026-12-10 14:58 EST, no post-price waiver (OF). PM still records it against
the F0b-4 price date (B1 item 6).

## C. Needs engineering (implementation, fixtures, receipts)

| # | Item | Blocks |
|---|---|---|
| C1 | MG-1079 journal: B_ue counter, block-level invariant, reserve-before-send, fail closed, restart-safe | B2 |
| C2 | B2 zero-send fixture set (premium every request, concurrent/restart, partial/uncertain dispatch, one-micro boundary, block start one micro short, planted price rise) | B2, m17, M4 |
| C3 | Provider-side key limit: scope, enforcement latency, refusal-vs-429, dated receipt (else "absent") | B2 |
| C4 | MG-1101 terminal request conformance (BLOCKED; no pilot until proven) | §10, A4 |
| C5 | Harness validation after every draft in both arms; repair payload shape fixture; previous-draft policy feasibility | M1, C-11 |
| C6 | Fresh workspace per cell; planted prior-cell candidate unreadable | M8 |
| C7 | GEN adapter and census (MG-1133): hidden-range helper, over-cap schema, write-capable helper rejected; F16 table byte-diff | M12, M1 |
| C8 | Note sidecar, NE5', PB-36, NE6'; instrument/model failure classifier with planted fixtures | M3 |
| C9 | MG-1141, MG-1142, MG-1129 goldens (incl. f or g = 0), MG-1096 recorded pass | Q11, m10, pilot GO |
| C10 | Zero-cost no-send evidence classes (only if a retry rule is ever proposed) | m13 |

## D. Needs non-writer reviewers (after A-C; v6 §25 packets)

| # | Item | Reviewer |
|---|---|---|
| D1 | Independent d\* reproduction under the registered rule; m1 boundary re-run; m2 bound 9; precision grid row | ST |
| D2 | Written liability proof (<= 400,000,000 micro-USD) and kappa coverage of every priced class | ST |
| D3 | G1 representativeness; decision-table hash before writer's first input; choice log; change log <= K | RT |
| D4 | Writer isolation: access/input logs, pool 178, seal before pilot, salt commitment | CU |
| D5 | Q9 R provenance and threshold-move log | Q9R |
| D6 | Edits to b98 parts 2-5 named by v6 §24 (P2 §5 d\* column and T -> GEN; P3 money; P4 M2/M3/m11 and n2 label; P5 m16 citation) and the b76 register refresh (b103 §3.4 step 7) | writer, then RT |

## Count

Open items: A 9, B 7 (floor done, not counted), C 10, D 6 = **32**. All 48 scored rows remain open until their PASS; B1
and B2 block F0 exit, registration and the pilot.
