# b178 v2: Q9R calibration run sheet for Q9-1..Q9-3 (from q9-rule-v3)

Doc-only, 2026-12-10 (EST), outcome-blind. Written by a new writer (not the writer of `q9r-calibration-prep.md`) to fix
b183 check 5 (`b183-h1-worksheet-check.md`, items 5.1-5.6; rulings §130). `q9r-calibration-prep.md` is not edited and is
superseded by this file. Source of every rule item: `q9-q11/q9-rule-v3.md` at HEAD 7f0d55d17 (blob sha256
473dfbe7a8e62ef252178e310012cee71a9fe051f857a3b504c3ad64f4c559e1, unchanged since b183). Section and line numbers
below are q9-rule-v3's unless marked "design" (`b105/part-1-design-v6.9.md`). Case ids and expected values live in
`q9-cases-v3.md` and are not restated. Nothing built, run, sent or spent; no run output read. Every result slot is
empty.

Q9R = "a research reviewer who is not this file's writer and is blind to arm outcomes" (§10 L152). Q9R runs or receives
the calibration (§10 L152) and records PASS or not on Q9-1, Q9-2 and Q9-3 before H2 (§12 L176). Engineering writes
`q9-reference-list.json` (§2 L39).

Tags: **[R]** needs R (or R_inj) built and hashed; **[LIST]** needs the complete `q9-reference-list.json` (MG-060 row
added, §2 L34-37); **[BIN]** needs the pinned final binary (the binary whose hash is logged before the first G1
receipt, §2 L33-34); **[CEN]** needs the MG-1145 census receipt (§11).

Fixed now (by the rule's hash at H1): starting values k_e = 16, k_n = 24 and the 50% coverage share are fixed before
set (a) is scored; only these three may move, only upward; the 12-event window, the length-8 coverage floor and the
filter are fixed (§10 L161-163). R never changes after its hash (§2, §9 L142).

## Timing constraints the rule fixes

| # | Constraint | Rule line |
|---|---|---|
| T1 | R is hashed before the first input of the evaluation writer and of DW; R never depends on a binary | §2 L28-30 |
| T2 | Every R_inj row except the MG-060 row is hashed with R | §2 L34 |
| T3 | The MG-060 row is added with its file sha256 and the final binary hash once that binary exists, before the 9d screen; the complete list is then hashed (that hash = the H2 "reference-list hash") | §2 L34-37 |
| T4 | The 9d screen runs on the final binary, after the MG-060 row is in R_inj, before H2 | §9 L127-128 |
| T5 | Starting thresholds fixed before (a) is scored; every move logged before H2 and before any arm data exists | §10 L161-163 |
| T6 | Q9R records PASS on Q9-1, Q9-2, Q9-3 before H2 for the primary rule | §12 L176 |

**Not fixed by the rule:** the order of the Q9-2 screen and the Q9-3 calibration, and the thresholds (starting or moved)
at which the 9d screen and provenance test (c) are judged. The rule says only "§6 thresholds" (§2 L46) and "through §6
against R" (§9 L129). This sheet does not fix them. The slots below record what was used.

Suggested sequence (convenience only, not a rule requirement; T1-T6 are the only binding constraints):
1. Build R and the R_inj rows other than MG-060; hash R (T1, T2). [R]
2. Final binary exists: add the MG-060 row; hash the complete list (T3). [R] [BIN] [LIST]
3. Q9-1 checks, all on the complete list. [LIST] [CEN] [BIN for test (c)]
4. Q9-2 screen and Q9-3 calibration, in either order (T4, T5). [R] [BIN]
5. Q9R records the verdicts before H2 (T6); the branch follows mechanically (§12).

## Hash and timing slots

| Item | Rule line | Value | EST time | Check |
|---|---|---|---|---|
| R hash (sha256) | §2 L28-30 | ______ | ______ | R-hash time < evaluation writer first input time ______ and < DW first input time ______ (y/n) ______ |
| Complete reference-list hash (`q9-reference-list.json`, = H2 "reference-list hash") | §2 L35-37 | ______ | ______ | MG-060 row present before hashing (y/n) ______; hash time < 9d screen start ______ (y/n) ______ |
| Final binary hash (in the MG-060 row) | §2 L33-36, L40 | ______ | ______ | equals the binary hash logged before the first G1 receipt (y/n) ______ |

## Q9-1: reference list and provenance (§2, §11) [R] [LIST] [CEN] [BIN for test (c)]

Contents: R (only synthetic references built independently of every frozen note-producing tool of either arm, §2
L28-30); R_inj (every MIDI or MGL file the study route or its tests can load: R's rows, the planted positive sources of
`q9-cases-v3.md`, every repository dev fixture used by the route or its tests, the MG-060 reference as produced by the
pinned final binary, §2 L31-34). One row per reference track with fields: path, file sha256, track index, role,
producing build sha, producer, producer parameter record, list membership, flagged (§2 L39-42).

Every check below is recorded only after the complete list exists (MG-060 row added, T3), so that it covers every row.
Checks 1-3, 1-5 and 1-6 cannot be run before then: 1-3 counts the MG-060 file's tracks, 1-5 compares the complete-list
hash, and 1-6 compares the full R_inj file set.

| # | Check | Expected | Consequence as the rule states it | Result |
|---|---|---|---|---|
| 1-1 | Every row has every field (§2 L39-42) | 0 missing fields | "A row with a missing field fails the list" (§2 L47); also a Q9-1 pass condition (§2 L53) | |
| 1-2 | Provenance test: flagged iff (a) producer is a tool in either arm's frozen tool set; (b) producer's handler digest equals such a tool's; (c) replaying any frozen note-producing tool over its 9d domain gives a 9c match against the row's track (§2 L44-46) [BIN for (c)] | 0 flagged rows in R; flagged rows in R_inj only | "No row in R is flagged" is a Q9-1 pass condition (§2 L53-54). Thresholds used for (c): k_e ___ k_n ___ coverage ___% | |
| 1-3 | Row count of R_inj = non-drum tracks summed over all R_inj files (§2 L49-50) | equal | The rule states the expected count and no consequence (§2 L49-50); left to Q9R | |
| 1-4 | R holds at least one file with >= 3 non-drum tracks from which every planted positive can be cut (RA, RC) (§2 L50-51) | yes | "otherwise Q9-1 fails" (§2 L51) | |
| 1-5 | Complete-list hash identical in both arms' protocol copies (§2 L53-54) | identical | Q9-1 pass condition (§2 L53-54) | |
| 1-6 | Census receipt check: set of R_inj files = set of reference sources in the receipt (same paths and sha256); file count = R_inj file count in `q9-reference-list.json` (§11 L169-172) [CEN] | equal sets, equal counts | A mismatch fails the census check (§11 L171-172); the rule does not tie it to Q9-1; left to Q9R | |
| 1-7 | MG-060 row added with file sha256 and final binary hash, before the 9d screen (§2 L34-36) [BIN] | present | Timing constraint T3 | |

PASS rule (Q9-1), as §2 L53-54: every row has every field; no row in R is flagged; the list hash is the same in both
arms' protocol copies. (Q9-1 also fails if check 1-4 fails, §2 L51.)
Q9-1 verdict: ______  Q9R id: ______  EST time: ______  record hash: ______

## Q9-2: arm-neutral tool screen, 9d (§9) [R] [LIST] [BIN]

Contents: every note-producing tool offered to either arm, run on the final binary after the MG-060 row is in R_inj and
before H2, over its declared domain (§9 L127-129): boolean or enum, every value; integer range of width <= 128, every
value; wider integer or real with the tool's own discretisation, every discretised value; wider without one, min, max,
default, 16 evenly spaced points and 16 seeded random points; seed, a declared range of 32 seeds plus a disjoint control
range of 32 (§9 table L131-137). Combinations: the full cross product if it has at most 100,000 elements, else a
covering design in which every pair of parameter values occurs at least once, with its size stated (§9 L139-140).
Every output goes through §6 against R (§9 L129).

Thresholds used for the screen (not fixed by the rule; recorded): k_e ___ k_n ___ coverage ___%

| Tool | Domain per parameter | Combination size (cross product or pairwise) | Collisions, declared range | Collisions, control range | Narrowed? (y/n) | Narrowed domain | Rerun collisions, declared / control | Loss of treatment scope recorded |
|---|---|---|---|---|---|---|---|---|
| | | | | | | | | |

PASS rule (Q9-2), as §9 L141-142: 0 collisions in the declared range and 0 in the control range; Q9R accepts the bound
in writing. A collision is resolved only by restricting the tool before H2: its declared domain is narrowed, the screen
is rerun on the restricted domain and the loss of treatment scope is recorded (§9 L142-144); otherwise Q9-2 has no PASS
and §12 applies. Not allowed: changing R or re-hashing it, including moving a row of R that test (c) flags at the
screen (it stays in R and in the hashed list; the flag is a collision resolved as above); suppressing a genuine
injected reference; re-parameterising after the pilot; dropping GEN-only failures (§9 L145-148). A collision not
resolved before H2 leaves Q9-2 without a PASS (§9 L148). The report never claims exhaustiveness for a continuous or
unbounded parameter (§9 L140-141).
Q9R written bound acceptance: ______  Q9-2 verdict: ______  EST time: ______  record hash: ______

## Q9-3: calibration on disjoint synthetic sets (§10) [R] [BIN for the tool strata]

Thresholds in force before (a) is scored: k_e = 16, k_n = 24, coverage 50% (§10 L161).

| Set | Contents (§10 L153-156) | Inputs | Expected | Result |
|---|---|---|---|---|
| (a) | >= 100 independent synthetic songs from briefs and seeds disjoint from R, including outputs of each arm's note-producing tools as named strata (GEN-tool stratum, P+ stratum) | R [R]; final binary for the strata [BIN]; stratum sizes stated | 0 false fails overall and 0 in each stratum | n = ___; false fails overall ___; GEN stratum ___ / ___; P+ stratum ___ / ___ |
| (b) | the common-pattern negatives of `q9-cases-v3.md` (builder rules as the case file; the C52 condition is in design §6 L117-119) | case file; R (RA, RC tracks) [R] | each case's expected value | ___ of ___ match |
| (c) | the planted positives of `q9-cases-v3.md` | case file; R [R] | every planted positive fails, also after any threshold move (§10 L164) | ___ of ___ fail |
| (d) | a separate final validation set of >= 50 songs plus every planted case | R [R]; thresholds in force after any move | reproduces every expected value | n = ___; ___ of ___ reproduced |
| recomp | Q9R's independent recomputation of every expected value in `q9-cases-v3.md` (includes the ruled outcome of Q9-C21, §13.4) | case file | agrees with every expected value | ___ of ___ agree; disagreements listed: ___ |
| hashes | both arms' fixture verdicts | verdict files | both hashed | GEN hash ___; P+ hash ___ |

PASS rule (Q9-3), as §10 L156-159: 0 false fails in (a) overall and in each stratum; every planted positive fails; (d)
reproduces every expected value; Q9R's independent recomputation agrees with every expected value in
`q9-cases-v3.md`; both arms' fixture verdicts hashed. A disagreement in the recomputation, including on Q9-C21, leaves
Q9-3 without a PASS (§13.4 L198-199). "0 of 100" is reported only as "bounds the false-fail rate below about 3%
(one-sided 95%)", never as "zero" (§10 L158-159).

Threshold-move log (only k_e, k_n, coverage share; upward only, toward fewer fails; each move logged with EST time,
calibration run id and reason, before H2 and before any arm data exists; every planted positive must still fail after
a move; §10 L161-164):

| EST time | Calibration run id | Threshold | From | To | Reason | Every planted positive still fails (y/n) |
|---|---|---|---|---|---|---|
| | | | | | | |

Values in force at H2 (the F7 thresholds, §10 L164-165): k_e ___ k_n ___ coverage ___%
Q9-3 verdict: ______  EST time: ______  record hash: ______

## Branch at H2 (§12, mechanical)

- **Fairness shown** = Q9R has recorded PASS on Q9-1, Q9-2 and Q9-3 before H2 (§12 L176). Then the primary rule
  applies; results may say only "no listed reference material above the stated threshold" (§1 L20).
- Otherwise the fallback applies automatically: "9c descriptive for every cell in both arms; 9a and 9b stay in Q;
  results say 'no injection of listed reference material' only" (§12 L177-178; also §1 L20-21).
- Nobody chooses the branch and no owner words are needed; it follows from the state of the Q9R record at H2 (§12
  L178-179).
- The H2 record states the branch with the hash of Q9R's PASS record, or "no Q9R PASS on Q9-1..Q9-3 before H2" (§12
  L179-180).
- No third option, **no per-cell or per-arm scope**, never switched after H2 or after a pilot send (§12 L180-181).
- **In both branches** the sensitivity row "9c failures that replay from a GEN tool call" is pre-specified in the
  protocol (§12 L181-182; §8 L120-121).
- Results never claim that a song is original, copyright clearance or the absence of copied material in general (§1
  L21-22).

Branch: ______  PASS record hash or fallback statement: ______
Results wording used (primary or fallback text, as above): ______
Sensitivity row "9c failures that replay from a GEN tool call" present in the protocol (y/n): ______
Scope applied to every cell in both arms, no per-cell or per-arm split (y/n): ______

## Note: not a rule item (b169 N2)

b169 N2 observed that one mismatching near-extension event can bring a trivial periodic run back past the filter (a
C09/C10-style arpeggio song padded with original notes on shifted diagonals, against a 32-event arpeggio R track: near
29, 9c = 0). This is background only. q9-rule-v3 contains no such item: the note places no constraint on how R is
built, adds no check and has no result slot, and Q9-1..Q9-3 are judged on the rule text alone.

## Change list (v2 against `q9r-calibration-prep.md`)

1. b183 5.1: the b169 N2 watch item, its "keep long periodic trivial tracks out of R" instruction and its log slot are
   removed from the Q9-3 section; N2 is kept only as the separate note "not a rule item".
2. b183 5.2: the "list-failure conditions" sentence is removed; each Q9-1 check now states its consequence exactly as
   the rule gives it (1-1 fails the list; 1-4 fails Q9-1; 1-3 none stated; 1-6 fails the census check, linkage to Q9-1
   left to Q9R).
3. b183 5.3: the fixed Order section is replaced by the rule's own timing constraints T1-T6 and a sequence marked as
   suggested only; the sheet states that the rule fixes neither the Q9-2/Q9-3 order nor the thresholds for 9d and test
   (c), and adds slots recording the thresholds used.
4. b183 5.4: every Q9-1 check is recorded only after the complete list exists; 1-3, 1-5 and 1-6 are marked as needing it
   ([LIST]).
5. b183 5.5: slots added for the R hash value and its time against the evaluation writer's and DW's first inputs, the
   complete reference-list hash (H2 "reference-list hash"), the final binary hash, and the narrowed-domain rerun
   (narrowed domain, rerun collisions, loss of scope).
6. b183 5.6: the Branch section now carries all §12 points: the fallback's "no injection of listed reference material"
   wording, no per-cell or per-arm scope, and the sensitivity row pre-specified in both branches, each with a slot.
7. Source line now names q9-rule-v3 only (the b169 reference is moved to the note); rule line numbers cited per item.
