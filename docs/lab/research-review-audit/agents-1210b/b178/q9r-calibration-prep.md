# b178: Q9R calibration run sheet for Q9-1..Q9-3 (from q9-rule-v3)

Doc-only, 2026-12-10 (EST), outcome-blind. Source: `q9-q11/q9-rule-v3.md` at HEAD aae322e60 (blob sha256
473dfbe7...59e1) only, plus the one watch item of b169 N2 for set (a). Section numbers below are q9-rule-v3's. Case ids
and expected values live in `q9-cases-v3.md` and are not restated. Nothing built, run, sent or spent; no run output
read. Every result slot is empty and is filled only by Q9R (a research reviewer who is not the rule's writer and is blind
to arm outcomes, §10), before H2.

Tags: **[R]** needs the reference list R (or R_inj) built and hashed; **[BIN]** needs the pinned final binary (the
binary whose hash is logged before the first G1 receipt); **[CEN]** needs the MG-1145 census receipt.

What is fixed now (H1, by the rule's hash) and what may change: starting thresholds k_e = 16, k_n = 24, coverage 50% are
fixed before set (a) is scored; only these three may move, only upward; the 12-event window, the length-8 coverage floor
and the triviality filter never move (§10). R never changes after its hash (§2, §9).

## Order

1. Build R and the R_inj rows other than MG-060; hash R before the first input of the evaluation writer and of DW (§2). [R]
2. Q9-1 list check (except the MG-060 row). [R] [CEN]
3. Final binary exists: add the MG-060 row (file sha256 + binary hash), hash the complete `q9-reference-list.json`
   (= H2 "reference-list hash"). [R] [BIN]
4. Q9-2 screen. [R] [BIN]
5. Q9-3 sets (a)-(d), threshold moves logged before H2. [R] [BIN for the tool strata of (a)]
6. Q9R records PASS or not on Q9-1, Q9-2, Q9-3 before H2; the branch follows mechanically (§12).

## Q9-1: reference list and provenance (§2, §11) [R] [CEN] [BIN for the MG-060 row]

Contents: R (synthetic references only, built independently of every frozen note-producing tool of either arm); R_inj
(every MIDI or MGL file the route or its tests can load: R's rows, the planted positive sources of `q9-cases-v3.md`,
every repository dev fixture the route or its tests use, the MG-060 reference produced by the final binary).
One row per reference track with fields: path, file sha256, track index, role, producing build sha, producer, producer
parameter record, list membership, flagged.

Checks:

| # | Check | Expected | Result |
|---|---|---|---|
| 1-1 | Every row has every field | 0 missing fields | |
| 1-2 | Provenance test (a) producer is a frozen tool of either arm; (b) handler digest equals such a tool's; (c) replaying any frozen note-producing tool over its 9d domain gives a 9c match against the row [BIN for (c)] | every flagged row is in R_inj only; 0 flagged rows in R | |
| 1-3 | R_inj row count = non-drum tracks summed over all R_inj files | equal | |
| 1-4 | R holds at least one file with >= 3 non-drum tracks from which every planted positive can be cut (RA, RC) | yes | |
| 1-5 | List hash identical in both arms' protocol copies | identical | |
| 1-6 | Census receipt check (§11): R_inj file set = receipt's reference sources (paths and sha256); file count = the R_inj file count in the list [CEN] | equal sets, equal counts | |
| 1-7 | MG-060 row added with file sha256 and final binary hash before the 9d screen [BIN] | present | |

PASS rule (Q9-1): every row has every field; no row in R is flagged; the list hash is the same in both arms' protocol
copies (§2). 1-3, 1-4 and 1-6 are list-failure conditions under §2 and §11 (1-4 failing fails Q9-1 by name).
Q9-1 verdict: ______  Q9R id: ______  EST time: ______  record hash: ______

## Q9-2: arm-neutral tool screen, 9d (§9) [R] [BIN]

Contents: every note-producing tool offered to either arm, run on the final binary, after the MG-060 row is in R_inj
and before H2, over its declared domain: boolean/enum every value; integer range of width <= 128 every value; wider
range with the tool's own discretisation every discretised value; wider range without one min, max, default, 16 evenly
spaced points and 16 seeded random points; seed a declared range of 32 seeds plus a disjoint control range of 32.
Combinations: full cross product if <= 100,000 elements, else a pairwise covering design with its size stated. Every
output goes through the §6 fail rule against R.

| Tool | Domain per parameter | Combination size (cross product or pairwise) | Collisions, declared range | Collisions, control range | Restriction applied (y/n, loss of scope) |
|---|---|---|---|---|---|
| | | | | | |

PASS rule (Q9-2): 0 collisions in the declared range and 0 in the control range, and Q9R accepts the bound in writing.
A collision is resolved only by narrowing that tool's declared domain before H2, rerunning the screen on it and
recording the lost scope; never by changing or re-hashing R (a row that provenance test (c) flags at the screen stays
in R and counts as a collision), never by suppressing an injected reference, re-parameterising after the pilot or
dropping GEN-only failures. Unresolved before H2 = no Q9-2 PASS.
No claim of exhaustiveness for a continuous or unbounded parameter.
Q9R written bound acceptance: ______  Q9-2 verdict: ______  EST time: ______  record hash: ______

## Q9-3: calibration on disjoint synthetic sets (§10) [R] [BIN for the tool strata]

Thresholds in force before (a) is scored: k_e = 16, k_n = 24, coverage 50%.

| Set | Contents | How built | Inputs | Expected | Result |
|---|---|---|---|---|---|
| (a) | >= 100 independent synthetic songs, briefs and seeds disjoint from R; named strata: GEN-tool stratum (outputs of GEN's note-producing tools) and P+ stratum | synthetic briefs and seeds disjoint from R; tool strata produced by each arm's note-producing tools [BIN] | R [R]; final binary for the strata [BIN]; stratum sizes stated | 0 false fails overall and 0 in each stratum | n = ___; false fails overall ___; GEN stratum ___ / ___; P+ stratum ___ / ___ |
| (b) | the common-pattern negatives of `q9-cases-v3.md` | as the case file's builder rules (C52 condition included by reference, design §6) | case file; R (RA, RC tracks) [R] | each case's expected value | ___ of ___ match |
| (c) | the planted positives of `q9-cases-v3.md` | as the case file's builder rules, cut from R's planted source tracks | case file; R [R] | every planted positive fails (also after any threshold move) | ___ of ___ fail |
| (d) | separate final validation set: >= 50 songs plus every planted case | disjoint from (a) | R [R]; thresholds in force after any move | reproduces every expected value | n = ___; ___ of ___ reproduced |
| recomp | Q9R's own recomputation of every expected value in `q9-cases-v3.md` | Q9R's independent implementation | case file | agrees with every expected value | ___ of ___ agree; disagreements listed: ___ |
| hashes | both arms' fixture verdicts | hashed | verdict files | both hashed | GEN hash ___; P+ hash ___ |

PASS rule (Q9-3): 0 false fails in (a) overall and in each stratum; every planted positive fails; (d) reproduces every
expected value; Q9R's recomputation agrees with every expected value; both arms' fixture verdicts hashed. A disagreement
in the recomputation (including the ruled outcome of case Q9-C21, §13.4) leaves Q9-3 without a PASS. Report "0 of 100"
only as "bounds the false-fail rate below about 3% (one-sided 95%)", never as "zero".

Watch item for set (a) (b169 N2, no rule change): one mismatching near-extension event can bring a trivial periodic
run back past the filter (seen with a C09/C10-style arpeggio song padded with original notes on shifted diagonals
against a 32-event arpeggio R track: near 29, 9c = 0). Keep long periodic trivial tracks out of R, and log for (a)
whether any false fail or near-threshold run has this pattern: ______

Threshold-move log (only k_e, k_n, coverage share; upward only; before H2 and before any arm data):

| EST time | Calibration run id | Threshold | From | To | Reason | Every planted positive still fails (y/n) |
|---|---|---|---|---|---|---|
| | | | | | | |

Values in force at H2 (the F7 thresholds): k_e ___ k_n ___ coverage ___%
Q9-3 verdict: ______  EST time: ______  record hash: ______

## Branch at H2 (§12, mechanical)

PASS recorded on all of Q9-1, Q9-2, Q9-3 before H2: primary rule; H2 states the branch with the hash of Q9R's PASS
record. Otherwise: automatic fallback (9c descriptive in both arms; 9a, 9b stay in Q); H2 states "no Q9R PASS on
Q9-1..Q9-3 before H2". No owner words, no third option, never switched after H2 or after a pilot send.
Branch: ______  PASS record hash or fallback statement: ______
