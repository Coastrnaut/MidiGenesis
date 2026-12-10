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
| **2. Independent scientific + manuscript review** | Accept; **counter:** REV-17 and b74/b82 are internal blind red teams, not external peer review (R5 §2 agrees); "independent" here means a reviewer not anchored on the author note, with every finding dispositioned (fixed / deferred with id / rejected with reason). | research lead writes and signs the scientific verdict on a named research/paper SHA; PM gives a separate verdict; owner signs X06 (b80 E16) | `docs/lab/paper/manuscript.md`, `technical-report.md`, `reviews.md` (REV-17 rerun, XC-25), claim matrix rows (T4; assertion outline byte-identical) | A-J slots and Table 11 filled from verified files only (XC-20..23); method-8 labels kept with method-10 corrections beside them (REG open 9, MG-1129); every b74/b82/REV finding has a disposition; 0 open blocker or major | Block 5 fills; REV-17 on filled text; b74 2 blockers + 15 majors on b70 still to disposition | T6 release; MG-1129 for the oracle labels | no | **yes** | yes | no |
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
