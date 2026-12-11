# RP-196: the 50 red-team lines of the 400 USD study design, v6 text and non-writer PASS (CR-17)

Date: 2026-12-10 (EST). Author: research (doc-only). Research ledger feature RP-196, spec
`specs/rp-196-50-red-team-lines/`. Outcome-blind: no run output, cells file, MidiGenesis-out folder or
rulings-2026-12-10.md was read; no holdout path was opened or searched. No design, disposition or frozen file was edited.

**PASS rule (steer.md 844e3741f §1 and §8; design §25).** A line closes only when a named reviewer of its §25 group, who
wrote none of design v6-v6.6, records PASS with an evidence path. Prose alone closes nothing. The author of this table is
not a §25 reviewer and fills no PASS cell; the "text check" column is a mechanical note (the row's `[v6: id]` tag is
present under the cited headings), **not a PASS**. ("v6-v6.6" is stricter than the ledger row's "v6-v6.5": v6.6 is now
committed.)

Sources (read at the named commit):

| Source | Commit | Used for |
|---|---|---|
| agents-1210b/b103/part-1-b1-b2-rows.md §3.1-3.2 | 6470ba5b5 | the 50 ids, dispositions, closure evidence per row |
| agents-1210b/b101-v5-redteam.md | 09cc69fc5 | b101 severities (2 blockers, 13 majors, 17 minors, 2 notes) |
| agents-1210b/b82-v3-redteam.md, b89-v4-vs-r5-conflicts.md | as committed | inherited rows (b82 X1 blocker; M majors; m minors; b89 conflicts unrated) |
| agents-1210b/b105/part-1-design-v6.md §24 | 2cdff825d | row -> sections -> change |
| agents-1210b/b105/part-1-design-v6.6.md (tags, §25 groups) | 0f22c0c34 | current sections (headings equal v6.5 at f8ed5578f), review groups |
| agents-1210b/b105/part-1-v6-changes.md | 2cdff825d | owed items A1-A9 (F0b-4), B1o-B7o (owner), C1-C10 (engineering), D1-D6 (reviewers) |
| agents-1210b/b105/part-1-v6.5-dispositions.md, part-1-v6.6-changes.md | f8ed5578f, 0f22c0c34 | b140 annex |

Section cites are the union of v6 §24 and the v6.6 tags. They are re-checked when RP-190's final text exists (RP-190 is
in progress; v6.6 is its latest committed draft). Owner items B1o-B3o are now answered by the 17:50 EST H1 literals
(b136: X, principles, K = 3); the owed column says so where it applies.

## 1. The 50 lines

| # | Id | Source | Severity | Disposition | Sections (v6.6) | Change (v6 §24) | Group (reviewers) | Closure evidence (b103 §3.2) | Owed (b105 v6-changes A-D) | Text check (author, not a PASS) | PASS reviewer | PASS verdict | PASS evidence |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | B1 | b101 | blocker | ACCEPT | 1, 12, 14, 14.1, 16, 21, 22, 23, 23a | at-cap estimand d*; pilot at main C/U/N; G1 4/40 per arm, G2, G3 numbers; d* column in b98 P2 §5 | Guards (RT, ST, PM) | b103 §1.7 items 1-6: F0b-4 both-arm G1 receipt, ST d* re-run, same-ceiling mock, decision-table hash, owner floor record | A1, A2, A9, D1, D3; floor record RP-191 (written, uncommitted) | tag present in v6.6 (1, 12, 14.1, 16, 21, 22) |  |  |  |
| 2 | B2 | b101 | blocker | ACCEPT | 9, 13, 13.1, 16, 20, 21 | eight quantities, B_ue, kappa, U = ceil(kappa C) + rho, invariant, block containment, X inside 400 | Money (EL, ST, RT, PM) | §2 text; zero-send fixture set (R11 §13.6); ST liability proof; provider-limit receipt or "absent" | A1, A3, C1, C2, C3, D2; X set by owner 17:50 (b136) | tag present in v6.6 (9, 13, 13.1, 16, 21) |  |  |  |
| 3 | M1 | b101 | major | ACCEPT | 2, 5, 9, 20 | validation as harness step in both arms; no validation tool in GEN | Arm fairness (EL, RT) | census: no validation tool in GEN; one identical validation per draft in both arms | A5, C5, C7 | tag present in v6.6 (2, 5, 9, 20) |  |  |  |
| 4 | M2 | b101 | major | ACCEPT WITH AMENDMENT | 5, 8, 23 | R independent of handler output; screen domain; 9c fallback dated before pilot | Endpoint (Q9R, oracle-independence reviewer, ST) | Q9 calibration report: R provenance, declared domain, dated 9c fallback; threshold-move log | A5, A6, D5 | tag present in v6.6 (5, 8, 23) |  |  |  |
| 5 | M3 | b101 | major | ACCEPT | 7, 12, 16, 18, 20 | model vs instrument classification; pilot no-go; sensitivity | Endpoint (Q9R, oracle-independence reviewer, ST) | hashed classification rule; planted instrument- and model-defect fixtures | C8 | tag present in v6.6 (7, 12, 18, 20) |  |  |  |
| 6 | M4 | b101 | major | ACCEPT WITH AMENDMENT | 9, 11, 18 | key headroom per block; dedicated lane; latency threshold + unknown; per-arm counts | Money (EL, ST, RT, PM) | start-rule fixture one micro short refuses; deadline and latency threshold in decision table | A8, C2 | tag present in v6.6 (9, 11, 18) |  |  |  |
| 7 | M5 | b101 | major | ACCEPT WITH AMENDMENT | 12 | no-go ends design; no automatic second pilot | Guards (RT, ST, PM) | v6 text and owner packet item | second-pilot sentence deleted (b140-F16); reviewer only | tag present in v6.6 (12) |  |  |  |
| 8 | M6 | b101 | major | ACCEPT | 23 | choice order and timestamped exposure log | Timing (RT, PM) | timestamped choice log, every principle dated before F0b-4 pricing | owner principle literals 17:50 (b136); F0b-4 receipt date; D3 | tag present in v6.6 (23) |  |  |  |
| 9 | M7 | b101 | major | ACCEPT | 21 | one template, revision cap K, change log | Arm fairness (EL, RT) | hashed per-arm change log at F0 exit, revisions <= K | K = 3 literal (b136); dev change log; D3 | tag present in v6.6 (21) |  |  |  |
| 10 | M8 | b101 | major | ACCEPT | 3, 5, 20 | fresh workspace per cell; census fixture | Arm fairness (EL, RT) | planted prior-cell candidate unreadable | C6 | tag present in v6.6 (3, 5, 20) |  |  |  |
| 11 | M9 | b101 | major | ACCEPT | 3.1, 4, 10, 18, 23a | decision table with numbers or yes/no | Guards (RT, ST, PM) | decision-table hash precedes writer's first input hash | H1 hash; D3 | tag present in v6.6 (3.1, 4, 10, 18, 23a) |  |  |  |
| 12 | M10 | b101 | major | ACCEPT | 14, 21, 23 | F0 item 1 = owner floor; coarse path withdrawn | Guards (RT, ST, PM) | owner floor record dated before F0b-4 | RP-191 record (written, uncommitted); F0b-4 receipt date | tag present in v6.6 (14, 21) |  |  |  |
| 13 | M11 | b101 | major | ACCEPT | 3, 3.1 | pool 178, one sealed order, core = first n_G, writer logs, CU | Writer isolation (CU) | CU attestation, access and input logs (no Q field), 150 + 8 + 20 = 178, seal before pilot | D4; CU per owner L3 (session not yet started) | tag present in v6.6 (3, 3.1) |  |  |  |
| 14 | M12 | b101 | major | ACCEPT | 4, 5, 9 | F16 table verbatim in both; no hidden-constraint helper | Arm fairness (EL, RT) | byte-diff shows the F16 table; hidden-range helper rejected | A5, C7 | tag present in v6.6 (4, 5, 9) |  |  |  |
| 15 | M13 | b101 | major | ACCEPT | 14 | E_avail in the formula | Money (EL, ST, RT, PM) | registration template names E_avail | A1 | tag present in v6.6 (14) |  |  |  |
| 16 | m1 | b101 | minor | ACCEPT | 14 | integer truncated thresholds | Guards (RT, ST, PM) | boundary script re-run matches b102 §1.3 | D1 | tag present in v6.6 (14) |  |  |  |
| 17 | m2 | b101 | minor | COUNTER | 14 | blocks kept; up to 9 unused pairs disclosed | Guards (RT, ST, PM) | COUNTER text with up to 9 pairs (b103 §3.3) | D1 | tag present in v6.6 (14) |  |  |  |
| 18 | m3 | b101 | minor | ACCEPT | 9, 11, 12, 18, 23 | retry none; option (b) and retry pot deleted | Money (EL, ST, RT, PM) | one retry sentence | retry none literal (b136); reviewer only | tag present in v6.6 (9, 12) |  |  |  |
| 19 | m4 | b101 | minor | ACCEPT | 13 | eight quantities (b103 §2.1 supersedes "six") | Money (EL, ST, RT, PM) | one definition each of eight quantities | reviewer only | tag present in v6.6 (13) |  |  |  |
| 20 | m5 | b101 | minor | ACCEPT | 3.1, 16 | L-brief limitation item | Writer isolation (CU) | cross-ref to the L-brief limitation | reviewer only | tag present in v6.6 (3.1) |  |  |  |
| 21 | m6 | b101 | minor | ACCEPT | 3.1, 16 | symmetry wording | Arm fairness (EL, RT) | symmetry wording | reviewer only | tag present in v6.6 (3.1) |  |  |  |
| 22 | m7 | b101 | minor | ACCEPT | 16 | no equivalence test registered | Guards (RT, ST, PM) | margin text | D1 | tag present in v6.6 (16) |  |  |  |
| 23 | m8 | b101 | minor | ACCEPT | 16, 23 | 0.15-0.20 margin; precision grid row | Guards (RT, ST, PM) | precision grid row at funded n_G | D1 | tag present in v6.6 (16, 23) |  |  |  |
| 24 | m9 | b101 | minor | ACCEPT | 1 | title | Arm fairness (EL, RT) | title | B7o (MG-1135 wording scope); reviewer | tag present in v6.6 (1) |  |  |  |
| 25 | m10 | b101 | minor | ACCEPT | 16 | McNemar in same sentence when min(f, g) <= 2 | Endpoint (Q9R, oracle-independence reviewer, ST) | golden with f or g = 0 | C9 | tag present in v6.6 (16) |  |  |  |
| 26 | m11 | b101 | minor | ACCEPT | 8 | thresholds as starting values, moves logged | Endpoint (Q9R, oracle-independence reviewer, ST) | Q9 calibration report; log of each threshold move | A6, D5 | tag present in v6.6 (8) |  |  |  |
| 27 | m12 | b101 | minor | ACCEPT | 13, 20 | proven tokenizer bound | Money (EL, ST, RT, PM) | worst-case tokenizer fixtures | A3 | tag present in v6.6 (13, 20) |  |  |  |
| 28 | m13 | b101 | minor | ACCEPT | 11 | zero-cost no-send evidence | Money (EL, ST, RT, PM) | no-send class fixtures | C10 | tag present in v6.6 (11) |  |  |  |
| 29 | m14 | b101 | minor | ACCEPT | 12, 15, 22 | actor input logs, no Q field | Writer isolation (CU) | actor access and input logs, no Q field | D4 | tag present in v6.6 (12, 15, 22) |  |  |  |
| 30 | m15 | b101 | minor | ACCEPT | 3 | salt commitment and reveal | Writer isolation (CU) | salt commitment hash in freeze record | D4 | tag present in v6.6 (3) |  |  |  |
| 31 | m16 | b101 | minor | ACCEPT | 9, 10, 11 | one stop list | Arm fairness (EL, RT) | one stop list at P1:157 and P5:48 | b98 P5 citation (D6); reviewer | tag present in v6.6 (9, 10, 11) |  |  |  |
| 32 | m17 | b101 | minor | ACCEPT | 13 | price re-check per block | Money (EL, ST, RT, PM) | planted price-rise stop (also PM) | C2 | tag present in v6.6 (13) |  |  |  |
| 33 | 82-X1 | b82 | blocker | ACCEPT | 12, 16, 23a | saturation flag + G1-G3 | Guards (RT, ST, PM) | decision table carries the 0.10/0.90 flag and G1-G3 | H1 decision table; D3 | tag present in v6.6 (12, 16, 23a) |  |  |  |
| 34 | 82-M1 | b82 | major | ACCEPT | 1, 2 | title; at most N validations, counts per arm | Arm fairness (EL, RT) | m9 title + M1 fixture + "at most N validations per attempt, counts per arm" | C5; B7o | tag present in v6.6 (1, 2) |  |  |  |
| 35 | 82-M3 | b82 | major | ACCEPT | 1, 2 | fact block in 23a; contrast label | Arm fairness (EL, RT) | fixed fact block in decision table; contrast label | H1 decision table | tag present in v6.6 (1) |  |  |  |
| 36 | 82-M4 | b82 | major | ACCEPT | 11, 12 | latency class; pilot at main C | Arm fairness (EL, RT) | M4 fixture + same-ceiling mock | A8, A9, C2 | tag present in v6.6 (11) |  |  |  |
| 37 | 82-M8 | b82 | major | ACCEPT | 7, 16 | truncation counts; instrument rule | Endpoint (Q9R, oracle-independence reviewer, ST) | per-arm truncation counts + M3 fixtures | C8 | tag present in v6.6 (7, 16) |  |  |  |
| 38 | 82-m2 | b82 | minor | COUNTER | 14 | as m2 (bound 9) | Guards (RT, ST, PM) | as m2, bound 9 | D1 | tag present in v6.6 (14) |  |  |  |
| 39 | 82-m3 | b82 | minor | ACCEPT | 17 | method 10 on bound tables; driver-fault cells | Endpoint (Q9R, oracle-independence reviewer, ST) | method-10 golden on a bound table; driver-fault cells per arm | C9 | tag present in v6.6 (17) |  |  |  |
| 40 | 82-m4 | b82 | minor | ACCEPT | 11 | double-halt counts | Arm fairness (EL, RT) | per-arm double-halt count + M4 sensitivity row | reviewer only | tag present in v6.6 (11) |  |  |  |
| 41 | 82-m6 | b82 | minor | ACCEPT | 3, 3.1 | salt | Writer isolation (CU) | m15 commitment hash; reveal after end record | D4 | tag present in v6.6 (3) |  |  |  |
| 42 | 82-m7 | b82 | minor | ACCEPT | 3, 3.1 | pool 178 | Writer isolation (CU) | M11 count 178 | D4 | tag present in v6.6 (3.1) |  |  |  |
| 43 | C-06 | b89 | conflict | ACCEPT | 13, 13.1 | "spent" := kappa(S + H); X only for pricing error; kappa on every request | Money (EL, ST, RT, PM) | §2.1 definitions; item 2 deleted; owner number X recorded | X literal 17:50 (b136); D2 | tag present in v6.6 (13, 13.1) |  |  |  |
| 44 | C-07 | b89 | conflict | ACCEPT | 12 | pilot at main C; M5 path | Guards (RT, ST, PM) | pilot = main C; M5 text | A9 | tag present in v6.6 (12) |  |  |  |
| 45 | C-08 | b89 | conflict | ACCEPT | 13, 13.1 | kappa on every request (U no longer under-bounds) | Money (EL, ST, RT, PM) | ST proof that kappa covers every priced class | D2 | tag present in v6.6 (13) |  |  |  |
| 46 | C-11 | b89 | conflict | ACCEPT | 9, 23a | previous-draft policy | Arm fairness (EL, RT) | decision-table line + fixture asserting identical repair payload shape per arm | C5 | tag present in v6.6 (9, 23a) |  |  |  |
| 47 | C-13 | b89 | conflict | ACCEPT | 14, 21 | floor | Guards (RT, ST, PM) | M10 owner record | RP-191 record (written, uncommitted) | tag present in v6.6 (14) |  |  |  |
| 48 | C-14 | b89 | conflict | ACCEPT | 14, 14.1, 21 | G1 numbers | Guards (RT, ST, PM) | G1 receipt numbers | A2 | tag present in v6.6 (14.1, 21) |  |  |  |
| 49 | n1 | b101 note | unscored | unscored | b98 P2 §5 | T -> GEN (no P1 text) | Notes (ST, RT) | grep T -> GEN in b98 P2 | D6: b98 stats_r8.py lines 107, 175 and output lines 44, 233 still read "T" | not in design text; b98 not edited: "T" label remains |  |  |  |
| 50 | n2 | b101 note | unscored | unscored | b98 P4 §3 | I label on Q11 reason 3 (no P1 text) | Notes (ST, RT) | I label on b98 P4 §3 reason 3 | D6: heading "Reasons for A (I)" labels all four reasons; reviewer decides | not in design text; b98 heading "(I)" present |  |  |  |

## 2. Annex: the 13 b140 majors on v6.4

Dispositions from part-1-v6.5-dispositions.md (fixed = rule written as proposed; default = research's reversible
default, RD; owner = owner literal). Groups from v6.6 §25.

| # | Id | Finding (b140, short) | v6.5 disposition | Sections | v6.6 change | Group (reviewers) | PASS reviewer | PASS verdict | PASS evidence |
|---|---|---|---|---|---|---|---|---|---|
| A1 | b140-F1 | after a pricing error or m17 halt the study may continue | default | 11, 13, 13.1, 21 | A8: m17 halt from the F0b-4 receipt on; A15 (RD mark on X-draw row) | Money (EL, ST, RT, PM) |  |  |  |
| A2 | b140-F2 | "billed check closed PASS" has no completeness rule | default | 11, 13, 23a | PARTIAL closed: stale "open past T_b halts" removed; A11 billing-pause row | Money (EL, ST, RT, PM) |  |  |  |
| A3 | b140-F3 | F0b live verification calls outside every pot | default | 12, 13, 13.3, 21, 23a | A5, A6: V as sub-pot of the pilot pot; V block end check | Money (EL, ST, RT, PM) |  |  |  |
| A4 | b140-F4 | F4 caps, W, input bound frozen before dev | fixed | 14.1, 21, 23a | none | Guards (RT, ST, PM) |  |  |  |
| A5 | b140-F5 | dev pass rule readable two ways | fixed | 13.2, 21, 23a | none | Guards (RT, ST, PM) |  |  |  |
| A6 | b140-F6 | dev-brief hashes in H1 vs writer timing; author unnamed | default | 3.1, 21, 23a | none | Writer isolation (CU) |  |  |  |
| A7 | b140-F7 | H1 cannot be hashed from the current texts | fixed (residual L2/L3/L6) | header, 23, 23a, App. Z | PARTIAL closed: A1 (L2/L3/L6 placed), A2 (byte rule), A4 (header) | Guards (RT, ST, PM) |  |  |  |
| A8 | b140-F8 | X exposure "no" vs research's context note | fixed (owner restated 18:03) | 13.1, 23 | none | Timing (RT, PM) |  |  |  |
| A9 | b140-F9 | cancel/outage have no trigger; interim Q not barred | default | 11, 23a | A9 outage restart rule; A10 status feed, cancel eligibility | Guards (RT, ST, PM) |  |  |  |
| A10 | b140-F10 | content-refusal literal vs repairable defects | fixed | 10, 11, 23a | none | Endpoint (Q9R, oracle-independence reviewer, ST) |  |  |  |
| A11 | b140-F11 | HTTP 429 unclassified | default | 11, 18, 23a | A7 pacing receipt at C_dev and before H2 | Arm fairness (EL, RT) |  |  |  |
| A12 | b140-F12 | F1 deadline unreachable under F2; G1 blind to latency | default | 1, 11, 12, 16, 21, 23a | none | Guards (RT, ST, PM) |  |  |  |
| A13 | b140-F13 | GM and ZM in no §25 group | fixed | 25 | A12 (§25 scanned part, needles) | Notes (ST, RT) |  |  |  |

b140's 7 minors (F14-F20) and the b110/b114 ids (RT-*, N*, ST-*) sit in §25 groups too but are not rows of this table
(spec Clarifications).

## 3. Counts

| Count | Value |
|---|---|
| Lines | 50 = 32 b101 scored + 10 b82 + 6 b89 + 2 b101 notes |
| Severity (50) | blocker 3 (B1, B2, 82-X1); major 17 (M1-M13, 82-M1, 82-M3, 82-M4, 82-M8); minor 22 (m1-m17, 82-m2, 82-m3, 82-m4, 82-m6, 82-m7); conflict 6 (b89); unscored 2 |
| Disposition (50) | ACCEPT 43; ACCEPT WITH AMENDMENT 3 (M2, M4, M5); COUNTER 2 (m2, 82-m2); unscored 2 |
| §25 group (50) | Guards 13; Arm fairness 12; Money 10; Endpoint 6; Writer isolation 6; Notes 2; Timing 1 |
| Section cite (50) | 48 with v6.6 sections and the tag present; 2 (n1, n2) in b98 parts, n1 text not yet applied |
| b140 annex (13) | fixed 6 (F4, F5, F7, F10, F13, F8 by owner restatement); default 7 (F1, F2, F3, F6, F9, F11, F12) |
| PASS recorded | **0 / 50** and **0 / 13** |
| Open blocker or major | **33** = 3 blockers + 17 majors in the 50, + 13 b140 majors |

## 4. What blocks the PASSes

1. **No named reviewers yet.** ST is "a fresh independent Claude review session ... named before the freeze" (owner L2,
   18:19 EST); CU is "a fresh PM-started session" (owner L3); RT, EL (lead), PM, Q9R and the oracle-independence reviewer
   need names in the H2 record. None has recorded a verdict.
2. **RP-190 final text.** Cites are against v6.6 (0f22c0c34); the lock text may still move.
3. **Receipts that do not exist yet** (b105 part-1-v6-changes): A1-A9 (F0b-4 price, G1 both arms, token bound, Q9
   calibration, deadline/latency, same-ceiling mock), C1-C10 (journal, zero-send fixtures, provider limit, harness
   validation, fresh workspace, GEN census, classifier, goldens), D1-D6 (ST d* and proofs, RT logs, CU logs, Q9R,
   b98 edits).
4. **Uncommitted inputs.** The owner floor record (RP-191, `study400-floor-trigger-record.md`) is written but not yet
   committed; B1, M10 and C-13 cite it.
5. **n1.** b98 `stats_r8.py` (lines 107, 175) and its output (lines 44, 233) still label the GEN arm "T"; the edit is
   owed (D6, handoff note in the spec folder).

## Change log

- 2026-12-10: created (RP-196); PASS columns empty.
