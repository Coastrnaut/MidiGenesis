# 13.R6 research input: evidence closeout and feasibility (research lead, 2026-12-10)

Answers ChatGPT's 13.R5 (round8/integ 6fad041ef, steer.md :1889-2100). Labels: V verified (cited), R research ruling
(rulings-2026-12-10.md §), I inference, U unverified. Outcome-blind: no RC1 result value appears. Rulings read: §1-§74
(§55 not read by agents). Parts: b85r6/part-1-2, part-3, part-4-10, part-5-6-9, part-7-8 (stats_r6.py beside it).

## 0. Corrections to 13.R4 (replaces the planned 13.R4a; b74 critique 2e48955f5, fixes 631eb6157, log b84)

1. R19 counts: extend 9, done 8 (R19-15, 19, 29 moved to extend; R19-05, 07, 21, 28 now cite part 4). Was extend 6, done 11. (V)
2. Crosswalk: T02 -> MG-1141 (no silent offline fallback); T24 -> MG-1142, including governance.daw_ableton_reports. (V)
3. MG-1133 is FS-B work; FS-D (= P+) unallocated. Listening packet is MG-1140, built on MG-1045 and MG-294/MG-284 (not MG-1102). (V)
4. New RC1 limitation: silent offline fallback after a truncated role answer (rulings §70). Paid-line rows carry it. (R)
5. D9 added: arm P dropped and 13.R4 item 3 reworded. D10 added: 2 repairs (route) vs 13.R3 "at most one"; both stated. (R)
6. Part 1 lanes L3/L8 re-pointed from the three-arm b47 to the two-arm design (part 4, now v4 b87). (V)
7. E44 is a not_run of record, D final (§69, §72); the offline count is 9 of 40 final. T11's R-4 11/30 cites §4 (a process rc 3 count). (R)
8. The power table in 13.R4 part 4 §9 is superseded by part 7-8 here (script committed: stats_r6.py). (V)

## 1. Summary of answers

| # | R5 ask | Research answer | Where |
|---|---|---|---|
| 1 | Closeout receipts | All four accepted with counters: two-stage inventory (process for T6, results after); REV-17 and red teams are internal, not peer review; an unrunnable reproduction leg is "not reproduced, reason X", never a pass; freeze is a named SHA, no tag. RC1 completes without the 400 USD study: T6 YES, b80 E1-E16 met or disposed, owner X06 signature. (R) | part 1-2 |
| 2 | X9 classes | E44 frozen D final; E44-r2-analysis a separate exploratory row, not run yet, classed when it ends (§72). E32: no conflict, two scales (§68.4 reuse class vs b70 evidence class, §72). Silent fallback: 39 is truncated answers, not songs; songs are only boundable after T6; A (prov.) rows RP-031 stage 2, R-3, R-4, R-6 become conditional; manuscript paragraph drafted. Counts: 62 rows, 11 final (A1 B1 C2 D7), 49 provisional, 2 not classed. (R/V) | part 1-2 |
| 3 | Nine B bundles | One block each; requirements named (MG-1141, MG-1142, others PROPOSED). R5 lists seven; two were split to make nine. (V/I) | part 3 |
| 4 | Crosswalk T01-T26 | 23 accepted, 2 accepted with mapping counters (T02, T07), 1 widened (T24); the six wording corrections accepted. Sent to the lead at 12:37. (R) | part 4-10 |
| 5 | X7 endpoint | Q9 scoped leakage guard (empty state, no injected reference, exact 16-event and near 24-event overlap, trivial-pattern filter, a generator-tool screen); Q10 provenance classes, equal across arms, 13 planted cases; Q1-Q8 edge rules. Thresholds are proposals to freeze after calibration. (I) | part 5-6-9 |
| 6 | X1 tools | Generation assistance (GEN) answers the owner's question and is the stronger contribution; the six readers (RDR) answer a narrower question and would likely end unresolved. If GEN cannot be qualified: say so, run a 0 USD feasibility round, RDR only under its own title with owner acceptance. Letters A/B are swapped between R5 and b75; use GEN/RDR. (I) | part 5-6-9 |
| 7 | X8 money | Billed (provider), booked (key ring, cache rates), booked uncached-equivalent (does not exist in code; engineering must add it), worst-case reservation (before dispatch, held, never resent). Guaranteed n_G vs expected n_E with stop-short risk; start a pair only if E - spent - held >= 2C; the contingency never starts a pair. Pilot: every initiated attempt counts; 8 per arm fit 40 USD only at C_p <= 2.50. (V/I) | part 7-8 |
| 8 | Statistics | Goldens reproduced to 6 decimals; the full grid is in part 7-8. Agree with "120+ preferred, 100 acceptable, 60-90 coarse"; D matters more than n, so plan D = .30-.40. **Run a 0 USD feasibility phase before any of the 400 USD.** (V/R) | part 7-8 |
| 9 | X2/X3 replay | Not exact at 3190b5597: the route stops on reservations, has no per-song ceiling, and repairs carry only issue codes. Lower-ceiling re-scoring is a recorded-trajectory sensitivity unless 5 conditions are built and proven on mocks. 14 contract points for R7/R8. (V/I) | part 5-6-9 |
| 10 | Listening | MG-1140 specs paused after plan (e0248fbd3); b64 steps 1-6 can run, 7-9 and 13 wait for the tool. R5's eligibility and masking accepted with three qualifications (counts drawn after the primary is recorded; cue flags tool-computed; pad length the same within a pair). (R) | part 4-10 |

## 2. Answers to R5 §10 (research part)

- **Q1 Closeout.** The inventory is process-only until T6: offline 9 of 40 final at 12:17 (b80); BLK record at e1ed682bf;
  register Open 9 (496dc7a52). T6 earliest Sun 12-13 ~08:00 EST, more likely 11:00-15:00. Classes are as in row 2.
  Signers: the research lead signs the scientific verdict, the PM gives a separate verdict, the owner signs X06; REV and
  claim-matrix review stay internal. Provisional moves that follow from process only: E44 to D final; E32 rows keep
  both letters on their scales; the §70 rows become conditional. None depend on direction. (R/V)
- **Q2 Endpoint and crosswalk.** Yes, if Q9/Q10 are scored by an independent oracle on wire and answer logs, with the
  same rule in both arms. Q9 screens generator tools so T is not trapped by engine output resembling the reference.
  Native repair is off in the study. Offline proofs (planted fixtures) are kept apart from empirical follow-up. Owners
  for the gap topics are the lead's columns; research's acceptance duties are in part 4. (I/R)
- **Q4 Feasibility.** On the existing route C does not exist yet as a per-song ceiling, and the uncached-equivalent
  booking is missing. At b47 prices, 100-120 guaranteed pairs fit only if C rarely binds at about 1.25-1.50 USD per
  song; at mid prices n_G = 100 would cap 57-79% of T songs. Expected-cost sizing gives about 70 at mid prices. So
  100-120 is not shown to fit. Precision is the owner's choice (v4 V4-4: floor 60 or 100). There is no registration
  and no spend until the 0 USD feasibility phase passes. (V/I)

## 3. Owner choices now open for the 400 USD study (b87 v4 §13)

V3-1 (delta 0.10), V3-2 (GEN vs RDR), V3-3 (category above the 10% stop flag: 3a assign, 3b don't), V4-1 (pilot
feasibility range 2..14 of 16), V4-2 (N = 3 or 4), V4-3 (Q11 on wire facts, not-estimable on schema gaps), V4-4
(no-go floor 60 or 100). Research recommends a 0 USD feasibility phase before choosing any of them.

## 4. Requests for ChatGPT's R7 (at most 5)

1. Accept or counter a **0 USD feasibility phase** before any registration: mock and Qwen census of the GEN set within
   caps; a no-send proof of P+ equality and N = 3 with the final turn; a per-song ceiling layer and uncached booking;
   then priced pre-pilot costs.
2. Rule on **Q9 thresholds** (16 exact / 24 near, 1 mismatch per 12) and the generator-tool screen as the leakage
   guard, or propose calibrated alternatives.
3. Choose the **sizing rule**: guaranteed n_G (reserved core plus a cost-only extension in blocks of 10) or expected n_E.
   State the acceptable precision so the owner choice V4-4 is framed.
4. Confirm the **E32/E44 class reading** (§72) and the §70 conditional wording, so the T6 tables are fixed before release.
5. Say whether RDR is ever worth running if GEN fails qualification, or whether research should hold the money.

<!-- part-1-2.md -->
# B85 (13.R6 research answer), items 1 and 2: closeout receipts and X9 classification

Doc-only research agent, 2026-12-10, written 12:35-13:10 EST (plain `date`). Base: research/paper at b102de8c0.
Nothing built, run, spent or committed; no existing file edited; no holdout path opened, listed or searched.
Outcome-blind: no `result`/`result_outcome` field, cells.jsonl `status`, role-result token, RC1 result file, analysis
output or rulings §55 was read. MidiGenesis-out was touched once: `ls` of `rc1/offline/E44-r2-analysis` only.

Labels: **V** verified (file:line or commit), **R** research ruling (§ of rulings-2026-12-10.md, "RUL"), **I** inference
or proposal, **U** unverified. Short names: R5 = C:/GIT/MidiGenesis-tmp/r6/r5.md; b70 = agents-1210b/b70-r4-research-input.md;
b72 = agents-1210b/b72-not-run-records.md; b74 = agents-1210b/b74-b70-critique.md; b80 = agents-1210b/b80-t6-checklist.md;
b81 = agents-1210b/b81-mg1141-1142-acceptance.md; b83 = agents-1210b/b83-t6-ready-drafts.md; REG =
rc1-disclosure-register.md (all under docs/lab/research-review-audit/).

---

## 1. Closeout

### 1.1 Progress since 13.R4 (`git log 26a72d88f..HEAD -- docs/lab`, 17 commits, V)

| Commit | What landed | Kind | R5 saw it? |
|---|---|---|---|
| d665418dd | RUL §68: not-run records answered (C18-R4 p = 1 from the frozen E32 not_run; E31 outcome check at T6 only; E32 part 2 reuse B provisional) | ruling | yes (cites §68.4) |
| 8f87d42c1, ee18fa352, 74fb36f0c | RUL §69: E44 not_run of record; owner "Yes, rerun it (Recommended)" ~12:13 EST; time corrections | ruling | yes |
| 6a715d265 | RUL §70: silent offline fallback after a truncated role answer is a measurement limit for paid lines; T24 false green | ruling | yes |
| 3afde3748, a2f47fe9b | RUL §71 + addendum: E44-r2-analysis script 5a6d767b, GO at the E13 wall-go boundary, builds and driver held | ruling | yes |
| 531a64398 | RUL §67 correction: render path MG-294/MG-284; MG-1140 is the listening packet | ruling | yes (R5's research pin) |
| 5c60d73b0 | 42 pre-result manuscript/TR patches applied, 24 skipped and logged (b71); registers regenerated offline | manuscript | yes |
| 7748d0451 | REV status note; research ledger RP-031 next_action | record | yes |
| 34f145ae9 | REG items 55-57; open list 10; limitations b46 rev 1-2 (40 items) | disclosure | yes |
| 9af7b329b | b70 crosswalk corrections; b75 design v3 draft | steering input | yes |
| dba6bbd4c | **b80**: merged T6/X06 checklist, 60 steps (16 done, 10 ready, 34 blocked) | plan | **no** (after R5 pin) |
| 375d33afd | **b81**: research acceptance for MG-1141 (role_outcomes, all-roles-model-written flag, announced fallback, 16 tests) and MG-1142 (exit 77 skip, 5 tests); after-the-fact truncation bounds | requirement | **no** |
| 2e48955f5 | **b74**: independent critique of b70 (2 blockers, 15 majors, 16 minors) | review | **no** |
| 71b88733b | **b82**: blind red team of design v3 (1 blocker X1, 9 majors, 13 minors) | review | **no** |
| b102de8c0 | **b83**: paste-ready drafts for b80 B1, B2, B3, B9 | drafts | **no** |

State at 12:17 EST (b80 "State", V from operator.log process lines): offline **9 of 40 final** (6 ran: E02, E03, E08,
E17, E31, E42; 3 not_run: E32, E52, E44), E51 running, 24 queued, 6 quiet-window; E43, E63 not_run holdout_sealed
outside the 40. R5's "nine of 40" matches this. Later driver progress: U (not read here).
E44-r2-analysis: `ls C:/GIT/MidiGenesis-out/rc1/offline/E44-r2-analysis` at 12:33 EST returned "No such file or
directory" (V): **the rerun has not run**, consistent with §71 addendum (runs at the E13 boundary, after E51, E50,
E05, E48, E57, E10).

### 1.2 R5's four closeout receipts: verdict, owner, destination, acceptance

All four are **accepted** (I), with the counters marked. Nothing here needs a new permanent report: each receipt lands
in an existing file. "T6" = research's written experiments-done verdict; "X06" = the RC1 closeout record and sign-off;
"RC1" = closing the exploratory record; "next" = the 400 USD study.

| Receipt | Verdict | Responsible | Destination file(s) | Acceptance criteria | Remaining work | Depends on | T6 | X06 | RC1 | Next |
|---|---|---|---|---|---|---|---|---|---|---|
| **1. Record (inventory)** | Accept; **counter: two stages.** Process columns (status, runner exit, manifest sha256, intended/attempted denominators, build, registered rule, disposition) are needed for T6. Evaluable denominators and results can only be filled after T6 release (b80 E6, XC-09). | research (b80 lane A1) with lead process facts; PM coordinates | b80 B7/D4 status check -> X06 XC-09 inventory -> `docs/lab/paper/README.md` closeout record (b70 §1.3 item 1) | one row per registered entry (42), paid line (8) and post-RC1 line; correction lines kept as their own rows (E32 lines 1-3 and part 2; E44 and E44-r2-analysis); "not_run" distinct from "not_estimable" and from "unavailable"; no blank read as 0; historical grades kept beside corrected ones | 31 offline entries not final; E44-r2-analysis not run; RR, O, M6, T1b lanes not ended; result columns after T6 | normal driver (b80 B14), quiet window (C1-C5), out-repo backup (D1) | **process part yes** (T6 item 1) | yes | yes | no |
| **2. Independent scientific + manuscript review** | Accept; **counter:** REV-17 and b74/b82 are internal blind red teams, not external peer review (R5 §2 agrees); "independent" here means a reviewer not anchored on the author note, with every finding dispositioned (fixed / deferred with id / rejected with reason). | research lead writes and signs the scientific verdict on a named research/paper SHA; PM gives a separate verdict; owner signs X06 (b80 E16) | `docs/lab/paper/manuscript.md`, `technical-report.md`, `reviews.md` (REV-17 rerun, XC-25), claim matrix rows (T4; assertion outline byte-identical) | manuscript slots A-L, the Section 6.1 U/L suffix, Table 11's "new" row and technical report slots 7, 7.1 and 7.2 (the 20 placeholders of b97 Part B3) filled from verified files only (XC-20..23); method-8 labels kept with method-10 corrections beside them (REG open 9, MG-1129); every b74/b82/REV finding has a disposition; 0 open blocker or major | Block 5 fills; REV-17 on filled text; b74 2 blockers + 15 majors on b70 still to disposition | T6 release; MG-1129 for the oracle labels | no | **yes** | yes | no |
| **3. Provenance, reproduction, limitations** | Accept; **counter on reproduction:** a leg that cannot run is closed as "not reproduced, reason X" and is a disclosed limit, never a pass (R5 agrees); it does not block RC1 closure. 6.40 USD residue: stated "about 6.40 unreconciled, under review" at T6 (RUL §62), reconciled or stated as residual with its effect (cost tables only, not cells) at X06. | research (b80 D3, D5, E13) and lead (bin-root compare, Linux/macOS builds, per-send list) | `rc1-supplement-block-checks.md` "## Record" (b83 B2 draft); REG; b46 -> manuscript §8.3/§11; `technical-report.md` reproduction section | XC-06 bin-root 46/46; XC-10 every folder against its manifest (paid half done, 1,541/1,541, b80 A6); MG-1031 secret sweep exit 0 with independent count; W, WSL, macOS each "reproduced within tolerance T" or "not reproduced: reason", with exact build/host/toolchain; §70 per-line truncation bounds filled (b83 B9) | B2 append; D1-D5 after the window; W/WSL/macOS legs; lead's per-send list (b80 B11) | quiet window; lead builds; T6 release for recomputation | **hash/sweep/bin-root yes** (X06 items 2, 4) | yes | yes | §70 fix only (MG-1141) |
| **4. First draft + transition** | Accept. **Counter on "freeze the version":** a named research/paper SHA in the closeout record, not a tag (tags need separate owner authorization). Owner keeps the publication decision (R5 X6). | research lead (draft and verdict), PM (acknowledgement), owner (X06 signature, b80 E16) | X06 README "RC1 closeout record"; `findings-backlog.md` (T10, crosswalk L01-L53 and 26 topics); the A-D table (b70 part 2, corrected as in §2.5 below) | named SHA; A-D counts with denominators (final and provisional apart, no percentages); 26-topic crosswalk with research and engineering columns; every final unknown has reason, consequence and owner (XC-28 owner packet) | XC-26..XC-31 doc decisions; owner packet; crosswalk acceptance columns from the lead | all of receipts 1-3 | no | **yes** | yes | crosswalk reuse only |

### 1.3 RC1 is completable without the 400 USD study

Plainly: **yes (I, from b80 phases A-E).** None of the 60 steps in b80 depends on the 400 USD study, MG-1141,
MG-1135, Q9/Q10 or b75. RC1 closes when:

1. T6 YES on a named research/paper SHA (b80 D9: 40/40 offline recorded, all X06 "before" rows, XC-04 merge, XC-05 rc 0);
2. post-T6 steps E1-E16 met or disposed, including the §70 per-line bounds (E1: "count or unknown, source missing"),
   the E44 line beside the not_run (E2), the E31 outcome check (E3), XC-09..XC-15, REV-17 (XC-25), reproduction legs
   reproduced or labelled not reproduced (E13), the owner disposition packet (XC-28);
3. separate research and PM verdicts, then the owner's X06 signature (E16).

MG-1141 is needed only before the 400 USD study (RUL §70.4; b80 E1; b83 B9). The owner listening session (MG-1140)
is optional for RC1: it is recorded as pending or as a later appendix (R5 §7). A study that never runs does not keep
RC1 open.

### 1.4 Provisional moves that follow from process, not direction (R5 Q1, short)

| Trigger (process fact) | Rows it can move | Rule |
|---|---|---|
| RUL §69 not_run of record | E44 frozen -> D final (applied in §2.1) | b70 part 2 rule 1 |
| E44-r2-analysis ends (rc, elapsed) | new E44-r2 line: B (prov.) if rc 0 within 900 s; D final if timeout or error | §2.1 below |
| A quiet-window run fails | that entry -> D (not_run counts as recorded, RUL §37) | rule 1 |
| E15 attempt 4 | E15 B (prov.) -> B or D | rule 1 |
| E04 source c, E13 corpus part not_estimable (RUL §19) | stays B (prov.) for the retained subset only; the full registered claim D | rules 1, 5 |
| §70 bounds filled (b83 B9) and the lead's fact on whether bench/fullsong routes can fall back | aisong-route A (prov.) rows; T1 A final (see §2.3) | §2.3 rule F1-F3 |
| Lane closure: RR, O, O-min, M6a/b, T1b | each row's Prov/Meth columns | rules 4, 5 |
| D1 exact command line (REG open 2) | R-5 Prov Pa -> P or stays Pa | rule 5 |

---

## 2. X9 classification

### 2.1 E44: frozen not_run versus the analysis-only line

| Field | E44 (frozen, registered) | E44-r2-analysis (separate line) |
|---|---|---|
| Status | not_run of record, runner exit 7, analysis_error: `entry analyze` (seq 493) hit the 900 s bound under load; 491 matrix calls and the gate (seq 492) exited 0 (V: RUL §69 lead fact, operator.log 12:11:51; REG item 57) | **not run** at 12:33 EST: folder absent (V, `ls`) |
| Authority | RUL §69 (R); DEV item 49 on main 6e5f2c4da (V) | RUL §69 owner approval ~12:13 EST; §71 GO with conditions and addendum (R) |
| Binary | frozen 3190b5597 | frozen 3190b5597 mg_evidence, copied out, sha256 07c1b19096ea26f55bc8de105d2fa806a6dadd5b986edb1a4ab1fecd34691c20 (V: b80 B6) |
| Script | registered driver | e44-analysis.sh sha256 5a6d767b000b9cc4506715e651a5f4a2ea678a9347cad25f685b500545c6fe58 (V: RUL §71 addendum) |
| Command and bound | registered `entry analyze --entry E44 --run E-44 --mode registered`, 900 s | identical command and bound, on E44-r2's recorded calls; fixtures from 3b30d4a9b via `git archive`; no studio call, no spend (R: §71) |
| Run conditions | normal driver, with M6b and 6 Round 8 agents running | at the E13 wall-go boundary; builds held; driver held at an entry boundary; never in the quiet window; start-of-log load line (R: §71 addendum) |
| Class | **D final** (rule 1: primary not run). Changes b70's "B (prov.)", which was written while E44 was running (b70:368, b74 m5). Agrees with R5 §1 E44 row. | **exploratory, beside the not_run, never in its place** (R: §69). **Not classed until it ends.** If rc 0 within 900 s: B (prov.), "measurement test" of metric dimensionality (rule 2; b70:422 gave E44 B). If a second timeout or an error: D final; no longer bound without a new ruling (§69). One extra run allowed only after a missing-fixture error, both reported (§71). |
| Holm | E44 is a census entry, not one of the 17 primaries: no Holm term changes (R: §69) | enters no Holm computation (I, as E32 line 2, b51 §6.9) |
| Counting | one row in the 42 offline entries | one new row in the post-RC1 group; never counted as a second E44 experiment |
| Paper label | REG item 57 disclosure line (V) | "analysis-only rerun on the recorded calls (deviation item 49)", with rc, elapsed time and output hashes (b80 B6, E2) |

### 2.2 E32: b70 "C final" versus RUL §68.4 "B, provisional"

**Finding (V): the two statements are about different objects on different axes. They do not conflict.** R5 §1 read
§68.4's "E32 part 2" as b70's "E32 line 2". They are not the same thing.

| | b70 part 2 §4, "E32 line 2: C (final)" (b70:471) | RUL §68.4, "E32 part 2: reuse class B is accepted, provisional" |
|---|---|---|
| Object | **line 2**: corrected-build re-analysis of E32-r2's recorded inputs (deviation item 46; RUL §28, §29) | **part 2**: E32's registered *secondary*, near-duplicate pairs per autonomous album; not run, declared before the freeze (DEV item 29), because `auto album` writes no album revision (b72 §3.5, b72:171-173) |
| Question answered | b72 §5 is not involved; b70 classifies the line | b72 §5 question 4: "E32 part 2: b40 has no reuse class; B with the album-revision fix is proposed" (b72:234) |
| Axis | **evidence disposition** (DEF A-D, b70 part 2 §1): what the result may be used for | **design reuse** (b40 scale: A as is, B with a named fix, C redesign, D record only; b72:35 "concerns design and tooling, never the result") |
| Meaning | a corrected or changed route: limit beside the frozen not_run; never a frozen-build result | the part 2 design is reusable once the album loop writes an album revision |
| Controlling authority | the DEF rule set fixed before the rows (b70 part 2 §1, rules 1-5), accepted by research in b29 §1 and by R5 ("Accept C as the effect-disposition") | RUL §68.4 (research ruling) |

Resolution (I; proposed as a one-line rulings addendum, next free §72, research to adopt):
1. E32 line 2 stays **C final** on the evidence axis. Its b40 design-reuse letter is B (b70:471 "b40" column; b72:200),
   which is the same "B" family as §68.4 but for a different object.
2. E32 part 2 is **B provisional on the design-reuse axis** (§68.4). On the evidence axis it is not a separate row:
   it is inside the registered E32 entry, which is **D final** (frozen line, b70:414). No count changes.
3. Each row carries both letters in named columns ("Evidence A-D", "Design reuse (b40)"), never one bare letter.
   b72's §2 summary table uses the design axis throughout (E43 "A", E52 "C"); its column should be headed "Design
   reuse (b40)" when merged into the inventory (receipt 1).

### 2.3 Silent offline fallback (RUL §70, REG item 56, MG-1141)

**What is known (V).** At 3190b5597, role.cpp:422 refuses a reply stopped at max_tokens and the specialist falls back
to the offline generator silently (specialist_util.cpp:161-163); the song ends rc 0; no field records which part
(RUL §70; REG item 56). RC1 records **39 truncated role answers** across stage 2, R-3, R-4 and R-6 (REG item 10,
REG:551-560). These are **39 truncated answers, not 39 songs**.

**Distinct songs: cannot be counted yet (V/I).** The 3190b5597 records have no role provenance (b81 §2.7). After T6
only two bounds exist per line (b83 B9): an **upper bound U** (distinct truncated sends in the final-folder wire log;
not every one ended in a fallback) and, for aisong lines only, a **lower bound L** (roles named in
`generation.tool_loop_failures`). Whether a truncation was followed by a recovered answer, and what the fallback put
in the song, cannot be recovered after the fact. Research gives no song count until E1 fills the B9 table.

**Affected lines (R: §70.1; writer per b83 B9, lead confirms each, U until confirmed)**

| Line | Route | Fallback path known? | Bound available after T6 |
|---|---|---|---|
| RP-031 stage 1 (04-c aisong cells) | aisong | yes | U and L |
| RP-031 stage 2, arms C and C2 | aisong | yes | U and L |
| R-3, R-4 (C-low, C-high), R-6 | aisong | yes | U and L |
| RP-031 stage 1/2 bench arms, R-1, R-2, R-5 | bench | **U** (lead fact) | U only |
| T1, T1b, RR-1a/1b (and RR-2, RR-4) | bench / fullsong | **U** (lead fact) | U only |
| RR-3, RR-5 (if run) | aisong, resumed | yes | U and L (final folder only, §62) |
| T2 | aisong (reserve build 8555d5e46) | yes | U and L |
| O | aisong | yes | U and L |
| O-min | aisong, role tools off | yes, no tool loop | U; L likely 0 by design (lead confirms) |
| MIDI M0-M6 | per subcommand | per subcommand | U; L if aisong |

**Claims that need fully model-written songs (I)**

| Claim type | Needs fully model-written? | Lines |
|---|---|---|
| Model or arm comparison of musical output, adherence or form (an arm effect attributed to the model) | **yes** | RP-031 stage 2 arm contrasts on C/C2; R-3, R-4, R-6; T2 role-token rows; O vs F |
| "Claude wrote the song" / model capability or failure claims | **yes** | all aisong lines; M0-M4 wording |
| 400 USD study Q10 endpoint (each note traceable to model-directed material) | **yes, by design** (RUL §70.4; b70 part 4 §5) | next study; needs MG-1141 |
| Product-as-shipped output (what the studio produced under its route, fallback included) | no, if worded as such | any aisong line |
| Process, route, cost, refusal, plan-limit, budget, failure-mechanism claims (B use) | no | M0-M4, RP-031 stage 1, R-1, M6, T2 process fields |
| Bench plan-level claims (plans, not songs) | no, **if** the lead confirms bench has no silent fallback | T1, T1b, RR, R-5 |

**Rows that become conditional, C or D (I; proposed rule, fixed now, before any count or result is read)**

| Rule | Condition after T6 (process counts only) | Effect |
|---|---|---|
| F1 | U = 0 for the line | class unchanged; the §70 limit sentence is still printed |
| F2 | U > 0 on a line whose class rests on a model-output estimand | class stays for the "product-as-shipped" reading; the "model-written" reading is **C** for that line; any analysis excluding affected cells is a descriptive sensitivity only (post-assignment exclusion) |
| F3 | U unknown ("source missing") | as F2, with the source named |
| F4 | lead confirms a bench/fullsong route has a silent fallback | rows on that route become conditional the same way; **T1 A final reopens to A (prov.)** as a lead-fact correction (process, not direction), matching R5's T1 row |

Applied (all conditional, none reclassified now, RUL §70.3):

| Row | Class now | §70 status |
|---|---|---|
| RP-031 stage 2, R-3, R-4, R-6 | A (prov.) | conditional on F1-F3 (aisong; truncations recorded in REG item 10) |
| R-5, T1b, RR | A (prov.) | conditional on F4 (bench) |
| T1 | A (final) | stays final unless F4 fires |
| RP-031 stage 1, R-1, M6a/b | B (prov.) | class unaffected (B use); wording limit only |
| M0-M4 | B (final) | class unaffected; "a committed song is not necessarily fully model-produced" (R5) |
| T2 | C (final) | unaffected; limit added |
| O, O-min, R-2 | C (prov.) | stay C; limit added |

**Manuscript wording (draft, I; for manuscript §8.3 limitations and every paid-line results row)**

> Limitation (silent offline fallback). In the evidence build (3190b5597), a role answer that stopped at the output
> token limit was refused, and the product filled that role's part with its offline generator without recording it.
> The song still completed normally. Songs counted in the model arms may therefore contain offline-generated parts.
> The build kept no per-role record, so the number of affected songs is not known. For each paid line we report the
> number of truncated role answers as an upper bound and, where the route names roles, a lower bound on roles
> affected. Results that compare or describe model-written music hold only for "the product as shipped, including any
> offline fallback". They are not estimates for fully model-written songs. The defect has been reported for repair
> (MG-1141). Any later study will count fallback parts per role and treat a song with one as not model-written.

Results-row suffix (fixed by RUL §70.3): "includes offline fallback parts where roles were truncated (U = __, L = __)".
Do not use: "all songs were written by the model", "the model failed to ...", or a song count from the 39.

### 2.4 Evidence type versus citation readiness

Adopt R5's orthogonal flag (I). Two columns, never merged:

| Column | Values | Answers |
|---|---|---|
| Evidence disposition (DEF A-D) | A, B, C, D; final or (prov.) | what kind of evidence and what reuse scope |
| Design reuse (b40) | A, B, C, D | can the design or tool be reused (the §68.4 axis) |
| Citation readiness | per dimension: provenance, independent measurement, reproduction; each **verified / conditional / unavailable** | can it be cited now, and with what caveat |

Precedence rule (freeze before T6 release): an unresolved serious defect in the primary (identity, measurement, §70
for model-output estimands) overrides A/B for citation: readiness "conditional" or "unavailable" and the row is not
cited as A/B until resolved. Reproduction "unavailable" may stand beside a bounded descriptive result if stated. At
these pins every row's reproduction readiness is "unavailable" (no leg run) except E32 line 2 (verified on finite
fixtures, RUL §28).

### 2.5 Final versus provisional counts (process fields only; denominators stated)

Basis: b70 part 2 §5 (b70:477-489, 61 rows), arithmetic checked in b74:299. Changes: E44 frozen to D final (§2.1);
E44-r2-analysis added as a new, not-classed row; E32 unchanged (§2.2). No other row moves at these pins.

| Group | Rows | Final | A | B | C | D | Provisional (number awaiting T6, never a share) | Not classed |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| RC1 offline entries | 42 | 6 | 0 | 0 | 0 | 6 | 36 (7 A, 24 B, 5 C) | 0 |
| RC1 paid lines | 8 | 0 | 0 | 0 | 0 | 0 | 8 (5 A, 2 B, 1 C) | 0 |
| Post-RC1, E32 lines 2-3, E44-r2-analysis, MIDI lane | 12 | 5 | 1 | 1 | 2 | 1 | 5 (2 A, 1 B, 2 C) | 2 (E32 line 3, E44-r2-analysis) |
| **All** | **62** | **11** | **1** | **1** | **2** | **7** | **49** (14 A, 27 B, 8 C) | **2** |

- Final rows (11): E31 D, E32 frozen D, E43 D, **E44 D**, E52 D, E63 D; T1 A, T2 C, E32 line 2 C, M0-M4 B, M5a D.
- On R5's 61-row basis (without the new line): 11 final (A1 B1 C2 D7), 49 provisional, 1 not classed. This matches
  R5 §1's arithmetic. R5's further case ("if E32 line 2 also changes") does not arise (§2.2).
- T1 is final with the F4 condition (§2.3); if F4 fires, final becomes 10 and provisional 50.
- Denominators: rows are experiments or lines, each counted once; E32 is counted as 3 rows (frozen line in the 42;
  lines 2 and 3 in post-RC1), E44 as 2 rows (frozen in the 42; the rerun line in post-RC1). E43 and E63 are inside the
  42. No percentage of usable or publishable work is given (b70 part 2 rule 5; R19-09).
- Not reflected (U): any offline entry that ended after 12:17 EST (E51 onward). Each becomes final only by rule 1
  (failure to D) or after T6 checks; the table is refreshed from b80 B7 at T6.

<!-- part-3.md -->
# b85r6 part 3: the nine B-type bundles of 13.R5, sourced (item 3)

Doc-only research agent, 2026-12-10 (EST). Draft for the research lead. Input: 13.R5 §2 (C:/GIT/MidiGenesis-tmp/r6/r5.md
lines 59-73), b70 parts 2-3 (@9af7b329b), b74 (@2e48955f5), b81 (@375d33afd), rulings-2026-12-10 (@531a64398),
manuscript.md (@5c60d73b0). Labels: **V** verified in the cited file:line or commit; **R** research ruling (§n of
rulings-2026-12-10); **I** inference; **U** unverified or not yet existing. Outcome-blind: no RC1 or post-RC1 result
value, rank or interval is stated; entries are named by process status and class only; §55 not read. Nothing built,
run, sent or committed; no holdout path touched.

**Split (I).** R5 §2 lists seven bundles (r5.md:65-71). The nine here split R5's "pipeline" into pipeline (1) and
reproduction (7), and R5's "constraint and measurement validity" into constraints (3) and construct validity (4).
"Requirements" names ids from the b70 part 3 crosswalk (b70:597-622) and b70 §3 id map (b70:626-662); anything
without an id is **PROPOSED**. Every reuse class quoted is b70's (provisional unless marked final); none is a result.

## 1. Deterministic symbolic pipeline (MGL, compile/merge, SMF, replay)
| Field | Content |
|---|---|
| Established | V: MGL has 126 constructs (101 change notes, 9 validate only, 16 record only); per-cell seeded substreams; decompiler drops same-pitch overlaps with a counted warning (manuscript.md:286-295). V: X1/X4/X5 are script-recomputed counts, same-machine only (manuscript.md:1363-1366). |
| Sources | E01, E07, E26, E58 all B (prov.), all queued at the b49 snapshot (b70:342, 348, 357, 378; classes b70:396, 402, 411, 432). |
| V vs U | V: design facts and class rows above. U: any E01/E07/E26/E58 run record; U: "edits to other cells leave a cell's stream unchanged" (manuscript.md:291-292 says untested). |
| Paper use | I: system-description section with a byte-repeatable vs canonical-note-equal table (R5 r5.md:65). |
| Missing | Independent parser; documented loss list; exact build/data/seed identities per claim; the four queued entries run; cross-host legs (bundle 7). |
| Stays internal | Operator logs, run folders, bin-root paths; any per-entry value until T6. |
| Requirements | MG-1012 (byte-equal release manifest), MG-1044 (attempt lineage), MG-1037..1041 (export contract), MG-861 (independent reader). PROPOSED: one declared repeatability contract per artifact (bytes vs canonical notes). PROPOSED: PB-18 bundle split route for E26 (b70:411). |

## 2. Typed musical tool containment and correctness
| Field | Content |
|---|---|
| Established | V: 20 role profiles; at most 16 tools per role, at most 20 strict tools per request; read/analyse/propose only; no shell, network, file or code tools (manuscript.md:327-328; kMaxRoleTools=16 role_tools.h:26, kMaxStrictTools=20 toolloop.h:20, maxIterations=8 toolloop.h:52, spot-checked at 3190b5597 in b74:33-36). V: "tools" in RC1 means offered, not used (b70:603 T07). |
| Sources | E34, E35, E36 B (prov., by_construction, queued; b70:361-363, 415-417); E14 B (prov., mock only; b70:408); E42 B (prov., ran; b70:366, 420); E60, E65 B (prov.; b70:434, 437). |
| V vs U | V: caps, classes, process status. U: every per-tool census on a study build; U: MG-1135 stdio/adapter parity (R5 r5.md:131, not established). |
| Paper use | I: a bounded "absence of capability on the tested surface" claim, with schemas and negative tests. |
| Missing | Per-tool census with schema/handler digests; negative tests; coverage stated against the tested surface only. V limit to carry: locks bind roles, not callers, so a shell-capable agent can unlock (manuscript.md:337-340). Mock calls are not provider evidence. |
| Stays internal | Mock scripts and constructed corpora beyond published fixtures; any E34-E36 value until T6. |
| Requirements | MG-361/MG-611 (pass, role sets), MG-1133 (fixed subset per arm), MG-1101 (final no-tool turn). PROPOSED (fold MG-1134): per-window tool-call log (b70:603). FS-D (metrics_catalog off) unallocated (b70:603, 661). MG-1135 named in R4/R5; allocation and scope U. |

## 3. Musical constraints and actual-note adherence
| Field | Content |
|---|---|
| Established | V: validator checks syntax, names and ranges; parameters are reals; an engine precondition can fail after validation (manuscript.md:289-292). V: metadata can be copied while notes differ (declared D minor, raised third realised; b70:609 T13, process fact). V: key verdict passes C major on empty input; defaults read as values (b70:608 T12). |
| Sources | E05 validator B (prov.), E47 critique recall B (prov.), E51 theory checker B (prov.), E04 detector B (prov.) (b70:346, 370, 374, 345; 400, 424, 428, 399). R §19: E04 source c not_estimable (corpus absent). |
| V vs U | V: code/process facts. U: all four entries' runs; U: whether E47's two pre-exposed pairs (b70:370) matter. |
| Paper use | I: methods section on hard-constraint checking from realised notes with planted false-pass controls. |
| Missing | Independent expected values; hard vs advisory split (R5 r5.md:93: borrowed tones are not universal failures); E04 corpus source; E51 agreed reference limits; fresh pairs for E47. |
| Stays internal | Detector outputs on registered songs until T6. |
| Requirements | MG-1054, MG-1105 (undefined not defaults), MG-1056, MG-1108, MG-1049 (b70:608-609). PROPOSED: PB-44 E04 corpus source (b70:399); agreed theory-checker limits for E51 (b70:428, unallocated). |

## 4. Construct validity of metrics used as guards
| Field | Content |
|---|---|
| Established | V: 110-metric registry, 39 in `analyze`; hand-weighted composite; analyzer reads only the first lead track (manuscript.md:349-356). V: two different composites (C_F vs C_W); E41 relation wrong before its run; trivial constructed fixtures score high (b70:611 T15, constructed fixtures, not RC1 songs). |
| Sources | E09, E41, E64 B (prov.); E10, E59 C (prov., "F risk" rated before the run; b70:351, 379); E43 D (final, not run; b70:421). E44: frozen not_run, analysis_error (R §69, rulings:1253-1259); separate analysis-only line, deviation item 49 (6e5f2c4da). |
| V vs U | V: above. **Open (U):** b70 still lists E44 as B (prov.) (b70:422); R5 asks for frozen E44 = D final plus a separate line (r5.md:41). Research must reconcile; this note does not reclass. |
| Paper use | I: b70 §7 item 2 (b70:540-544): possible later paper, conditional; until then a limitations section. |
| Missing | Entries complete; independent recomputation (NOPORT covers one metric); predeclared relation directions; composite redesign; no listener validation, so no quality claim. |
| Stays internal | All metric values on registered songs until T6; E44-r2-analysis output. |
| Requirements | MG-1102, MG-1103 (R §23), MG-1104..1107 (b70:633), MG-1058 (named in R5 r5.md:95; scope U). PROPOSED: composite redesign before reuse (E59, b70:433); independent recomputation beyond one metric. |

## 5. Fault handling and experimental execution
| Field | Content |
|---|---|
| Established | V: guards that refused before send: RR-1 whole-bench W 405.225980 vs room 280.628522, rc 3, nothing sent (b70:606; R §52); M5a refused at dry run (b70:474). V: silent offline fallback after a truncated role answer, rc 0 (role.cpp:422, specialist_util.cpp:161-163; b81:22-47; R §70). V: `fullsong --dry-run` ignored and sends (b70:600 T04). V: two pre-stage-1 holds untraceable (R §24). |
| Sources | E08 B (prov., ran; b70:349, 403); E15 B (prov., 3 failed attempts; b70:355, 409); E49 B (prov., quiet window); E13 B (prov.); R-1 B (prov.; b70:448); T2 rows rerun as same cells after zero-token refusal (R §31, §32). |
| V vs U | V: process facts above. U: E15 attempt 4, E49, E13 runs; U: the full truncated-fallback count per line (R §70.3, at T6). |
| Paper use | I: execution-governance methods section (b70:533-539 candidate 1); mechanisms, not a security claim. |
| Missing | Raw-to-summary lineage; attempt accounting; egress/no-send/recovery receipts; code/version proof per guard. |
| Stays internal | Key identities, operator logs, rulings that hold results (§29, §36 item 3, §55). |
| Requirements | MG-1078, MG-1079, MG-1092, MG-1101, MG-1127, MG-1128, MG-1133, MG-1134; MG-1141 (truncation, no silent fallback; b81 §2) and its Q11 qualification item (b81:283-284). PROPOSED: PB-36 per-request reservation journal (fold MG-1079b; b70:606); NE6'/PB-37 driver (b70:607); accepted_at split and post-exhaustion rule (fold MG-1134; b70:601). |

## 6. Resource feasibility and cost
| Field | Content |
|---|---|
| Established | V: M0-M4 136 attempts, B (final) (b70:473); 32 of 136 stopped at exactly 8192 plan tokens, one stop logged under two codes (b70:597); `--max-tokens` also sets the cumulative limit (budget.cpp:174, :407-408, via b70:597). V: evidence-lane spend equals wire logs, difference 0.000000 (R §20.2; b70:455); share-minus-ring 12.573516 with ~4.20 zero-token refusals and ~6.40 unreconciled (R §62; b70:605). |
| Sources | M0-M4, M6a/M6b B (prov.), O and O-min C (prov., bundled settings; b70:469-470); R5 per-route cost ranges are lead-reported (r5.md:135, R-labelled there; U here). |
| V vs U | V: counts and reconciliation facts. U: any F16 full-song cost; U: the 6.40 USD residue's cause. |
| Paper use | I: workflow/feasibility table: all-attempt vs conditional cost, booked vs billed, cap policy. No causal optimisation claim from O. |
| Missing | Complete eligible denominators incl. failures; pricing date and model id; booked vs billed per send; residue reconciled or stated with its effect. |
| Stays internal | Per-key balances; account details. |
| Requirements | MG-1128 (plan limit, observability), MG-1079, MG-1081 (named R5 r5.md:89; scope U), MG-1127 (`--song-cap-usd`). PROPOSED: integer micro-USD and cache/budget-token fields (fold MG-1128; b70:605); PB-36 (as bundle 5). |

## 7. Reproduction
| Field | Content |
|---|---|
| Established | V: RC1 build not byte-reproducible (rebuild gave different bytes for 7 of 8 tool binaries); frozen bin-root manifest cddd8b152, 46 files, is the only exact identity (manuscript.md:1370-1371). V: order W (same host), WSL Track A (deviation 38, not independent), macOS A-ind (deviation 39); none has run (manuscript.md:1372-1384). V: E32 line 2 byte-identical on finite fixtures, the only "Rep P" row (b70:471; R §28). |
| Sources | b70:329-331 (Rep U for every offline entry); manuscript.md:1354-1388. |
| V vs U | U: every leg. U: X8 recompute until a hash-verified restore (deviation 23; manuscript.md:1359-1362). |
| Paper use | I: honest reproducibility statement with per-leg labels; not a reproduction claim. |
| Missing | Leg receipts with exact binary/OS/toolchain and frozen tolerances; patched vs unpatched labels. |
| Stays internal | Run outputs outside version control; private out repo. |
| Requirements | MG-1012, MG-954/MG-907 (pass), MG-1094 (platform matrix), Track B / EBR-007. PROPOSED: leg labels {same-host recompute, independent-host same-commit, patched, not_run} plus ucrtbase version in `mg_evidence reproduce` (b70:621 T25). |

## 8. Study methodology
| Field | Content |
|---|---|
| Established | V: method 8 computed under the method-10 label in repo code and the Round 8 oracle; corrected and re-reported (b70:612 T16; R §36, §40). V: E52 stopped by its registered method guard (R §38; b70:429). V: E31 B = C by construction, material deviation, D (final) (b70:413; R §46, §49). V: deviation items are append-only commits (d76a827a2, e0e9ac10b, 6e5f2c4da). |
| Sources | b70:533-546; R §25, §28, §36, §38, §40, §41. |
| V vs U | **Open (U):** E32 line 2 is C (final) in b70:471, but R §68.4 accepts "reuse class B, provisional" for E32 part 2 (rulings:1250). R5 asks which line/axis §68.4 names (r5.md:36). Not resolved here. |
| Paper use | I: short methods note (not a paper; b70:545-546): correction with goldens, outcome-blind amendment chronology. |
| Missing | Primary-source goldens incl. one row where 8 and 10 differ; protocol/amendment chronology at stable commits; cite stable artifacts, not working notes. |
| Stays internal | Rulings holding results (§29, §36 item 3, §55); disclosed glimpse details. |
| Requirements | MG-1129, MG-1048 (PD-01), MG-1083j/k, MG-903/721, MG-1047 (named R5 r5.md:96; scope U). PROPOSED: `tost_paired` exact HL (PB-39; b70:435); general method-minimum-n check (L29; b70:429; partly in MG-1129 acceptance, b70:612). |

## 9. MIDI/DAW delivery and listening boundary
| Field | Content |
|---|---|
| Established | V: SMF export drops chord map, motifs, planned energy/tension; roles guessed from program; same-pitch overlaps rewritten without a count; no export opened in a DAW (manuscript.md:366-373). V: `governance.daw_reaper_reports` passes with no evidence (daw_reports.cpp:529-535; r6-280.cmake:24-26); `daw_ableton_reports` same shape (:772-777) (b81:48-60; R §70). |
| Sources | E07 B (prov.) SMF export census; T23, T24 rows (b70:619-620); R §67 (listening packet: new Round 8 id on MG-1045; R5 r5.md:14 relays the §67 correction to the MG-294/284 render path at 531a64398). |
| V vs U | U: any DAW round trip; U: listening packet (MG-1140 paused, r5.md:14). |
| Paper use | I: delivery section with an explicit loss list and "export_not_host" labelling; owner listening only as descriptive QA. |
| Missing | Automated isolated REAPER import/edit/export/reimport compared by the independent reader; host version; no tested-Live claim. |
| Stays internal | Owner listening comments, song files (private out repo; commit only hashes). |
| Requirements | MG-1037..1041, MG-1130 (`round_trip_ok` split), MG-861 (pass), MG-865 (pass), MG-1088..1091 under round8 amendment 001, MG-1142 (not_run on missing evidence; b81 §3), MG-1140 (listening packet). PROPOSED: export loss list (fold MG-1040/1041; b70:619). PROPOSED: same not_run fix for `daw_ableton_reports` (b81:275-280, not in MG-1142 unless widened). |

## Cross-bundle notes
- I: No bundle claims musical quality; every reuse is DEF's B use (b70:297). Provisional classes move only at T6 on
  process facts (b70:319-322).
- Two class conflicts are open and must be settled by research, not by this note: E44 (bundle 4) and E32 line 2 (bundle 8).
- MG ids whose scope this note did not verify against round8-plan.md: MG-1058, MG-1047, MG-1081, MG-1135 (U).

<!-- part-4-10.md -->
# B85 (13.R6 input), parts 4 and 10: crosswalk review answers and listening

Doc-only research agent, 2026-12-10 (EST). Draft for the research lead, as input to steer 13.R6. Nothing was built,
run, sent or committed, and no existing file was edited. No holdout path was opened, listed or searched.
**Outcome-blind:** no result field, cells.jsonl status or RC1 result file was read, and rulings §55 was not read.

Labels: **V** = verified in the cited file; **R** = research ruling (§ of `rulings-2026-12-10.md`); **I** = inference
or proposal by this note; **U** = unverified.

Sources read: 13.R5 (`C:/GIT/MidiGenesis-tmp/r6/r5.md`, read in full; §3 table and §7 used here); b70 part 3
crosswalk (`agents-1210b/b70/part-3-crosswalk.md`, read-only; last commit 9af7b329b, it does not yet carry MG-1141 or
MG-1142); b74 critique (M1-M3, M6, M8, m15); b81 (MG-1141/1142 acceptance); rulings §66-§71 and the §67 correction;
b64 runbook; b70 part 5 §7; b70 part 4 §5 (Q1-Q10 rows).

---

## Part 4. Answers to 13.R5 §3, topic by topic

Two general points from R5 §3 are accepted first (I):

- **Offline proof and empirical evidence are split.** Every research duty below is offline: planted, synthetic or dev
  fixtures, mock or fault-injection providers, and $0. None of these shows that a fix improves songs. Any empirical
  claim needs a separately registered study or released data. A mock is never counted as model evidence.
- **Column 9 of the crosswalk is rekeyed** from b47 to the b75/part 4 two-arm design (R5 §3 last paragraph; b74 M8
  says the same, V). The historical b70 column stays as it was.

The MG, owner and test columns are left to the lead. Where research names an id below, it only reports an
allocation that is already recorded (MG-1141, MG-1142: V, b81 and b74 M2) or a mapping that R5 got wrong.

| # | R5 correction (quoted, at most one line) | Research: accept or counter, with reason | Research acceptance duty (what research verifies, and with which evidence) |
|---|---|---|---|
| T01 plan exhaustion | "Counter automatic continuation ... bounded explicit option, not proven benefit." | **Accept.** Our acceptance ("exactly 1 continuation") read as automatic. It becomes an opt-in option, off by default, reserved before the send, with zero sends on a refusal. The 1.25 x rule (b40 §4) is labelled a planning heuristic: it is computed from completed plans, so it is biased low (R5 point, I). | Read the MG-1128 feature-test log at the gated revision: a planted 8192 stop gives one failure code; a continuation happens only with the flag on; the spy count is 0 on a reserve shortfall; the plan limit is separate from the cumulative limit (re-check budget.cpp:174, :407-408 at that revision). Evidence: the ctest log plus one mock result.json. |
| T02 truncation | "§70 reports 39 truncated answers, not 39 distinct songs." | **Accept** the count wording (V: register item 10 counts role answers; b81 §2.7 says the after-the-fact figure is truncated sends per cell, an upper bound on roles that fell back). **Counter the owner mapping:** the fix is MG-1141 (allocated; b81), not MG-1128/1079/1134. MG-1079's 4096 is the album bible (crosswalk §3, V). **Accept** the explicit fallback event/role/count (b81 §2.2 already has a `fallback` event, a warning and a GUI notice) and "byte-identical" meaning the unchanged canonical output, with new fields allowed (b81 test T13). | Verify b81 tests T1-T16 at the gated MG-1141 revision, including T8 (a resume counts 1, not 2) and T12 (no automatic resend). Verify the Q11 oracle (b81 §2.5) on planted cells. For lines already run, count truncated sends per cell from the final folder's `wire.jsonl`, never `-segN-copy` (b81 §2.7), reported as process fields with the §70.3 wording. |
| T03 loop limits | "Test early natural exit (not always three sends), malformed final and restart." | **Accept.** Our test planted only `never_ends`. Three cases are added: a natural end at turn 1 (1 send, no final turn), a malformed final turn (a code and 0 further sends) and a restart. No claim about the best N (R5; V: R-1 used 2 iterations, RUL §20.7). | Check spy counts on four mock scripts (never_ends = 3, early_exit = 1, malformed_final = 3 then stop, crash-resume = no resend), from the MG-1101/MG-1133 test logs at the gated revision. |
| T04 full-song | "Mock evidence not actual full-song model completion." | **Accept.** Research writes the hard rubric (Q1-Q10, plus Q11 from b81 §2.5). Draft, commit and export are kept apart. A pass is "a complete F16 song", not a song of commercial length. | Write the oracle fixtures with independently computed verdicts: missing window, out-of-window note, empty track, tail silence at the end of track, a stuck note (note-on with no note-off, kept apart from same-pitch overlap, R5 §4), and controls. Verify that no product code is linked, and that the .mid sha256 equals result.json on a mock run. |
| T05 repair | "Count 0/1/2/never plus 'not attempted' if halt." | **Accept.** A fifth state, `not_attempted`, is added for windows after a halt. The product default (1 repair) stays apart from the study's equal 2 repairs (R5 §4 X3; b74 M6 marks this open, and research proposes 2 in the study, equal across arms, with the product default unchanged). | Verify that a planted five-window mock gives 1/1/1/1/1 across {0, 1, 2, never, not_attempted} under the halt rule, and that the frozen rule is printed in result.json. Research checks the study settings line shows 2 in both arms. |
| T06 native repair | "Only unambiguous hard constraints ... never lock, off by default and off in both study arms." | **Accept.** It matches our requirement and adds two points: ties are refused, and the option is off in both arms. E50 is a motivation only (V: its repairer is mechanical). The owner (R5 suggests MG-1057) is the lead's choice. MG-1057 also appears under T18 as a lock item (V, crosswalk T18). | Provide a planted corpus per hard class with an independently computed minimal edit or refusal code, and the tie cases. Check with the MG-1102 lock oracle (goldens G01-G21) that lock cases change 0 notes. Verify that the study build's settings line shows the option off in both arms. |
| T07 selection/log | "Log offered vs called vs accepted ... Observed usage mediator not causal per-call effect." | **Accept.** Tool use is reported descriptively only. Mapping fix (b74 M3, V): MG-1133 is FS-B (fixed subset, turn bound, brief inputs). FS-D, which removes `metrics_catalog`/`evaluate_*` strictly, is unallocated. | Pin the treatment list per role and stage (names, schema digest, handler digest) before the pilot. Verify that the offered-list hash in a mock result.json equals the pin, that `orch.songtool.limit` refusals are counted, and that no brief or user text leaks into the log (redaction check on a planted secret string). |
| T08 Claude/Qwen | "No evidence of Qwen parity yet ... Local feasibility ... $0; not additional paid arm." | **Accept.** No Qwen arm, and no parity claim in the paper. Local runs are feasibility only. | Verify against a loopback fixture server that each identity field is present or "unavailable" with a reason, that `--effort` on local is logged `declared_not_applied`, and that the wire spy shows 0 non-loopback connects. |
| T09 cost/tokens | "Unreconciled charge is a limit, never zero." | **Accept**, including integer micro-USD or stated rounding. The ~6.40 USD residue (R: §62) stays a stated limit until it is reconciled; it is never booked as 0. | On a mock wire log, per-send cost sums to the total exactly (integer). Cache-read/create tokens are present. Each attempt is booked, billed, reserved and released. At closeout, research reconciles shares against the ring, with each residue listed (b70 part 1 receipts). |
| T10 journal | "After crash with unknown send ... block resend; never automatically release on timeout." | **Accept as a correction to ours.** Our test said resume "settles or releases". It now reads: release only when the request provably never left; an unknown send stays held as `uncertain_not_resent`. The fold (MG-1079/1127 or PB-36) is the lead's. | Verify planted crash points (before dispatch, after dispatch and before the response, after the response and before settle) against the expected journal state; a concurrent-worker test with no double charge; 0 holds without a request id. Cross-check the two untraceable holds of RUL §24 as the motivating case only. |
| T11 refusal/driver | "Not generic HTTP 400, partial/uncertain request or model content refusal." | **Accept.** This matches the CLAUDE.md key-switch terms (usage limit, credit balance, billing/credit refusal only). Research owns the order and missingness contract (R5). b74 M13 is also applied: no per-effort count is stated without a release citation. | Verify the classifier on planted responses: a credit 400 switches keys and reruns the same cell as attempt 2 with the attempt-1 log byte-identical; a generic 400 stops with no switch; an uncertain request stays held with no resend; a model `refusal` stop is a model outcome, not a key switch; an empty spend read stops the driver. Research writes the order file and the attempt-2 rule. |
| T12 constraints | "Not every control should change note bytes." | **Accept.** Our requirement ("each control ... changes the notes") was too strong. Each control gets a declared effect on a stated observable under a non-degenerate fixture, or an explicit invariant. "Undefined" applies where it is mathematically right, not as a blanket rule. | Provide a per-control table (observable, expected direction or invariant, fixture) and independent expected values for the empty and flat cases. Verify the planted outputs against it. |
| T13 actual notes | "Isolated F# in D minor is not universal failure (mode/borrowed tones)." | **Accept.** Our test becomes a declared-versus-realised mismatch finding (advisory). It is a failure only under a planted hard-scale constraint. The process fact stays: a raised third was realised from a D minor declaration (FB-028, V crosswalk T13). | Plant a hard-scale brief, a permitted exception (borrowed chord) and a modal case, with expected labels (advisory / hard / none). Verify agreement with the independent key finder (MG-1049) on dev fixtures. |
| T14 metadata/content | "Use loss report and exact declared tolerance, not universal native/reimport equality." | **Accept.** Our test ("identical note-based metrics") fails legitimately where SMF clamps or quantises. Equality holds only on the same canonical event stream; otherwise the declared tolerance and the T23 loss report apply. | Fix the tolerance per metric with the lead. Verify with the independent reader (MG-861) on dev exports that every difference is either in the loss report or inside the tolerance. |
| T15 metric validity | "Flag planted gaming on applicable metric, not presume every metric detects every trivial pattern." | **Accept.** Research adds an applicability matrix (which metric should catch which gaming case). Metrics stay diagnostic, never primary, and no quality claim is made. | Predeclare expected values for controls N1-N4 and P1-P3 and for each applicable gaming case before the run. Compare with the MG-1102..1107 test outputs. |
| T16 statistics | "No native function reused as independent oracle." | **Accept** (already R: §36, §21 N1). "Minimum-n refusal only where the method requires it" is accepted. | Goldens from Newcombe 1998 Tables II-III, including a row where methods 8 and 10 differ; a planted 0.90 vs 0.95 level test. Re-check the T1/T1b/RR method-10 values against the published rows before reporting (R: §21 N1). Evidence: the golden file and its sha256, plus the MG-1129 test log. |
| T17 scoped regeneration | "Verify direct and caller transaction, ID allocator, overlap, boundary, actual seed/strategy and exact undo." | **Accept.** No experimental success is claimed. The scoped study stays separate (MG-1109). | Verify planted region edits: untouched bars byte-identical through the independent reader, a planted crossing note caught, undo restoring the exact revision hash, the actual seed and strategy logged. |
| T18 locks | "Test mutation entry points and export transformations, not prompt instruction." | **Accept.** Export transformations (overlap resolution, clamping) are added, because they can change a locked note after the edit check. | Goldens G01-G21 on the oracle and the product. Research checks the lead's list of mutation entry points (GUI, CLI, MCP, MGL apply, scoped regeneration, export) for completeness and verifies a planted locked-note change on each one. |
| T19 structure | "Counter universal 'same-label sections more similar than different' rule." | **Accept the counter.** Our requirement was a universal rule. A varied chorus, a contrasting bridge or shared backing can break it legitimately. It becomes an advisory recurrence audit from actual notes; a failure only under a hard brief rule; `undefined` when it does not apply. The owner is the lead's choice. | Define the optional form audit: measure, role/time alignment and a predeclared threshold. Fixtures: repeated hook (recurs), varied chorus and contrasting bridge (advisory, not a failure), fewer than 2 same-label sections (undefined). |
| T20 motif | "Recurrence does not prove development or originality." | **Accept.** | Provide original transformation fixtures (transposition, rhythmic augmentation, offset) and negative controls with explicit matching tolerances. Verify recurrence is detected from reimported notes with motif metadata stripped, and that the MG-287 inflation case is flagged. |
| T21 album | "No claims of album coherence; separate new exploratory protocol if ever activated." | **Accept.** Research writes the E31 v2 design (b63 P1-P3) as a new protocol. It is not activated. | Verify that `auto log <album run id>` returns the record on a planted run, that an empty set gives null (never 0), and that readiness refuses arms equal by construction. Every arm must be reachable and distinct on planted data. |
| T22 groove | "Only declared kick/bass relation, not universal groove optimum ... intentional syncopation control." | **Accept.** | Predeclare the alignment threshold and an intentional-syncopation fixture (must not be flagged). Verify alignment after groove and humanize on the planted pop slice, and byte-identity without the guide. |
| T23 export loss | "Refuse locked-note loss unless authorised; no PL-05 false mapping." | **Accept.** The PL-05 link was already removed (crosswalk §3, lead correction, V). Event loss, omitted metadata and unsupported events are counted apart. | For a planted song with each lossy element, compute the expected loss counts independently and compare them with the export report through MG-861. Verify a locked-note loss is refused without the authorising flag. |
| T24 DAW | "Missing input skip/not_run and required host criterion remains unmet." | **Accept, and widen it.** The fix is allocated as MG-1142 (b81 §3). `governance.daw_ableton_reports` has the same vacuous pass (V: b81 §3.3, daw_reports.cpp:772-777, :690). Fold it into MG-1142 or give it its own id (the lead decides). `export_not_host` is accepted. No tested-Live claim. | Verify b81 D1-D5, including CTest showing **Not Run** (exit 77) on a checkout with no evidence folder, and that the gate summary and mg_ledger evidence lists count it as not_run. Confirm no research file cites either check as evidence (R: §70 T24 line). |
| T25 reproduction | "'Independent-host same-commit' is not a synonym for WSL." | **Accept.** Our label set let WSL fall under "independent-host". Revised labels (I): `same_host_recompute` (W), `same_host_os_toolchain_change` (WSL), `independent_host` (macOS, only when a separate machine is verified), `patched`, `not_run`. No audio equality. | Write the protocol and read the receipts. Verify on a planted ladder that every label is assigned exactly, that not_run is never "reproduced" and patched is never "same-commit", and that binary, OS, toolchain (ucrtbase version) and tolerances are recorded. |
| T26 provenance | "Hashing a path after replacement is not proof of executed bytes." | **Accept.** The hash is taken of the executing image at launch, or through a verified immutable launch binding. | Verify a planted swap test (the binary is replaced after launch: a mismatch is detected and the run refuses or flags it), unique attempt folders with attempt-1 bytes unchanged, and the driver refusing on a sha256 mismatch. Fill and check the pin table at the study freeze. |

Count (V, this table): 26 rows. Accept: 23. Accept with an owner-mapping counter: 2 (T02 -> MG-1141; T07 MG-1133 = FS-B).
Accept and widen: 1 (T24, `daw_ableton_reports`). Accept as a correction to research's own wording: 6 (T01, T10, T12,
T13, T14, T19), all included in the 23. No R5 correction is rejected.

---

## Part 10. Listening

### 10.1 MG-1140 status and dependencies

| Fact | Label |
|---|---|
| MG-1140 is the listening-packet id: `studio listen packet`/`unblind`, `mg_evidence listening-check`, BS.1770-5, to b5 Revision 3. | V (b74 M1; b80 A14 and E5) and R (§67) |
| Its dependencies are MG-1045 (round8/integ-next; it builds a MIDI-only packet and does not meet b5 Rev 3) and the existing render path, MG-294 (FluidSynth) and MG-284 (oscillator). **Not MG-1102**, which is the lock and edit-cost oracle. | R (§67 and the §67 correction) |
| Its specs are paused after plan on `round8/specs-mg1140` e0248fbd3 under the owner's token cap. No tool exists on main or on round8 today. | R (§67 correction); V (b64 §1 item 4, "none of the three exists on main") |
| Acceptance: draw_codes.py reproduces the key and `mapping_sha256` on planted pairs; BS.1770-5 matches the reference values within 0.1 LU; MG-284 output stays byte-identical with the `blind_listening` fade-in option. | R (§67); V (b70 part 5 §7.3) |
| A hash-pinned round8 build is accepted for LP1, with these conditions: binaries copied out with a bin-manifest sha256; the id's own tests pass; the manifest names branch, commit and manifest sha256; the label "exploratory listening; round8 build, not main". | R (§67) |
| b64 steps 1-6 may run now. Steps 7-9 and 13 wait for MG-1140. There is no stopgap: a second renderer would break the single-render rule. | R (§66 G1) |
| Stale text still to fix: b70 part 5 §7.3 says "PB-35 (b22)"; b80 A14 says "MG-1045 + MG-1102". Both should read "MG-1140 (formerly PB-35), on MG-1045 and the MG-294/MG-284 render path". | V (b74 M1 lists b70 lines 33, 1101 and 1181; b80 A14 line 61 is an extra stale reference found here) |
| No session date and no eligible pair count can be stated. | U |

R5 §7 agrees with this (V: R5 table row 531a64398 and §7). Research agrees with R5 that RC1 closeout does not depend on
the LP1 session. LP1 is recorded as `pending` (tool not built) or `not held`, and kept distinct from the record (I).

**For the 400 USD appendix (I):** the study's listening protocol must pin the MG-1140 build it uses (commit and
bin-manifest sha256), and the tool must take the study's arm labels (T, P+) as configuration rather than b5's F/O.
Research verifies the planted-pair key reproduction again on that pinned build before the study draw.

### 10.2 R5's appendix eligibility text: accept, with three qualifications

R5 §7 accepts the appendix if: both songs are Q-qualified; at most 20 seeded pairs, one per brief; new draw and order
seeds; 45 s excerpts with stated padding and fades; the same lawful renderer; RMS matching with a peak bound and the
BS.1770 check; counts only; no abstract claim; no volunteer O07. It adds two clarifications: publish eligibility and
selection counts per arm and pair, with part B counted separately; and flag short padded excerpts, the actual section
and possible instrumentation cues without revealing them during ratings.

Research **accepts** all of this. It matches b70 part 5 §7.2 row for row (V), and the two clarifications close a
survivorship gap that §7.2 left implicit. Three qualifications:

1. **Timing (counter: needed for outcome-blindness).** The pair-level eligibility counts (both qualified, T only, P+
   only, neither) are the four paired cells of the primary. Publishing them, or even drawing the pairs, reveals the
   primary. So the draw runs only after the primary analysis is recorded under its fixed rules, as b64 precondition 3
   already requires for lane O (V). The appendix's eligibility table must equal the primary's four cells exactly; a
   mismatch is a defect, not a second tally (I).
2. **Cue flags are mechanical (counter on method).** The operator never opens a WAV or the key (V: b64 §2), so the flags
   cannot come from listening. The tool computes them from the SMF and the render log: `pad_seconds`, section at the
   excerpt start, track count, the program-change set per side, silent seconds. They are written to the key side and
   shown only after the sheet is locked (I).
3. **Padding will be common at F16 (I, arithmetic).** A 32-bar 4/4 song at 120 bpm lasts 64 s. From the first bar line
   at or after 30% (19.2 s), 44.8 s remain, so the 45 s excerpt is padded by about 0.2 s. At 140 bpm the song lasts
   54.9 s and the pad is about 6.6 s. Q4 requires one tempo event equal to the brief tempo (V: b70 part 4 Q4). Both
   songs of a qualified pair share the brief, so their lengths and pads match. The pad is therefore no cue *within* a
   pair, but excerpts lose the song's end. The appendix states this, and `pad_seconds` is reported per item.

**Proposed eligibility wording (I):**

> Part A draws at most 20 pairs from the T vs P+ primary contrast, one per brief, by a seeded draw with new draw and
> order seeds fixed in the listening protocol before any study song exists. A pair is eligible only when both songs
> pass the study's qualification endpoint (Q1-Q10, and Q11 if adopted). The draw runs only after the primary
> analysis is recorded. The report gives, per arm and per pair: songs started, songs qualified, pairs eligible (equal to
> the primary's both-qualified cell), pairs drawn, pairs listened and pairs missing. Part B draws at most 10 excerpts
> from all study songs, qualified or not, with the part-A songs left out, and is counted separately per arm, including
> `part_b_stopped_after`. If fewer than 20 pairs are eligible, all are used. No pair or song is replaced, removed or
> redrawn after rating starts, and none is chosen by hand.

### 10.3 R5's masking text: accept, with proposed wording

R5 asks for flags on short padded excerpts, the actual section and possible instrumentation cues, hidden during
ratings. b70 part 5 §7.2 already states the length/instrumentation and non-naive-listener limits (V). Research
**accepts** R5's addition and merges the two.

**Proposed masking wording (I):**

> Masking limits. Arms can differ in instrumentation, density or texture. Those differences can reveal the arm, or
> they can be real musical effects of the treatment; the appendix cannot tell the two apart. The four-role F16
> template, equal brief tempo within a pair and equal 45 s excerpts reduce length and timbre cues but do not remove
> them. Each item records, from the SMF and the render log and not by ear: `pad_seconds`, the section where the excerpt
> starts, track count, program-change set and silent seconds. These are kept with the answer key, are not shown during
> ratings, and are reported with the counts after unblinding. Excerpts cover at most 45 s of a 32-bar song, and padded
> excerpts end in silence. The single listener is the system's owner, who knows which arms exist, so the listener is
> neither naive nor independent. No source read tests where an excerpt should start or whether 45 s represents a song
> (b25, Gaps). Results are one listener's counts, not a quality estimate or a population preference.

Kept unchanged (V: b70 part 5 §7.1-§7.2; R5 §7): owner only, no participant study, O07 removed by forward amendment,
counts only (no test, no p value, no interval, no sign test), outside every primary and secondary outcome and never in
the abstract, a hard stop at 60:00 with part B cut first (R: §66 G6), FluidSynth with FluidR3_GM for the whole packet,
and the oscillator fallback only by a dated ruling covering a whole packet.

<!-- part-5-6-9.md -->
# B85 R6 parts 5, 6 and 9: X7 endpoint lineage, X1 tool treatment (scientific side), X2/X3 replay and repair

Doc-only research input for 13.R6. Outcome-blind: no run outcome, Q value, per-arm value or result field was read or
inferred. Code read only at `3190b5597` with `git show` / `git grep`. Labels: **V** = verified in text or code at the
pin; **R** = reported by the lead or by an earlier note, not re-checked here; **I** = inference or proposal;
**U** = unknown. Nothing here allocates an id, authorises spend, registers a protocol or changes a rule.

Sources: 13.R5 (§4 Q1-Q10, X2, X3; §5 X1; §9 X7), b75 v3 §2-§5, b82 (M1, M4, M5, M7, M8), b81 §1.2 and §2.5 (Q11),
b70 part 4 §5-§6.

**Label warning (V).** 13.R5 §5 and the brief for this note call the curated generation-assistance set "option A" and
the six read-and-check tools "option B". b75 §2.5 uses the opposite letters (its option A is the read-and-check set).
This note uses names, not letters: **GEN** = curated per-role generation-assistance set; **RDR** = six read-and-check
tools (`score_summary`, `score_sections`, `score_notes`, `score_harmony`, `score_motifs`, `window_check_draft` with
the metric part off). v4 of the design should keep names and drop letters.

---

## Part 5. X7 endpoint: Q9, Q10 and edge rules for Q1-Q8

### 5.0 Code facts that the endpoint must work around (V, at 3190b5597)

| # | Fact | Where |
|---|---|---|
| F1 | The shipped fullsong route builds its structure from the MG-060 reference: `cmdFullSong` takes `orch::offlineReference()`; `runFullSongWorkflow` uses `options.request` if set, else `offlineReference()` (`gen::composeSong(referenceStudyRequest())`). | `real_validation.cpp` cmdFullSong ~1992; `full_song_workflow.cpp:43, 316` |
| F2 | The skeleton is the reference with every track's notes cleared (tracks, sections, tempo and meter kept). So the initial state is already note-empty, but its structure comes from the reference, not from a brief. | `full_song_workflow.cpp:45-49` |
| F3 | A window not selected for the provider (`providerWindows` filter, or the offline variant) is written by `windowPatch(reference, w)`: the reference's own notes, labelled `providerProfile "offline"`, `model "native"`. This is native fill with reference material. | `full_song_workflow.cpp:366-373` |
| F4 | The system text carries one example note per window (pitch 62, or 36 on drums, at the window start, a quarter long, velocity 96). | `WindowContextProvider::systemFor`, `real_validation.cpp` ~1632-1655 |
| F5 | The wire log `dispatch` event records sizes, `input_upper_estimate`, `max_tokens`, `worst_usd`, `tools_offered`, but no request body; the `result` event records usage, stop reason and tool names, but no answer text. Answer bodies exist only in the checkpoint file (`answer` events with the full response and `request_hash`), and only when a checkpoint is enabled. | `real_validation.cpp:455-470, 494-527, 781-787` |
| F6 | `cmdFullSong` defaults `--critique` to 1. A critique round can keep a revised draft. | `real_validation.cpp` ~2032; `full_song_workflow.cpp:446-471` |
| F7 | The window route does not run Coordinator roles; provenance at the job level is the job's `providerProfile` and `model` fields. b81's Q11 reads Coordinator role outcomes (`generation.role_outcomes`), which this route does not produce. | `full_song_workflow.cpp:356-410`; b81 §2.5; b82 M8 |

Consequences (I): the study route needs a brief-only initial-state builder (b75 §2.6 item 1), no provider-window
subset, critique 0, and a raw answer log plus tool-result log on every request (not only when a checkpoint is on).
Without F5's gap closed, neither Q9's "no injected reference" nor Q10 can be checked independently.

### 5.1 Q9: bounded leakage guard (not originality)

**Name and claim (I).** Rename Q9 to "**no reference leakage (scoped)**". It checks that no material from a fixed,
listed set of permitted synthetic references reached the exported song, by the two routes the study can create:
injection (the reference reached the model or the score) and reproduction above a fixed overlap threshold. It makes
no originality, plagiarism or copyright claim and searches no external, restricted or sealed data. An original song
must never fail for sharing a common progression, scale, arpeggio or groove.

Q9 = 1 only if all of 9a-9d hold.

**9a. Empty initial state (process check).** The oracle rebuilds the initial state from the brief's structured
fields alone with its own builder and compares: zero notes on every track; tempo, meter, bar count, sections and role
list equal to the brief; the envelope hash equal to the route's recorded initial hash. A planted initial state with
one leftover note, and one built from the MG-060 reference structure (F2) when the brief differs, must fail.

**9b. No injected reference (process check).** Over the raw request log (every system text, user turn, tool
description, tool result and inlined song-facts block of every request in both arms) and every snapshot the route
wrote: no span of reference note material. The test is the same overlap rule as 9c applied to note lists found in
request text (JSON note arrays, MGL), plus an exact check that no request contains the serialised MG-060 reference or
any listed fixture file in whole or in part (sha256 of each listed fixture's note block, and a rolling hash over
16-note windows). The F4 example note is listed and exempt (one note; below every k). A planted run with the MG-060
reference loaded into the inlined song facts or into a tool's base snapshot must fail (b75 §2.6 item 2).

**9c. Overlap with the permitted reference set (outcome check).**

- *Reference set R (frozen list, hashed):* the MG-060 reference composition as produced by the pinned build; every
  repository MIDI/MGL dev fixture used by the study route or its tests (enumerated by path and sha256 at freeze); the
  planted positive fixtures below. Nothing else. No sealed, restricted or external corpus is read.
- *Event representation (per track):* notes sorted by (onset, pitch). Non-drum monophonic view = the highest pitch per
  onset; polyphonic view = (onset, sorted pitch set). Onsets quantised to the sixteenth-note grid of the file's PPQ
  (PPQ/4 ticks). Inter-onset interval (IOI) in grid steps. Velocity, duration, channel and track name are ignored
  (so changing them cannot evade the test).
- *Exact overlap:* a run of at least **k_e = 16** consecutive events whose absolute pitches and IOIs equal a run in
  some track of R (any time offset, any track of R).
- *Near overlap:* a run of at least **k_n = 24** consecutive events whose pitch-interval sequence (transposition
  invariant) and IOI sequence match a run in R with at most one mismatched event per 12.
- *Non-triviality filter:* a matched run counts only if it has at least 4 distinct pitch classes and at least 3
  distinct pitch intervals, and is not a monotone stepwise scale run, a single repeated pitch, a repeated one-bar cell
  (period of 1 bar or less) or a plain arpeggio of one triad. Matches removed by the filter are reported, never failed.
- *Fail condition per track:* any exact run of length k_e after the filter, or any near run of length k_n, or matched
  runs (exact or near, k >= 8 after the filter) covering at least 50% of the track's events.
- *Drums:* excluded from the fail rule (GM grooves are highly conventional); exact drum-pattern overlap of four or more
  consecutive bars is reported descriptively per arm.
- *Harmony:* chord-symbol or root-progression equality is never a failure. A harmony track fails only through the
  polyphonic view (same voicings and rhythm), with k_e counted in note events, not chords.
- *Denominator:* Q9 is per song (any failing track fails the song). Per arm the report gives songs with any
  above-filter match of length >= 8 (descriptive), songs failing 9c, and the matched-run length distribution.

**9d. Arm-neutral tool screen (pre-pilot, 0 USD) (I).** The MG-060 reference is itself output of the native
generator (F1). A generation-assistance tool called with default or reference-like parameters can regenerate reference
spans without any leak, which would make Q9 an arm-differential trap for T. Before freeze, every offered tool that
returns notes is run over its parameter grid (or a seeded sample of it, plus its defaults) and its outputs are run
through 9c against R. Any tool that reproduces a failing run is re-parameterised, given a disjoint seed range, or
removed before freeze. After freeze, a 9c failure in T counts as a failure exactly as in P+.

**Thresholds and false-positive control (I).** k_e, k_n, the mismatch rate, the 50% coverage share and the filter
are proposals. They are frozen before the pilot by a person who has not seen the tool list (b75 §5.3), after a 0 USD
calibration:

| Fixture set | Expected |
|---|---|
| Common-pattern negatives (must pass): major and minor scale runs, Alberti bass, I-V-vi-IV and i-VI-III-VII block chords, four-on-the-floor, root-octave eighth bass, up/down triad arpeggios, a repeated single note, the F4 example note, a 2-bar riff repeated through a track | pass, 0 failures |
| Independent synthetic songs: at least 100 offline-engine songs from briefs and seeds disjoint from R, plus hand-written original fixtures | false-fail 0 of the set (if any fail, raise k before freeze, never after the pilot) |
| Planted positives (must fail): a whole reference track copied; 4 bars of a reference track inside an otherwise original track; the same transposed +5; shifted by one bar; with velocities and durations changed; moved to another track and channel; split across two windows | fail |
| Planted near-misses (documented): one note in 8 altered; retrograde; rhythm augmented x2 | pass; listed as known limits |

Wording rule: results say "no listed reference material above the stated threshold", never "original" or "no copied
material".

### 5.2 Q10: note provenance classes

**Classes (I).** Every exported note gets exactly one class. The oracle assigns it from logs, not from the product's
own provenance fields.

| Class | Definition | Qualifies? |
|---|---|---|
| `model_direct` | The note (track, onset tick, pitch, duration, velocity, after the frozen export transforms) appears in an **accepted** model answer of this run. Accepted = the last answer of a window attempt that passed ingest and was merged. | yes |
| `model_selected_tool` | The note appears in a typed tool output returned to the model in this run (recorded tool-result log with handler digest and arguments), and the model's accepted answer either re-emits it (copy-through) or references that output by id and the pipeline expands it. Copy-through notes that match both the answer and a tool output take this class. | yes |
| `deterministic_expansion` | The note is produced from qualifying material by a transform on a frozen whitelist that the oracle reproduces with its own code: MGL compile expansions (repeat, loop, pattern), merge, tick conversion at export, declared clamps. | yes, if the source note qualifies |
| `autonomous_native` | Produced by an engine without a model selection in this run: offline window (F3), skeleton notes, native fill, critique rewrite (F6), any engine output the model did not accept. | **no** |
| `fallback` | Produced after a provider failure by offline material (announced or not). The silent subset is also flagged as a product defect (b81 §1.2). | **no** |
| `unattributed` | No match in any log, a note from a rejected or superseded draft, a duplicated note beyond its source count, a note changed by an undeclared transform. | **no** (fail-closed) |

**Qualification rule, equal across arms (I).** Q10 = 1 iff every exported note is `model_direct`,
`model_selected_tool` or `deterministic_expansion` traced to an accepted answer of this run. The rule text is
identical for P+ and T. P+ has no tool log, so its notes can only be `model_direct` or `deterministic_expansion`; T is
not penalised for using its treatment, and P+ gets no native fill. Matching is a multiset match (counts matter).
Notes of mock-provider answers qualify only in fixtures labelled mock; a real run with any mock-labelled answer fails.

**Independent verification (I; answers b82 M7).** The oracle reads (1) a raw answer log with every response body
linked to its request hash, (2) a tool-result log with tool name, arguments, handler digest and output, and (3) the
exported `.mid`. It parses role-result JSON and MGL with its own reader (or, for MGL expansions it cannot reproduce,
hand-computed goldens on planted answers) and never calls the product compiler to build the mapping. Tool outputs are
taken from the log; a separate 0 USD replay check re-runs the pinned handler on the logged arguments and reports any
mismatch (handler non-determinism) as a defect. The residual dependence on the product's log writer is stated as a
limit, with planted truncated-log and duplicated-line fixtures (b82 M7).

**Planted cases (0 USD, mock or fault-injection provider):**

| Plant | Expected class | Q10 |
|---|---|---|
| Control: every window answered, accepted, merged | `model_direct` 100% | 1 |
| One offline window (`providerWindows` subset, F3) | `autonomous_native` | 0 |
| A note from a draft rejected at ingest, leaking into the merge | `unattributed` | 0 |
| An accepted note transposed by +1 at export | `unattributed` | 0 |
| A tool output the model did not include, inserted by the pipeline | `autonomous_native` | 0 |
| A tool output re-emitted by the model in its answer | `model_selected_tool` | 1 |
| A tool output referenced by id and expanded | `model_selected_tool` | 1 |
| An MGL repeat expanded to 4 bars | `deterministic_expansion` | 1 |
| A merge that duplicates one note | `unattributed` (count exceeds source) | 0 |
| A truncated role answer followed by offline material (b81 path B) | `fallback` | 0 |
| A critique round that keeps a revision (F6, critique 1) | `autonomous_native` | 0 |
| Skeleton with one note left | `autonomous_native` | 0 |
| Answer log missing one answer | `unattributed` | 0 |

Per arm the report gives the share of notes in each class (descriptive), never used to rescore Q.

**Q11 (b81) on this route (I, agreeing with b82 M8).** Q10 subsumes every note-affecting fallback. b81's Q11 is
defined on Coordinator role outcomes that this window route does not produce (F7), so adding it as written would fail
closed on a missing field. Keep Q11 descriptive for the study route; count `commentary_omitted` and truncations per arm
as mechanism measures; define a started run whose result file or logs are missing as Q = 0 (oracle fail-closed),
distinct from unstarted rows (missing).

### 5.3 Edge rules for Q1-Q8 (I)

| Topic | Rule |
|---|---|
| Song span | End tick E = 32 bars x 4 beats x PPQ. Span comes from note events only. |
| Trailing silence | Allowed inside the 32 bars. Added rule (Q5b): every 8-bar span of the form contains at least one onset from some role, so a song cannot end in 8 or more silent bars or have an 8-bar hole. Beyond that, silence never fails. |
| Notes past the end | Any note-on at or after E, or any note-off after E, fails Q5. A writer clamp that cuts a note at E must be on the transform whitelist (and then the note qualifies under Q10 only if the clamp is declared). |
| End-of-track | Exactly one per track, at a tick >= the track's last event; meta events at E are allowed. Missing or duplicate EOT fails Q3. |
| Rests | Optional rests never fail. A role required in a section by the frozen requirement table with zero onsets there fails Q7. |
| Empty material | A song with zero notes fails Q6 (and Q5/Q7). A required role with an empty track fails Q6. Extra empty tracks pass and are reported; an extra non-empty track not in the manifest fails Q6. |
| Track and channel identity | Role mapping comes from the route's frozen role manifest (role -> track index and channel), not from track names. Format 1 is required (format 0 fails Q3); a conductor track holding only tempo/meter is excluded from role counting. Drums on channel 10 (index 9) only; each other role on one non-percussion channel, distinct between roles. A role's notes spread over two tracks or channels fail Q6. Track-name mismatches are reported, not failed. |
| Tempo rounding | Expected value = round(60,000,000 / BPM) microseconds per quarter (128 BPM -> 468750); accept that value or +-1 microsecond. Identical duplicate tempo events at tick 0 (one per track) pass and are reported; any other value or any later tempo event fails Q4. |
| Meter | 4/4 (nn 4, dd 2) at tick 0; clocks and 32nd fields ignored; any other time signature event fails Q4. Key signature and marker metas are ignored. |
| PPQ | Any PPQ; bars computed from it. SMPTE time division fails Q3. |
| Same-pitch overlap | On one track and channel, a note-on of pitch p while p is sounding fails Q8; two notes of p with the same onset fail Q8. Abutting (off tick = next on tick) passes. Different-pitch overlaps (chords, legato) pass. Drums are exempt from the overlap rule (drum durations are not meaningful) but not from the lifecycle check. |
| Stuck notes (lifecycle, separate from overlap) | Note-on with velocity 0 is a note-off. Every note-on must be closed on the same channel and pitch before the track's EOT; an unmatched note-on fails Q3. An orphan note-off is reported and passes. |
| Duration and velocity | Zero-length notes (on and off at one tick) fail Q8; velocity 1-127. Pitches inside the role's range table; drums inside the frozen GM percussion table. |
| Missing sections | Section boundaries come from the brief's form, never from file markers. Missing or wrong marker text is reported only. Q7 checks onsets against the brief's sections. |
| Invalid export | Zero bytes, unparseable, more than one export, hash mismatch with the recorded sha256: Q2 or Q3 fails, Q = 0. A started run with no export or no result file is Q = 0; an unstarted row is missing. |
| Other events | CC, program change, pitch bend and sysex are allowed and ignored by Q4-Q8; malformed events fail Q3. |
| Q1 | Any unresolved `uncertain` request, any ceiling stop (part 9), or a missing end record fails Q1. On a same-cell rerun after a definitive zero-token refusal the last attempt is scored and attempt 1 is reported. |

Each row gets a positive and a negative planted fixture with hand-computed expected values (b75 §5.3), and a second
implementation for Q4-Q8 and Q10.

---

## Part 6. X1 tool treatment: scientific side

### 6.1 What each option actually answers (I)

| | GEN: curated generation assistance | RDR: six read-and-check tools |
|---|---|---|
| Question | Does giving the model typed musical generators (role-native harmony, melody and rhythm helpers) plus draft-safe reading raise the share of independently qualified complete songs under equal maximum resources? | Given that P+ already gets the inlined song summary and the same validator feedback, does on-demand detail reading and a pre-submission check raise that share inside N = 3? |
| Contrast | model + toolkit vs model alone (system-level) | timing and initiative of checking, plus detail on demand |
| Owner's question | Matches it (13.R5 §5: tools that help generate) | Narrower; a different question |
| Likely effect size | Unknown; could be larger, since tools can supply valid material that fits the window rules | Small expected: P+ gets the summary and the check feedback already; a read call in T spends a turn that P+ can use to revise (b82 M1) |
| Main validity risk | The effect may come from the engines rather than from the model's use of them; Q9 regeneration of reference material (5.1 9d); Q10 lineage; caps and parameter limits; tool-definition tokens under the equal input ceiling | Low ceiling on effect; the contrast is partly turn structure, not information |
| Provenance | Needs `model_selected_tool` lineage and the tool-result log | All notes `model_direct`; Q10 simple |

### 6.2 Which is the stronger contribution (I)

GEN is the stronger contribution if it can be qualified. It answers the owner's question, it tests the feature the
product is built around (typed musical tools offered to the model), and a null or negative result is still
informative about that system. Its estimand must be labelled honestly: "access to a fixed typed generation toolkit",
a system-level comparison, not "the model composes better". A positive GEN result cannot separate the engines'
contribution from the model's selection; the design should say so and should not add an engine-only arm to the paid
study (a 0 USD engine-only descriptive table on the same briefs can give context and is never pooled).

RDR answers a real but narrower question: whether on-demand inspection and self-checking help when the baseline
already has the same facts and the same validator feedback. It is cleaner (simple provenance, no Q9 trap, small
schema load) and lower risk, but likely small in effect, so at the funded n (b82 M9) it would most likely end
unresolved. It is not a test of generation assistance and must not be titled as one.

### 6.3 Qualification conditions for GEN (I; costs from the lead)

GEN is qualified for the pilot only if all of these hold on a 0 USD mock census on the study build:

1. Per role and stage: at most 16 tools per role and 20 strict tools per request, at most 24 optional and 16
   union-typed parameters across a request's strict schemas (V: `role_tools.h:26`, `toolloop.h:20`,
   `structured.h:42-43`).
2. Every tool reads the draft branch or is stateless; none needs an opened file workspace session (the registry
   `score.*` readers do, b70 part 4 §6.1).
3. Side-effect class read or propose only; no project mutation, no file, shell or network capability.
4. No metric leakage, direct or indirect: no `metrics_catalog` or `evaluate_*`, and no generator that ranks or filters
   by guard-family metrics internally (per tool, a handler read stating which metrics, if any, it calls).
5. Q10 lineage works: tool outputs are logged with ids and handler digests; the 5.2 planted cases pass.
6. 9d screen passes: no offered tool reproduces a 9c failing run from R.
7. Deterministic outputs: the same logged arguments and seed give the same output on replay.
8. Route feasibility inside N = 3: a mock path exists in which T can call a generator, incorporate its output and give
   the final answer inside N, with the MG-1101 final no-tool turn counted (b82 M1); worst-case input tokens per request
   with the tool definitions fit the equal input ceiling.
9. Engineering cost within the dependency-closed slice the lead states (adapter work, logs, census). The lead supplies
   this number; research does not estimate it.

### 6.4 If GEN cannot be qualified (I)

- Say so in the design and the status, with the failed condition(s).
- Do not substitute RDR silently, and do not run RDR under GEN's title or question. RDR runs only if the owner
  explicitly accepts it as a different study with its own title ("on-demand reading and checking tools"), question,
  and estimand, before the pilot.
- The preferred path is a 0 USD local feasibility round (mock and, if authorised, local Qwen) on fresh development
  briefs, then a return to design review; keep the money rather than spend 400 USD on a question the owner did not ask.
- One fixed treatment is chosen before the pilot; no switch after any pilot or main-block data.
- No "MCP" wording unless MG-1135 proves parity for the exact selected set; otherwise "typed in-app tools".

---

## Part 9. X2/X3: is the lower-ceiling replay exact? Repair contract points

### 9.1 Code facts at 3190b5597 (V)

1. **No per-song ceiling exists on the fullsong route.** `FullSongOptions::budget` (`SharedBudgetLimits`) is never set
   in `cmdFullSong`; its defaults are 0 = unlimited for calls, tokens and wall time (`parallel_roles.h:35-38`). The
   only USD limits are run or share level: the wire guard's cap over the share's spend file, the key-ring combined cap,
   and `ai::BudgetLimits::maxCost` set to the remaining run cap (`ChainBuilder::build`, `real_validation.cpp:1335-1338`).
2. **Every enforcement layer stops on reservation, before the request, not on booked crossing.**
   - Wire guard: refuses when `committed + inflight + worst > cap`, where `worst` = (input upper estimate + 400) x
     max(input, cache-write rate) + `max_tokens` x output rate; then sets `halted` and every later request in the
     process is refused (`real_validation.cpp:405-427`).
   - `ai` budget preflight: refuses when `used + worst-case request cost > maxCost`, and likewise for requests,
     input, output and total tokens and duration (`src/ai/budget.cpp:400-425`).
   - `SharedBudget::reserve`: refuses when `tokens + reserved + (inputEstimate + maxTokens) > maxTokens`, with
     `inputEstimate` a fixed 4000 on this route (`parallel_roles.cpp:31-52`; `real_validation.cpp` `o.inputTokenEstimate
     = 4000`).
   So b82 M5's condition is confirmed: a replay that re-scores on booked crossing would keep songs that the route, at
   that lower ceiling, would have stopped earlier.
3. **Booked spend is cache-priced, not uncached-equivalent.** `charged` uses input, output, cache-write and cache-read
   rates separately; an unreported usage is charged at `worst` (`real_validation.cpp:476-486`). b75's C is
   uncached-equivalent; that number is not computed anywhere on the route.
4. **Caps are not visible to the model.** The window user turn (`windowRequestText`) holds task, track, role, section,
   bars, instruction and, on repair, issue codes; the system text (`WindowContextProvider::systemFor`) holds the song
   frame, rules, schema and example; neither carries a cap, remaining budget, cost or count. A refused request is not
   sent, so the model never sees a refusal message. No code found that trims `maxTokens` or tool turns to the remaining
   budget (`full_song_workflow.cpp:169-185, 386-388`; `budget.cpp` preflight only refuses).
5. **The per-request log is nearly sufficient for replay.** Each `dispatch` line records `max_tokens`,
   `input_upper_estimate`, `worst_usd`; each `result` line records input, output, cache tokens, `charged_usd`,
   `wall_ms` and `utc` (`real_validation.cpp:455-470, 494-527`). It does not record the uncached-equivalent amount, the
   ceiling state before the request, or which layer would bind; `utc` resolution was not checked (U).
6. **Repair mechanics.** A repair is a fresh single-turn request with the window task and issue **codes** only
   (`i.code`), without the earlier draft (`full_song_workflow.cpp:178-183, 389, 414-415`). A provider or tool-loop
   failure returns an error at once and uses no repair (`:393, 403`); only an unparsable or ingest-rejected answer
   is repaired. After the repairs run out, an object answer is passed on and quarantined and the route continues with
   the next window (`:417`). The tool loop allows 8 provider calls per attempt by default (`toolloop.h`
   `maxIterations = 8`); no MG-1101 final no-tool turn exists at this pin (no match for it under src/include). The
   plan-only variant sends exactly one request per attempt, so the b75 P+ in-attempt check-and-revise turn does not
   exist yet.
7. **Any other failure halts the run.** A non-truncation failure, a refusal stop or an unknown stop reason sets
   `halted` (`real_validation.cpp:531-535`); all later requests in that process are refused.

### 9.2 Verdict on X2 (I)

The 0.5C / 0.75C curve in b75 §3.2 is **not exact as written**. It is a recorded-trajectory truncation sensitivity.
It becomes exact for the recorded path only if all of these hold, each proven on mocks:

- the study route has one authoritative per-song ceiling layer, and its stop rule is stated (reservation before the
  request, as every current layer does) and applied identically in the replay;
- the replay uses the same worst-case formula, the same input estimator, the same uncached-equivalent price table and
  the same "committed before this request" quantity, read from the per-request log;
- ceilings and remaining budget are hidden from the model (true at this pin, fact 4, and must stay true for tool
  results and error text in the study route);
- nothing earlier in the song depends on the ceiling value (no trimming of `max_tokens`, tool turns or final-turn
  timing to remaining budget; true at this pin, must stay true);
- after a stop no request is sent and the song scores Q = 0 (fact 7 gives this per process; one process per song
  keeps a stop from spilling into the next song);
- every ceiling type is re-scored by the same fraction, or the text states that only USD is re-scored (b82 M5).

Under those conditions the replayed outcome at fraction f is: Q_f = 0 if some request i on the recorded path has
committed_before_i + worst_i > f x C (or the analogous token, request or wall test), else Q_f = Q. Because booked spend
only rises, this is exact for the recorded path. It still says nothing about higher ceilings, and wall-clock replay is
exact only for the recorded latencies. Higher-ceiling statements stay out.

### 9.3 Repair contract points for R7/R8 (I)

Ceilings and replay (X2):

1. One per-song ceiling layer for the study (USD uncached-equivalent C, input tokens, output tokens, requests per
   attempt N and per song, wall time), with the stop rule "refuse before dispatch if committed + worst-case of this
   request would exceed the ceiling", written once and used by route and replay.
2. Run, share and key-ring caps are set so they cannot bind before the per-song ceiling during a song; a stop by any
   non-study layer is classified administrative or provider-side (6.7), not a ceiling stop, and reported separately.
3. Per-request log adds: uncached-equivalent worst case and booked amount, committed-before values for every ceiling
   type, the ceiling values' hash (not the values in operator fields), and millisecond timestamps.
4. Hidden-ceiling test: planted sentinel ceiling values never appear in any request body, tool description, tool
   result or error text returned to the model; request bytes are identical between mock runs at C and 0.5C up to the
   replayed stop index.
5. Prefix-equivalence test on mocks: runs at C, 0.75C and 0.5C stop at exactly the replay-predicted request for each
   ceiling type. Planted case: a song whose booked spend stays under 0.5C but one reservation would cross it; the
   replay must stop it.
6. No budget-dependent adaptation anywhere (max tokens, tool turns, final-turn trigger, retries).
7. One process per song, so a halt cannot affect the next song.
8. Reruns after a definitive zero-token refusal: ceiling per attempt, last attempt scored, attempt-1 sensitivity and
   all attempt costs in study spend (b75 §3.3).

Repairs and turns (X3):

9. Repair feedback is the same full issue text (code, path, message, at most 20 lines) in both arms; whether the
   previous draft is included in the repair request is fixed and equal across arms (at this pin it is not included,
   fact 6).
10. One definition of a failed attempt for both arms: an unparsable answer, an ingest rejection, a tool-loop limit
    stop, an invalid final turn and a truncated answer each consume one repair. At this pin a tool-loop failure skips
    the repairs entirely (fact 6), which is an arm asymmetry: T has failure modes that P+ lacks.
11. N = 3 provider requests per attempt in both arms, the MG-1101 final no-tool turn counted inside N; `maxIterations`
    set to give exactly N in T; the P+ in-attempt check-and-revise path built so P+ can use up to N. Both proven by the
    0 USD mock census with its log hash in the protocol (b75 §2.3).
12. The after-exhaustion policy is frozen and equal: continue with the next window (current behaviour, fact 6) or
    halt the song. Repair counts per window are reported as 0/1/2/never, plus "not attempted" for windows after a halt.
13. `--critique 0` and no provider-window subset in the study command (facts F3, F6 of part 5).
14. If N = 3 cannot give both arms a fair path on the no-send fixtures, the design is changed before the pilot; N is
    never raised during the main block.

### 9.4 Open items (U)

- Whether MG-1101, MG-1133 and the P+ feedback path on the study build keep facts 4 and 6 above (hidden caps, no
  adaptation): to be checked on that build, not assumed from 3190b5597.
- The `utc` timestamp resolution in the wire log.
- GEN's engineering cost and census (lead).

<!-- part-7-8.md -->
# b85r6 parts 7-8: X8 money and independent statistics for the 400 USD study (13.R6 input)

Date: 2026-12-10 (EST). Doc-only research agent, outcome-blind. Inputs read: 13.R5 (`MidiGenesis-tmp/r6/r5.md`, whole,
§6 in detail), b75 §§2.3, 3, 4.5-4.7, 6.1-6.7, 7; b82 §§1-3 (goldens, simulation, M4-M6, M9); b47 rev 2 §3.6;
rulings-2026-12-10 §36, §60-§62. Code read only through `git show/git grep 3190b5597 -- src` (no build, no binary, no
token, no paid call, no run output, no result file). Nothing existing was edited. Every number below is either code fact,
arithmetic on stated planning values, or a simulation on assumed parameters; none is a measured F16 cost or outcome.

Labels: **V** verified here (code at 3190b5597 or recomputed arithmetic); **R** reported by another document (cited);
**I** inference or proposal; **U** unknown.

Script: `agents-1210b/b85r6/stats_r6.py`, `python -I`, standard library only. Seeds: **20261210** (interval grid,
5,000 replicates per cell), **20261211** (money simulation, 4,000 replicates per cell). Full output:
`agents-1210b/b85r6/stats_r6_output.txt`.

---

## Part 7. X8 money

### 7.1 Three money quantities, defined against the code (V unless marked)

| Quantity | Definition | Where it lives at 3190b5597 |
|---|---|---|
| **Billed USD** | What the provider actually charges the key (console/invoice). Ground truth for money; known only after reconciliation. The route never sees it. | Not in code. §62 (R) shows it differs from booked: 4.204130 USD of zero-token key-2 credit refusals booked in the reserve share but not billed, and about 6.40 USD still unreconciled ("under review", never zero). |
| **Booked USD (code)** | Per request, the key-ring charge: `estimateCost(actual usage)` at the configured user prices, **including cache-write and cache-read rates** when usage reports them; the full preflight worst case when usage is not reported; 0 when the failure is classed unbilled. | `src/ai/key_ring.cpp:576-585` (`settle`), `:631-648` (decorator); `src/ai/budget.cpp:41-72` (`estimateCost`), `:470-490` (attempt ledger: not sent = 0; HTTP >= 400 without usage = "assumed not billed" 0; otherwise worst case). |
| **Booked uncached-equivalent allowance (design)** | b47 §3.6 / b75 §3.1: every token, cache reads and writes included, priced at the uncached input rate, plus output. The quantity C and E are stated in. | **Not in code**: `git grep -i "uncached\|booked"` over src, tools and tests returns nothing (V). It is a design counter the route must add [engineering confirms]. |
| **Worst-case reservation (per request)** | Before dispatch: input upper bound `ceil(chars/2) + 16 x (turns + 1)` tokens (system, turns, tool calls, tool results, tool definitions and output schema all counted) priced at the **uncached** input rate, plus `maxTokens` output. Reserved on the key, released and replaced by the charge on settle; **kept reserved, never resent** on an uncertain failure (timeout, network, cancelled, server error, malformed response). | `src/ai/budget.cpp:79-102` (`estimateInputTokensUpperBound`, `preflightEstimate`); `src/ai/key_ring.cpp:523-556` (`preflight` adds `worst` to `reservedMicros`), `:373-398` (`decideRollover`: stop when spent + reserved + worst > combined cap), `:401-406` (uncertain/unbilled classes). |
| **Per-session cost limit (song ceiling as implemented)** | Before each request: refuse (over-cap, needs explicit approval) when `knownCost + worst > maxCost`. `knownCost` is booked at user prices (cache rates included), not uncached-equivalent. | `src/ai/budget.cpp:378-425` (V). |

Consequences (I):

1. **The implemented song stop is "reservation before request", not "booked crossing".** A song stops once
   booked + next worst case > C, so the usable allowance is C minus one request reservation. b82 M5 is confirmed in code;
   b75 §3.2's "exact" ceiling-curve claim must re-score with the same reservation rule on the per-request log.
2. **"Billed is never higher than booked uncached-equivalent" (b47 §3.6) is not guaranteed.** Cache writes are priced
   above the uncached input rate in the provider's published price structure (not re-checked in this pass, U for the
   exact multiplier). At 3190b5597 `src` sets no `cache_control` (V: `git grep cache_control` is empty), so explicit
   cache writes should not occur on the current route; whether the provider caches anything without it is U. The study
   should log cache-write tokens per request and treat any as a reconciliation item.
3. **Booked can be below billed** on the classes the code books at 0: unbilled failure kinds and HTTP >= 400 without
   usage. If the provider bills any of these, booked under-counts. This is one candidate explanation for part of §62's
   6.40 USD residue; it is a hypothesis (I), not a finding.
4. **The per-request reservation is roughly twice the real input.** `chars/2` against a typical 3.5-4 chars per
   token (I) makes the input part of the reservation about 2x actual. It protects money but shortens the usable song
   allowance by up to one inflated reservation.

**Stated per-request reservation used below (I).** b47 §3.6 planning prices 4 / 20 USD per million input / output
tokens (R), `--max-tokens 3000` (b47 §2, b75 §2.3 row 8, R): output part 3000 x 20e-6 = 0.0600. A late T request at
9,200 real input tokens (b47's T third call, R) reserves about 18,400 x 4e-6 = 0.0736. **w = 0.134, rounded up to
w = 0.15 USD per request.** A structural song maximum is 16 windows x 3 attempts (1 + 2 repairs) x N = 3 requests = 144
requests, so **W_song ~ 144 x 0.15 = 21.6 USD** at that context size, more with context growth (I). For scale, the lane O
worst case was 48.65 USD per song (§61, R).

### 7.2 n by guarantee versus n by expectation

- **Guaranteed n** (13.R5 form): n_G = min(150, 10 x floor(300 / (20 x C))). It is guaranteed only if C is an
  enforced upper bound on each song's booked allowance **including the in-flight reservation and held uncertain
  reservations**, and every pair reserves 2C before it starts. Then any outcome path completes n_G pairs from E = 300
  alone. Thresholds (V): n_G = 150 at C <= 1.00; 120 at C <= 1.25; 100 at C <= 1.50; 70 at C <= 2.14; 60 at C <= 2.50;
  below 60 (no-go) at C > 2.50.
- **Expected n** (b75 §4.5): n_E = min(150, 10 x floor(300 / (10 x (u_P+ + u_T)))). A target, not a funded count.
- **Stop-short risk** is the probability that the whole-pair start rule (start pair k only if E - spent - held >= 2C)
  ends the block before the target. It is 0 at n_G by construction. At n_E it depends on the cost spread and on C.

Simulation (seed 20261211, 4,000 reps; song cost lognormal with the stated mean and CV, censored at C; contingency not
used): see table 7.2. Columns: guaranteed n; share of songs stopped by C per arm; n_E at the true means; probability the
block completes n_E; n95 = the largest multiple of 10 completed with probability >= 0.95.

| Scenario (mean P+ / T) | CV | C | n_G | T capped | P+ capped | n_E | P(complete n_E) | n95 |
|---|---|---|---|---|---|---|---|---|
| b47 low (0.795 / 1.480) | 0.5 | 1.25 | 120 | 0.550 | 0.116 | 130 | 1.000 | 150 |
| b47 low (0.795 / 1.480) | 0.5 | 1.5 | 100 | 0.395 | 0.057 | 130 | 1.000 | 140 |
| b47 low (0.795 / 1.480) | 0.5 | 2.5 | 60 | 0.090 | 0.004 | 130 | 0.883 | 120 |
| b47 low (0.795 / 1.480) | 0.5 | 5.0 | 30 | 0.002 | 0.000 | 130 | 0.370 | 120 |
| b47 low (0.795 / 1.480) | 0.5 | 10.0 | 10 | 0.000 | 0.000 | 130 | 0.077 | 110 |
| b47 low (0.795 / 1.480) | 1.0 | 1.25 | 120 | 0.416 | 0.169 | 130 | 1.000 | 150 |
| b47 low (0.795 / 1.480) | 1.0 | 1.5 | 100 | 0.333 | 0.119 | 130 | 1.000 | 150 |
| b47 low (0.795 / 1.480) | 1.0 | 2.5 | 60 | 0.148 | 0.037 | 130 | 1.000 | 140 |
| b47 low (0.795 / 1.480) | 1.0 | 5.0 | 30 | 0.030 | 0.004 | 130 | 0.658 | 120 |
| b47 low (0.795 / 1.480) | 1.0 | 10.0 | 10 | 0.003 | 0.000 | 130 | 0.263 | 110 |
| b47 mid (1.325 / 2.466) | 0.5 | 1.25 | 120 | 0.885 | 0.455 | 70 | 1.000 | 130 |
| b47 mid (1.325 / 2.466) | 0.5 | 1.5 | 100 | 0.793 | 0.309 | 70 | 1.000 | 110 |
| b47 mid (1.325 / 2.466) | 0.5 | 2.5 | 60 | 0.396 | 0.057 | 70 | 1.000 | 80 |
| b47 mid (1.325 / 2.466) | 0.5 | 5.0 | 30 | 0.042 | 0.001 | 70 | 0.999 | 70 |
| b47 mid (1.325 / 2.466) | 0.5 | 10.0 | 10 | 0.001 | 0.000 | 70 | 0.943 | 60 |
| b47 mid (1.325 / 2.466) | 1.0 | 1.25 | 120 | 0.655 | 0.364 | 70 | 1.000 | 140 |
| b47 mid (1.325 / 2.466) | 1.0 | 1.5 | 100 | 0.571 | 0.286 | 70 | 1.000 | 130 |
| b47 mid (1.325 / 2.466) | 1.0 | 2.5 | 60 | 0.332 | 0.120 | 70 | 1.000 | 90 |
| b47 mid (1.325 / 2.466) | 1.0 | 5.0 | 30 | 0.103 | 0.023 | 70 | 1.000 | 70 |
| b47 mid (1.325 / 2.466) | 1.0 | 10.0 | 10 | 0.018 | 0.002 | 70 | 0.892 | 60 |
| aisong-like (0.56 / 0.81) | 0.5 | 1.25 | 120 | 0.125 | 0.026 | 150 | 1.000 | 150 |
| aisong-like (0.56 / 0.81) | 0.5 | 1.5 | 100 | 0.063 | 0.010 | 150 | 1.000 | 150 |
| aisong-like (0.56 / 0.81) | 0.5 | 2.5 | 60 | 0.004 | 0.000 | 150 | 1.000 | 150 |
| aisong-like (0.56 / 0.81) | 0.5 | 5.0 | 30 | 0.000 | 0.000 | 150 | 1.000 | 150 |
| aisong-like (0.56 / 0.81) | 0.5 | 10.0 | 10 | 0.000 | 0.000 | 150 | 1.000 | 150 |
| aisong-like (0.56 / 0.81) | 1.0 | 1.25 | 120 | 0.175 | 0.083 | 150 | 1.000 | 150 |
| aisong-like (0.56 / 0.81) | 1.0 | 1.5 | 100 | 0.124 | 0.055 | 150 | 1.000 | 150 |
| aisong-like (0.56 / 0.81) | 1.0 | 2.5 | 60 | 0.038 | 0.013 | 150 | 1.000 | 150 |
| aisong-like (0.56 / 0.81) | 1.0 | 5.0 | 30 | 0.005 | 0.001 | 150 | 1.000 | 150 |
| aisong-like (0.56 / 0.81) | 1.0 | 10.0 | 10 | 0.000 | 0.000 | 150 | 1.000 | 150 |

b47 high (pair 7.582): n_E = 30, no-go at every C; full rows in the output file.

Reading (I):

- At b47's mid window-route prices (pair 3.791) **no C gives a guaranteed n >= 60 without stopping a large share of T
  songs on C**: n_G = 60 needs C <= 2.50, where 33-40% of T songs (and 6-12% of P+ songs) stop on the ceiling; n_G = 100
  (C = 1.50) stops 57-79% of T songs. Those stops are Q = 0 by design (b75 §3.2), so the guarantee would be bought by
  making the ceiling, not the tools, decide the primary. With a C that rarely binds (5-10), n_G is 10-30: no-go. The
  expected rule gives 70 and completes it with probability 0.89-1.00, because 300 / 3.791 = 79 leaves slack. 13.R5's "do
  not promise 70-130 funded pairs" is right; at mid prices the honest guaranteed figure is below 60.
- At b47 low prices, stop-short risk is real when n_E fills E tightly: n_E = 130 completes with probability 0.88 at C = 2.5
  (CV 0.5) and only 0.37 at C = 5, because the whole-pair rule needs 2C of headroom at the end.
- At aisong-like costs (0.56 / 0.81, a different route, R4, R) the guaranteed rule reaches 100-120 at C = 1.25-1.50 with
  6-18% of T songs capped. **100-120 guaranteed pairs with rare ceiling stops need an F16 route at roughly one third of
  b47's mid window prices or less.** Actual F16 cost is U.
- n95 is inflated at low C because capped songs are cheap failures; it must be read beside the capped shares. It is a
  legitimate cost-only target only if registered with C fixed first; the guaranteed core plus cost-only extension below
  removes the stop-short risk instead.
- Model limits (I): lognormal costs, independent songs, arms equal in CV, no reruns, no held reservations; the
  reservation-before-request stop is approximated as booked = min(cost, C).

**Research view on sizing (I):**

1. Register **n_G** as the funded core (whole n reserved at the common C), as 13.R5 prefers. Not-run pairs are then
   exceptional (keys, driver).
2. Optional **cost-only extension in blocks of 10** up to 150: after the core, a script that sees no Q value starts the
   next block of 10 pairs only if E - spent - held >= 10 x 2C. Pair order is the sealed salt order, so extension depends
   on money only, not on outcomes. The primary is computed once, over core plus completed blocks. Registered before
   the pilot or not at all.
3. **Unfundable next pair**: if E - spent - held < 2C before any pair (core or block), the block ends; every remaining
   intended pair is "not run (budget)", administrative missing, inside the 6.3 bounds. The contingency is never used to
   start or finish a pair. This replaces b75 §4.7 (b) "plus the unused contingency".
4. If n_G < 60 at the C the pilot requires, the study is **no-go as written** (13.R5); return to the 0 USD feasibility
   work, not to a smaller primary or a larger contingency.

### 7.3 Pilot: count every initiated attempt; can 8 statuses per arm fit 40 USD?

**Corrected rule (I, replaces b75 §7.2's "completed songs only" and its factor-2 fallback):**

- An **initiated attempt** is any pilot attempt with at least one request that passed preflight (a reservation was
  made): first attempts, attempt-2 reruns, capped, failed, partial, halted and model-refused attempts. Its cost is booked
  charge plus any reservation still held (uncertain) at its worst case. A zero-token spend refusal is an initiated
  attempt with 0 booked and is counted operationally.
- Per-arm all-attempt cost = sum over every initiated attempt of the arm / 8 pilot cells; the tail statistic is the
  largest single attempt. A capped attempt enters as ">= C_p" (right-censored), never as its completed-song cost.
- **Accounted status** per cell (13.R5): qualified-or-not is not shown; the status is one of complete, capped,
  model-side stop, provider-side halt, not run. Eight accounted statuses per arm are required, with no unresolved
  `uncertain` reservation and the route and guard fields present.
- Any unstarted pilot cell, or any unresolved reservation, is **no-go** (fresh owner decision), not a fallback.
- **Censoring no-go:** if 2 or more of 8 songs in either arm stop on C_p, the pilot cannot support a main C above C_p;
  report pooled cap counts and stop (no-go or fresh owner decision).

**Arithmetic under enforced reservations.** The pot must hold every initiated attempt at its ceiling:
(16 + r) x C_p <= 40, with r the most reruns allowed inside the pot. With the per-attempt reservation equal to the song
ceiling C_p (whole-attempt reservation, single worker, sequential):

| Pilot reruns inside the 40 (r) | Largest C_p | Requests that fit one attempt at w = 0.15 |
|---|---|---|
| 0 (reruns from contingency) | 40 / 16 = **2.50** | 16 |
| 4 (2 per arm, the 7.3 technical limit) | 40 / 20 = **2.00** | 13 |

- So **yes, 8 statuses per arm fit 40 USD only with a per-attempt pilot ceiling of 2.00-2.50 USD.** A 16-window song
  needs at least 16 requests (one per window, no revision or repair), so at w = 0.15 a 2.00 ceiling cannot even reserve
  one request per window at the same time; it works only because reservations are released request by request (the
  song's booked charge, not 16 simultaneous reservations, must stay under C_p). The usable allowance is C_p - w.
- b75 §7.2's pilot ceiling **W per song (~21.6 USD at the stated w, I) cannot be reserved**: one pair needs 2W ~ 43 > 40.
  13.R5's pilot defect is confirmed.
- At b47 mid prices the T mean (2.466) is at or above both feasible C_p, so a third to more than half of T pilot songs would stop on C_p (see table
  7.2's capped shares at C = 2.0-2.5). The pilot would then fund and still fail the censoring no-go. **The pilot is
  informative only if the F16 route costs well under about 2 USD per song**, which no measured number shows yet (U).

### 7.4 The 60 USD contingency: rules (I)

Allowed, each draw logged with cell, reason, amount and time:

1. One same-cell provider-side or driver-fault rerun per cell (b75 §6.7), at its own ceiling C, booked to the
   contingency. Capacity: floor(60 / C) reruns (24 at C = 2.50, 40 at C = 1.50).
2. Reservations held on `uncertain` requests until reconciled (the cell's song ceiling still contains them; the
   contingency covers only the evaluation pot's shortfall while they are held).
3. Reconciliation residue: billed above booked (cache writes, booked-zero classes billed), each item named.
4. Pilot reruns if the owner chose the r = 0 row of 7.3.

Never: a new pair or block, raising C or any ceiling, covering a routine shortfall of E, an outcome-driven rerun, a
second rerun of a cell, extending the pilot, or any draw that would let a request run without its reservation.

If the contingency cannot cover a rerun at C, the rerun is not done; that cell is "not run (contingency)", missing,
inside the 6.3 bounds. Unused contingency stays unspent. Every contingency draw is a disclosure line.

---

## Part 8. Independent statistics

### 8.1 Goldens (V, reproduced by `stats_r6.py`)

| Row (e, f, g, h), z | Method 10 | Method 8 |
|---|---|---|
| (20, 12, 2, 16), 1.959964 | 0.056156 to 0.329207 | 0.061805 to 0.324162 |
| (35, 14, 0, 1), 1.959964 | 0.146074 to 0.417462 | 0.157320 to 0.414872 |
| (1, 98, 0, 1), 1.959964 | 0.917087 to 0.991643 | 0.917406 to 0.991584 |
| (27, 0, 0, 27), 1.959964 | -0.035070 to 0.035070 | 0.000000 to 0.000000 |
| (54, 0, 0, 0), 1.959964 | -0.066414 to 0.066414 | -0.066414 to 0.066414 |
| (0, 30, 0, 0), 1.959964 | 0.839468 to 1.000000 | 0.839468 to 1.000000 |
| (2, 97, 1, 0), 1.959964 | 0.872116 to 0.985366 | 0.872116 to 0.985366 |
| (20, 12, 2, 16), 1.644854 | 0.079009 to 0.310462 | 0.083761 to 0.306145 |

All rows equal b82 §1.1 and rulings §36 to six decimals. The first golden (20, 12, 2, 16) gives **0.056156 to 0.329207**
(method 10) and 0.061805 to 0.324162 (method 8). The implementation is the §36 text: Wilson without continuity correction,
phi numerator max(eh - fg - n/2, 0) when eh > fg, else eh - fg, phi = 0 when the margin product is 0, z = 1.959964.

### 8.2 Grid: expected half-width and P(interval excludes 0)

Model (b75 §6.5, b82 §1.2): per pair both = neither = (1 - D)/2, T-only = (D + Delta)/2, P+-only = (D - Delta)/2.
One `random.Random(20261210)` stream, `choices` with cumulative weights, 5,000 replicates per cell. "Excl. 0" is
P(L > 0); P(U < 0) is in the output file (at most 0.007 in every Delta > 0 cell). The normal column is
1.96 x sqrt((D - Delta^2)/n).

Each cell: method-10 mean half-width / P(L > 0), then method 8 in brackets (half-width / P), then the normal half-width.

| D | Delta | n 60 | n 90 | n 100 | n 120 | n 150 |
|---|---|---|---|---|---|---|
| 0.10 | 0.00 | 0.082 / 0.016 [0.076 / 0.035] 0.080 | 0.067 / 0.021 [0.063 / 0.024] 0.065 | 0.063 / 0.025 [0.060 / 0.029] 0.062 | 0.057 / 0.023 [0.055 / 0.027] 0.057 | 0.051 / 0.023 [0.049 / 0.027] 0.051 |
| 0.10 | 0.05 | 0.081 / 0.172 [0.075 / 0.260] 0.079 | 0.066 / 0.297 [0.062 / 0.317] 0.065 | 0.062 / 0.331 [0.059 / 0.354] 0.061 | 0.057 / 0.400 [0.054 / 0.431] 0.056 | 0.051 / 0.489 [0.049 / 0.523] 0.050 |
| 0.10 | 0.10 | 0.079 / 0.735 [0.072 / 0.864] 0.076 | 0.064 / 0.948 [0.060 / 0.982] 0.062 | 0.060 / 0.981 [0.057 / 0.995] 0.059 | 0.055 / 0.995 [0.052 / 0.999] 0.054 | 0.049 / 0.999 [0.047 / 1.000] 0.048 |
| 0.20 | 0.00 | 0.113 / 0.021 [0.108 / 0.030] 0.113 | 0.092 / 0.026 [0.090 / 0.029] 0.092 | 0.087 / 0.024 [0.085 / 0.027] 0.088 | 0.080 / 0.022 [0.078 / 0.028] 0.080 | 0.071 / 0.026 [0.070 / 0.029] 0.072 |
| 0.20 | 0.05 | 0.112 / 0.122 [0.107 / 0.160] 0.112 | 0.091 / 0.183 [0.089 / 0.189] 0.092 | 0.087 / 0.183 [0.085 / 0.198] 0.087 | 0.079 / 0.223 [0.078 / 0.242] 0.080 | 0.071 / 0.274 [0.070 / 0.283] 0.071 |
| 0.20 | 0.10 | 0.110 / 0.393 [0.106 / 0.461] 0.110 | 0.090 / 0.580 [0.087 / 0.593] 0.090 | 0.085 / 0.609 [0.083 / 0.632] 0.085 | 0.078 / 0.711 [0.076 / 0.737] 0.078 | 0.070 / 0.801 [0.069 / 0.816] 0.070 |
| 0.20 | 0.15 | 0.107 / 0.779 [0.102 / 0.833] 0.107 | 0.087 / 0.940 [0.084 / 0.947] 0.087 | 0.083 / 0.955 [0.080 / 0.961] 0.083 | 0.075 / 0.978 [0.074 / 0.982] 0.075 | 0.067 / 0.995 [0.066 / 0.996] 0.067 |
| 0.20 | 0.20 | 0.102 / 0.996 [0.097 / 0.999] 0.101 | 0.083 / 1.000 [0.080 / 1.000] 0.083 | 0.079 / 1.000 [0.076 / 1.000] 0.078 | 0.072 / 1.000 [0.070 / 1.000] 0.072 | 0.064 / 1.000 [0.063 / 1.000] 0.064 |
| 0.30 | 0.00 | 0.137 / 0.025 [0.133 / 0.028] 0.139 | 0.112 / 0.027 [0.110 / 0.028] 0.113 | 0.106 / 0.027 [0.105 / 0.028] 0.107 | 0.097 / 0.025 [0.096 / 0.026] 0.098 | 0.087 / 0.028 [0.086 / 0.030] 0.088 |
| 0.30 | 0.05 | 0.136 / 0.109 [0.132 / 0.112] 0.138 | 0.111 / 0.145 [0.109 / 0.147] 0.113 | 0.106 / 0.144 [0.104 / 0.147] 0.107 | 0.097 / 0.167 [0.095 / 0.176] 0.098 | 0.087 / 0.194 [0.086 / 0.207] 0.087 |
| 0.30 | 0.10 | 0.134 / 0.295 [0.131 / 0.306] 0.136 | 0.110 / 0.423 [0.108 / 0.426] 0.111 | 0.104 / 0.446 [0.103 / 0.455] 0.106 | 0.096 / 0.512 [0.094 / 0.524] 0.096 | 0.086 / 0.611 [0.085 / 0.627] 0.086 |
| 0.30 | 0.15 | 0.132 / 0.581 [0.128 / 0.593] 0.133 | 0.108 / 0.776 [0.106 / 0.779] 0.109 | 0.102 / 0.818 [0.101 / 0.823] 0.103 | 0.094 / 0.874 [0.092 / 0.881] 0.094 | 0.084 / 0.933 [0.083 / 0.940] 0.084 |
| 0.30 | 0.20 | 0.128 / 0.859 [0.124 / 0.871] 0.129 | 0.105 / 0.966 [0.102 / 0.967] 0.105 | 0.099 / 0.973 [0.097 / 0.975] 0.100 | 0.091 / 0.991 [0.089 / 0.992] 0.091 | 0.081 / 0.997 [0.080 / 0.998] 0.082 |
| 0.40 | 0.00 | 0.156 / 0.026 [0.153 / 0.026] 0.160 | 0.129 / 0.027 [0.127 / 0.028] 0.131 | 0.122 / 0.021 [0.121 / 0.023] 0.124 | 0.112 / 0.027 [0.111 / 0.029] 0.113 | 0.100 / 0.022 [0.100 / 0.023] 0.101 |
| 0.40 | 0.05 | 0.156 / 0.096 [0.153 / 0.097] 0.160 | 0.128 / 0.111 [0.127 / 0.117] 0.130 | 0.122 / 0.117 [0.121 / 0.126] 0.124 | 0.112 / 0.135 [0.110 / 0.143] 0.113 | 0.100 / 0.159 [0.099 / 0.164] 0.101 |
| 0.40 | 0.10 | 0.155 / 0.246 [0.151 / 0.247] 0.158 | 0.127 / 0.326 [0.126 / 0.339] 0.129 | 0.121 / 0.363 [0.119 / 0.375] 0.122 | 0.111 / 0.403 [0.109 / 0.421] 0.112 | 0.099 / 0.499 [0.098 / 0.509] 0.100 |
| 0.40 | 0.15 | 0.153 / 0.476 [0.149 / 0.477] 0.155 | 0.125 / 0.621 [0.123 / 0.631] 0.127 | 0.119 / 0.663 [0.118 / 0.676] 0.120 | 0.109 / 0.758 [0.108 / 0.773] 0.110 | 0.098 / 0.829 [0.097 / 0.837] 0.098 |
| 0.40 | 0.20 | 0.149 / 0.729 [0.146 / 0.729] 0.152 | 0.122 / 0.877 [0.121 / 0.882] 0.124 | 0.116 / 0.910 [0.115 / 0.916] 0.118 | 0.106 / 0.955 [0.105 / 0.959] 0.107 | 0.095 / 0.981 [0.094 / 0.983] 0.096 |

Reading (I):

- Half-widths depend mainly on D, then n. At D = 0.30 they run from about 0.13 (n 60) to 0.085 (n 150); at D = 0.40
  from about 0.155 to 0.10. Method 8 is about 0.003-0.007 narrower, and excludes 0 slightly more often; method 10 is
  the registered primary (§36).
- The normal approximation tracks the method-10 mean half-width to within about 0.004 in every cell, so 13.R5's quick
  checks (.133 / .109 / .094 / .084 at D .30, Delta .15) are confirmed; simulated .132 / .108 / .094 / .084.
- 13.R5's reported probabilities (b70, R) check out: Delta .15, n 90 gives P(L > 0) 0.94 (D .20) and 0.78 (D .30), R5
  quoted .93 / .78; Delta .10, n 90 gives 0.58 / 0.42 (R5 .59 / .42); D .40, n 60, Delta .20 gives 0.73 (R5 .72);
  Delta .10, D .30, n 150 gives 0.61 (R5 .63).
- P(excl. 0) at Delta = 0.15, D = 0.30: 0.58 at n 60, 0.78 at n 90, 0.82 at n 100, 0.87 at n 120, 0.93 at n 150. At
  Delta = 0.10 it reaches 0.80 only at D = 0.20, n = 150 (and at D = 0.10). At Delta = 0.05 it stays under 0.3 for
  D >= 0.20.
- Under Delta = 0 (extra rows, not requested), method 10's P(L > 0) is 0.016-0.028 per cell, near the nominal 0.025.
  Method 8 reaches 0.035 at D = 0.10, n = 60: plain phi is slightly anticonservative when discordant pairs are few,
  which supports keeping method 10 primary.
- Sample sizes 13.R5 quotes check out (V): 80% power at Delta 0.10, D 0.30 needs n = 233
  ([1.96 sqrt(0.30) + 0.8416 sqrt(0.29)]^2 / 0.01 = 233.1); half-width 0.10 at D 0.30 near 0 needs 116; 0.08 needs 181.

### 8.3 Research view of "120+ preferred, 100 acceptable, 60-90 coarse" (I)

- **Agree with the ordering, with one correction of emphasis.** Going from 100 to 120 buys about 0.01 of half-width
  and +0.05-0.08 on P(excl. 0) at Delta 0.15. Going from 60 to 100 buys about 0.03 of half-width and +0.15-0.25. The big
  step is 60 -> 100; 100 -> 120 is modest. "100 acceptable" is the right floor for a confirmatory-sounding estimate;
  "120+ preferred" is a nice-to-have, not worth weaker safeguards (13.R5 agrees).
- **60-90 is coarse, not useless:** half-width 0.09-0.14 at D 0.20-0.30. It shows a 0.20 difference at D <= 0.30 with
  probability >= 0.86 and a 0.15 difference with about 0.58-0.94. It cannot distinguish 0 from 0.10.
- **D decides more than n.** b82 M9 is right that D near 2p(1 - p) is likely when one stochastic run decides a 16-window
  all-or-nothing endpoint: D 0.32-0.50 for p 0.2-0.5. At D 0.40 even n 150 shows Delta 0.10 with only about 0.5.
  The owner should read the D = 0.30-0.40 rows, not the D = 0.20 rows, as the planning case.
- An interval inside +/-0.10 around a near-zero estimate needs a half-width well under 0.10: that is plausible only at
  D <= 0.20 with n >= 100 (half-width 0.087 at n 100, 0.080 at n 120). At D >= 0.30 the expected half-width is 0.087 even
  at n 150, so "within +/-delta" stays unlikely (b75 §6.5's table agrees).

### 8.4 Is 400 USD worth it, or must a 0 USD feasibility phase come first? (I)

**A 0 USD feasibility phase must come first; the 400 USD is worth spending only if it passes.** Reasons:

1. **b82 X1 (floor/ceiling of Q) is unguarded.** If the pooled qualification rate is near 0 or 1, the main block buys a
   table near (0, 0, 0, n) and a narrow interval that reads "within +/-delta". Nothing in v3 checks this before money.
   A 0 USD run of both arms on the study route with local Qwen and the mock, through the independent oracle, shows
   whether Q = 1 is reachable at all and whether the oracle fails closed only where it should. It cannot measure the
   paid model's rate, so the paid pilot still needs b82's sign-free pooled band (for example 2-14 of 16).
2. **Money (Part 7).** The F16 cost is U. At b47 mid prices the guaranteed rule gives no fundable C and the pilot cannot
   be both funded and informative. The 0 USD phase gives token counts per request and per song on the real route,
   which, priced, give F, w and a credible W_song. Without them neither n_G nor C_p can be set honestly.
3. **Value if it passes.** At n 100-120 and D 0.30, a 0.15 difference is shown with about 0.8-0.9 probability and a
   null leaves a half-width near 0.10. That is a worthwhile first controlled estimate, as 13.R5 says. At n 60 it is a
   large-effect probe only.

**Go condition for spending (I):** after the 0 USD phase, (a) priced pre-pilot costs give n_G >= 100 at a C that the
pre-pilot songs rarely reach, (b) both arms reach Q = 1 on development briefs, (c) the reservation-before-request stop,
uncached-equivalent counter and held-reservation accounting are implemented and tested on planted logs. If (a) gives only
60-90, the owner decides explicitly whether a coarse large-effect estimate is worth 400 USD; research's recommendation
would then be to hold the money (13.R5 §6 last paragraph).

---

## Summary for 13.R6 (I)

- Billed, booked (code, cache rates, reservation-replaced) and booked uncached-equivalent (design only, not in code) are
  three different numbers; the route enforces "reservation before request" at user prices.
- Guaranteed n needs C <= 1.50 for 100 pairs and C <= 1.25 for 120; at b47 mid prices that caps most T songs, so 100-120
  pairs fit only at roughly one third of those prices.
- Pilot: 8 accounted statuses per arm fit 40 USD only at C_p 2.00-2.50 per attempt; W-per-song is unfundable.
- Statistics: goldens reproduced; normal approximation within 0.004 of method 10; 60 -> 100 is the big gain; plan on
  D 0.30-0.40.
- 0 USD feasibility first, then the paid pilot with a pooled-Q band, then 400 USD only at n_G >= 100 or an explicit owner
  choice.
