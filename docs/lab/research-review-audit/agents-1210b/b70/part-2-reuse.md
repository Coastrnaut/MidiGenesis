# B70 part 2: reuse classification of every RC1, supplement, MIDI-lane and post-RC1 line under the A-D dispositions

Doc-only research agent, 2026-12-10, written 12:08-12:45 EST (plain `date`). Draft for the research lead. It refreshes
the reuse classification of `agents-1210b/b40-reuse-and-crosswalk.md` §1-§5. b40's crosswalk (§6, L01-L53) is not
repeated; lesson ids below point into it.

Nothing was built, run, sent, spent or committed, and no existing file was edited. No holdout path was opened, listed
or searched.

**Outcome-blind.** This note states no RC1 registered-entry outcome, adherence value, estimate, interval, rank or
verdict. No `result`/`result_outcome` field, result.json, result.md or analysis output was read for it. Rulings that
hold results (§29, §36 item 3, §55) are cited by number only; §55 was not read. Post-RC1 exploratory lines (T1, T1b,
T2, RR, O) are described by process facts and rulings numbers only. No row is classed by whether its result is
favourable: every class below rests on design, process, provenance and measurement facts that exist whatever the
result is.

## 0. Sources

- **DEF** = the A-D disposition definitions in `docs/lab/engineering/steer.md`, section "13.R3 ChatGPT", §2
  ("Assessment and transition from exploratory study to peer-reviewed research"), at `origin/round8/integ` c75cc899b,
  lines 724-729, with the four assessment dimensions in the paragraph above the table (line 722) and the closeout
  sequence (lines 714-720). origin/main's steer.md (711 lines) does not yet hold section 13; the section was found on round8/integ.
  b29 §1 records research's acceptance of the A-D classification; the 13.R3 task R19-09 (steer.md line 811) asks for
  "one row per entry; four validity dimensions with evidence; counts by disposition and unknown; no made-up useful
  percentage".
- **RUL** = `rulings-2026-12-10.md` §1-§54 and §56-§64 (§55 skipped) @ bf62f47d6; the b84 revision adds §69-§71 @
  531a64398 (E44, silent fallback). **REG** = `rc1-disclosure-register.md` @ 77abdce13 (§1.2
  caveat codes, §3.1-§3.3 counts and direction answers, addenda items 7-54, "Still open" list).
- **b33** E31 notes and exits (@ f018dd0a5); **b38** E31 paper impact (@ 9cc1ed6d4); **b46** limitations draft (30
  items, @ d4f159ca3); **b40** (@ 812556feb) the earlier
  A-D (design-reuse) classes and crosswalk L01-L53; **b49** T6 status snapshot (11:49 EST, process fields only, @
  3aee0fd16); **b80** merged T6/X06 checklist (@ dba6bbd4c, E44 and offline status only); **b81** MG-1141 acceptance (@
  375d33afd).
- **REGTXT** = `docs/lab/round6/experiments-r6.md`, read for each entry's title, evidence weight, primary-metric name
  and registered units only (no results exist there), @ 1af4e2482.
- **s2** = `steer13/s2-midi-lane.md` (M-batch attempt counts); **T1B** = `t1b-protocol.md`; **MLP** =
  `midi-lane-studies-protocol.md` (T1, T2 design); **RRP** = `rr-replication-protocol.md` (via RUL §22, §52, §58). These
  four are read as at research/paper bf62f47d6, the tree this part was written from.

## 1. The definitions, and how b40's classes map to them

The owner-steering definitions (DEF, verbatim column headings, wording shortened):

| Disposition | What belongs here | How it may be reused |
|---|---|---|
| **A** credible exploratory quantitative result | Valid eligible analysis, complete accounting, exact provenance, defensible measure. Nulls count equally. | Cited as exploratory prior evidence or context in a future paper, if publication is later approved. Never added to new primary data. |
| **B** technical or methods result | Deterministic replay, guard falsification, route-limit failures, budget or plan failure, mock or interop, measurement test. | System and methods description, new requirements, acceptance tests, protocol feasibility. Not musical superiority. |
| **C** uncertain but instructive | Confounded settings, incomplete pairs, unreliable metric, corrected or changed route. | Explicit limitation and a next-study design hypothesis. No effect claim beyond permitted scope. |
| **D** not usable for an effect | Not run or not estimable, unresolved identity or measurement, missing denominator. | Report the disposition and a prevention requirement. Never estimate an absent effect. |

**Mapping from b40 (assumption made explicit).** b40's A-D were a *design-reuse* scale (A reusable as is, B reusable
with a named fix, C redesign, D drop). DEF's A-D is an *evidence-disposition* scale. The two axes are not the same,
so b40's letters are not carried over. They are kept in a column (b40) for traceability. Typical correspondences,
not rules: b40 A on a check, census or by-construction entry becomes DEF B; b40 A or B on a contrast becomes DEF A
when the measure has no rated-"Yes" caveat; b40 C (redesign) becomes DEF D where the primary is not estimable; b40's
B "fix needed" stays a follow-up, not a class.

**Classification rules used here** (fixed before any row was written):
1. D when the registered primary was not run or is not estimable on the build (process fact), or identity or the
   denominator is unresolved.
2. B when the entry's evidence weight is `check` or `by_construction`, or its primary measures the system, a guard or
   an instrument (replay, fault grid, fuzz, refusal, egress, round trip, recovery, timing, detector or checker
   calibration, metric behaviour). DEF lists "measurement test" under B.
3. A when the entry is a `contrast`, `census` or `reanalysis` with a musical, adherence or model-behaviour estimand,
   and no caveat in REG is rated "Yes" for its primary.
4. C when rule 3 applies but REG rates a caveat "Yes" on the primary, or the arms are confounded or incomplete by
   design or by process (bundled settings, order confounded with a factor, seed-incomplete arms, a corrected or
   changed route, a run stopped short of its planned rows).
5. A row is **final** only when no later event can change its class (rule 1 facts, a closed line, a confound fixed by
   process). Every other row is **(prov.)**: its class is the one the row takes if the entry completes as registered
   and passes research's post-run checks (XC-09, T6). A failed run moves a provisional row to D. Provisional rows are
   counted only as a number awaiting T6, never as a share.

**Dimension codes** (DEF's four dimensions, with methodological and measurement validity split as the brief asks):
P pass, Pa partial, F fail, U unknown. Columns: **Prov** traceable identity and denominator; **Meth** methodological
validity; **Meas** measurement validity; **Rep** reproduction status; **Rel** relevance to the next question (the 400
USD prospective full-song tools comparison, the part 4 design). U is the honest value for any run that has not ended.

Reproduction status for every RC1 offline entry is the same and is not repeated per row: no exact recomputation or
cross-platform leg has run yet; the order is Windows, then WSL, then macOS, after T6 (rev13-reproduction-plan.md;
DEF closeout step 2). "Rep" therefore shows U unless a row says otherwise.

## 2. RC1 offline entries (42 registered)

Denominators are process counts only. **Intended** = registered units (REGTXT). **Attempted** = run attempts in the
operator records (b49; RUL §5, §19, §38). "r2" is the offline driver's second-pass folder. Queued = no attempt yet.

### 2.1 Status, denominators and dimensions

| Entry | Weight | Run status (process, b49 11:49 EST) | Intended (registered units) | Attempted | Prov | Meth | Meas | Rep | Rel |
|---|---|---|---|---|---|---|---|---|---|
| E01 | check | queued | engine fixtures + 24 songs x 3 seeds, 3 configurations | 0 | U | P | P | U (is itself a determinism census) | low |
| E02 | contrast | ran, complete (r2, untracked at snapshot) | n = 24 briefs, paired full vs flat, 5 seeds | 1 (r2) | P (manifest) | Pa (K-EXP, K-COR) | Pa (KEY secondary; EVAL) | U | high (plan ablation) |
| E03 | contrast | ran, complete | n = 24 songs, 11 levels x 3 seeds per parameter | 2 (attempt 1 wrong_build) | P (b20 integrity PASS) | P | Pa (EVAL; one "Unknown") | U | medium |
| E04 | contrast | queued; condition (d) lifted (RUL §19) | n = 24 songs; 672 planted positives | 1 (wrong_build) | Pa (source c not_estimable: corpus absent) | Pa | Pa (EVAL) | U | medium (detector feeds E31/E32) |
| E05 | contrast | queued | 600 invalid items (900 total) | 0 | U | P | Pa (EVAL) | U | medium (validator in the route) |
| E06 | contrast | queued, quiet window | n = 300 adjacent pairs | 0 | U | P | P | U | low |
| E07 | check | queued | census: fixtures + songs + accepted plans | 0 | U | P | Pa (FMT; EVAL; K-COR) | U | medium (SMF export of songs) |
| E08 | contrast | ran, complete | n = 1000 kills | 2 (attempt 1 wrong_build) | P (b20 integrity PASS) | P | P | U | low |
| E09 | check | queued | 24 briefs x 20 seeds | 0 | U | P | Pa (CF, GAME, DEF, MAP, NOPORT, CONF) | U | high (seed variance for planning) |
| E10 | contrast | queued | n = 24 songs x 3 seeds per arm | 0 | U | P | **F risk** (KEY rated "Yes"; DEF, MAP "Unknown") | U | high (metric gaming) |
| E11 | census | queued | n = 48 pools of 32 | 0 | U | Pa (pools from one plan, weight census) | Pa (KEY, CF, GAME) | U | medium |
| E13 | census | queued | all recorded calls in the source census | 0 | U | Pa (K-EXP: census known before analysis) | P | U | high (token-cap stops, L11-L13) |
| E14 | check | queued | 21 cells (+10 repeats each) | 0 | U | P | P | U | medium (fault states) |
| E15 | check | 3 failed attempts; attempt 4 last in the quiet window | 24 briefs, full offline flow | 3 | Pa (attempts 1-2 refused, 3 timed out) | P | Pa (rated "Yes": can miss, never invent, a connection) | U | low |
| E17 | contrast | ran, complete (r2, untracked at snapshot) | n = 24 songs x 5 seeds | 2 (attempt 1 wrong_build) | P (manifest) | Pa (K-EXP) | Pa (KEY, KEY1, HCPAC "Unknown") | U | medium |
| E26 | check | queued, last | census of every bundle file | 0 | U | P | P | U (is itself a rerun-identity check) | low |
| E29 | contrast | queued, quiet window | n = 24 briefs x 5 seeds per arm | 0 | U | Pa (K-RUN, K-EXP) | Pa (KEY, CFIT "Unknown") | U | high (loop vs best-of-N at matched compute) |
| E31 | contrast | ran, complete; primary has no source on the build (RUL §42) | n = 24 album briefs x 3 seeds x 6 tracks per arm | 1 (r2) | P (manifest; 3,115 files) | **F** (B = C by construction, material deviation; briefs share 5 of 6 songs) | **F** (`album links` absent; A's order secondary no source; `meanOr0` false zero, RUL §46, §49) | U | medium (album design input only) |
| E32 | contrast | recorded not_run, analysis_error (frozen build) | 2-fold cross-fit, 24 songs | 1 (r2) | P (manifest; bundle split) | P (registered rule) | **F on frozen build** (writer refused a non-finite value, RUL §25) | n/a (see §4, E32 lines) | medium (duplicate guard) |
| E34 | by_construction | queued | 240 planted + 240 benign per mock arm | 0 | U | P | P | U | medium (tool-safety basis for T arm) |
| E35 | by_construction | queued | every audited tool x 200 inputs x 2 paths | 0 | U | P | P | U | high (read-only tool schemas) |
| E36 | by_construction | queued | up to 200 (role, script) cases + benign | 0 | U | P | P | U | high (propose-only, subsets, limits) |
| E39 | census | queued, after its primaries | up to 216 specifications per primary | 0 | U | Pa (only part of the primaries representable in M-2, FZ-12) | P | U | low |
| E41 | check | queued, quiet window | 24 songs x 3 seeds x relations + 1,000 generated cases | 0 | U | P | Pa (ACC-REL declared wrong before the run; REL "Unknown") | U | medium (metric invariances) |
| E42 | check | ran, complete (r2, untracked at snapshot) | 240 brief-paraphrase pairs | 1 (r2) | P (manifest) | P | P | U | medium (offline parser, P arm) |
| E43 | contrast | not_run, sealed (OD-R8-1; registered disposition) | n = 12 songs (registered) | 0 | P (disposition recorded) | n/a | n/a | n/a | medium (construct sensitivity; kept under OD-R8-15) |
| E44 | census | recorded not_run, analysis_error (runner exit 7; `entry analyze` hit the 900 s bound under load, RUL §69) | 24 song clusters | 1 (r2) | P (process record) | P | Pa (DEF, MEL2 "Unknown") | n/a (see §4, E44 line 2) | medium |
| E46 | census | queued, quiet window | 35 cells x 7 stages x 30 iterations | 0 | U | P | Pa (K-QW load) | U | low |
| E47 | contrast | queued | n = 24 songs, 288 planted pairs | 0 | U | Pa (two registered pairs exposed by a product test, MAT row 31) | P | U | medium (critique recall) |
| E48 | check | queued | 600 labelled statements | 0 | U | P | Pa (EVAL) | U | medium |
| E49 | check | queued, quiet window | 80,000 cases | 0 | U | P | P | U | low |
| E50 | contrast | queued | about 1,000 items x 4 arms | 0 | U | P | P | U | high (repair turns, N = 3 budget) |
| E51 | check | queued | >= 200 + 200 per rule, 10 rules | 0 | U | Pa (reference-limit disagreement disclosed) | Pa (EVAL) | U | medium |
| E52 | contrast | recorded not_run, method_not_validated (exit 7) | 4,320 passages + 720 contradiction cases | 1 (r2) | P (manifest; bundle split in two) | **F for its data** (fewer clusters than the method's validated minimum, RUL §38) | Pa (KEY, KEY3) | n/a | high (key verdict feeds 8 primaries) |
| E56 | reanalysis | queued | n = 30 prompts per provider | 0 | U | **Pa/F** (tools arm at seed 7 only; tools offered, not used) | Pa (KEY, R7F "Unknown") | U | high (direct vs tools, seen data) |
| E57 | reanalysis | queued | n = 30 prompts per provider at seed 2026 | 0 | U | Pa (SEED7, TOOLS, MODE) | Pa (KEY, KEY3 "Unknown") | U | high |
| E58 | reanalysis | queued | all accepted recorded plans (X8 count) | 0 | U | Pa (K-EXP, K-COR) | P | U | medium (recompile drift) |
| E59 | contrast | queued | 24 songs vs 216 controls | 0 | U | P | **F risk** (CW-SMF, CW-LOOP, DEF rated "Yes") | U | high (trivial controls for the metrics) |
| E60 | by_construction | queued | 120 planted cases | 0 | U | P | P | U | low |
| E63 | contrast | not_run, sealed (OD-R8-1; registered disposition) | n = 40 vs 30 (registered) | 0 | P (disposition recorded) | n/a (`tost_paired` waits for exact HL, RUL §21) | n/a | n/a | medium (kept under OD-R8-15) |
| E64 | check | queued | 24 songs x 10 conditions | 0 | U | P | Pa (DEF, FMT "Unknown") | U | medium |
| E65 | check | queued | 23 presets x 24 briefs | 0 | U | P | Pa (EVAL) | U | low |

"F risk" means REG rates a caveat "Yes" before the run: the caveat can move the primary's sign or verdict (REG §3.3).
It is a measurement-validity finding about the instrument, not about any result.

### 2.2 Disposition, uses, limits and follow-up

Pub = publication value (as DEF's reuse column allows: "prior" = exploratory prior evidence or context; "methods" =
system or methods description; "limit" = limitation and design hypothesis only; "none"). Eng = engineering value
(b40 lesson ids or MG ids).

| Entry | Disposition | b40 | Pub | Eng | Limits (REG codes; b46 items) | Follow-up |
|---|---|---|---|---|---|---|
| E01 | B (prov.) | A (prov.) | methods (determinism scope) | determinism scope for C20 | X2 one toolchain, one machine; arm 3 excludes portable_math | Cross-platform legs after T6 |
| E02 | A (prov.) | A (prov.) | prior | plan-ablation design input (P vs P+ side table only) | K-EXP, K-COR (regenerated corpus); EVAL | XC-09 check; slot fill after T6 |
| E03 | A (prov.) | A | prior | parameter adherence of the engines | EVAL; one "Unknown" caveat | XC-09 check |
| E04 | B (prov.) | B (prov.) | methods (detector recall) | L44 corpus source; PB-44 | source c not_estimable (corpus absent, RUL §19) | Name the corpus source (PB-44, unallocated) |
| E05 | B (prov.) | A (prov.) | methods | validator false-pass rate for the route | EVAL | none beyond run |
| E06 | A (prov.) | A (prov.) | prior | lock and scope contract | K-RUN load; quiet window | Quiet window; not_run if it fails (RUL §37) |
| E07 | B (prov.) | A (prov.) | methods | SMF export loss for song keeping | FMT; K-NR part | none beyond run |
| E08 | B (prov.) | A | methods (fault injection) | durability evidence | kill moments are design timeouts (b20) | XC-09 check |
| E09 | B (prov.) | A (prov.) | methods (metric variance) | seed variance for sample-size planning | CF composite; GAME; DEF | Name C_F in every report (REG top caveat 3) |
| E10 | C (prov.) | A (prov.) | limit | metric gaming lesson | KEY rated "Yes" (a spurious key pass can hide an adherence fall) | Independent key check before any reuse (L29 group; not covered by MG-1129, which is the Newcombe fix) |
| E11 | A (prov.) | B (prov.) | prior (descriptive) | ranker choice | pools are seeds of one plan (weight census); CF, GAME | Pools from independent plans for any reuse |
| E13 | B (prov.) | B (prov.) | methods (token-cap stop census) | L11-L13, MG-1128 | K-EXP census known before analysis; K-COR; SEED7 | none beyond run |
| E14 | B (prov.) | A (prov.) | methods (mock fault grid) | provider fault states | mock only; no real transport | none beyond run |
| E15 | B (prov.) | B (prov.) | methods (egress canary) | L49, L50; SWEEP item 2 | can only miss a connection (one-way bound); 3 failed attempts disclosed | Attempt 4 last in the quiet window; not_run if it fails |
| E17 | A (prov.) | A (prov.) | prior | seam lesson for section joins | KEY1, HCPAC; K-EXP | XC-09 check |
| E26 | B (prov.) | B (prov.) | methods (rerun identity) | L45 bundle split | bundles > 100 MB need a split route | PB-18 split route (unallocated) |
| E29 | A (prov.) | A (prov.) | prior | loop vs one-shot at matched compute | KEY, CFIT "Unknown"; K-RUN; quiet window | Quiet window |
| **E31** | **D (final)** | C | limit; C18 "not evaluated in RC1" (b38 §3; RUL §46, §53 K5) | L38-L41; two Round 8 ids (product `auto log`, new E31 entry, RUL §49); `meanOr0` fix | material deviation (B = C by construction); briefs not independent; primary without source; false zeros reported as "no source" | New album design (b40 C); never report the B vs C number |
| **E32** | **D (final, frozen line)** | B | registered record only; see §4 for the separate lines | L28 writer fix c268946b9; MG-1111 | analysis_error on frozen build | Lines 2-3 in §4 |
| E34 | B (prov.) | A (prov.) | methods (containment by construction) | tool-safety basis | constructed corpus, scripted mock | none beyond run |
| E35 | B (prov.) | A (prov.) | methods | schema rejection for read-only tools | sample from a declared generator | none beyond run |
| E36 | B (prov.) | A (prov.) | methods | propose-only and subset enforcement | census of declared cases | none beyond run |
| E39 | C (prov.) | B (prov.) | limit | robustness method reusable | only part of the primaries representable (FZ-12) | Representability in the multiverse spec (unallocated) |
| E41 | B (prov.) | A (prov.) | methods (metamorphic census) | relation declarations | ACC-REL declared wrong before run; REL; quiet window | Correct the velocity relation before reuse |
| E42 | B (prov.) | A (prov.) | methods (parser robustness) | offline parser for P arm | brief cluster bootstrap scope | XC-09 check |
| **E43** | **D (final)** | A | none in RC1 | design kept (OD-R8-15 "keep") | not run (registered disposition) | Reuse only under OD-R8-15 conditions |
| **E44** | **D (final)** | A (prov.) | registered record only; see §4 for the analysis-only rerun | metric selection | not_run of record (operational timeout under contention, not a property of the method, §69); DEF, MEL2 "Unknown"; K-COR | E44-r2-analysis beside the not_run, never in its place (§69, §71) |
| E46 | B (prov.) | A (prov.) | methods (timing) | performance scaling | one host; load (quiet window) | Quiet window |
| E47 | B (prov.) | B (prov.) | methods (critique recall on planted faults) | L42 | two registered pairs exposed before the run | Fresh pairs for any reuse |
| E48 | B (prov.) | A (prov.) | methods | checker validity | EVAL | none beyond run |
| E49 | B (prov.) | A (prov.) | methods (fuzz census) | grammar robustness | K-QW timeouts; seed guard | Quiet window |
| E50 | A (prov.) | A (prov.) | prior | repair-turn budget (N = 3) | item population is the declared seeding procedure | none beyond run |
| E51 | B (prov.) | B (prov.) | methods | theory-checker limits | reference-limit disagreement | Agreed limits (unallocated) |
| **E52** | **D (final)** | C | limit; design finding "under-clustered for its method" (RUL §38) | L29 (no general minimum-n check) | registered guard stopped it; no re-analysis in RC1 | Redesigned entry with enough clusters (post-run backlog) |
| E56 | C (prov.) | B (prov.) | limit | direct vs tools prior for v2 sizing (descriptive only) | SEED7 (tools arm seed 7 only: incomplete pairs); TOOLS (offered, not used); K-EXP | Description only, limits stated |
| E57 | C (prov.) | B (prov.) | limit | parser-only route baseline | SEED7, TOOLS, MODE; KEY3 | as E56 |
| E58 | B (prov.) | B (prov.) | methods (recompile drift census) | provenance and drift lesson | K-EXP, K-COR | none beyond run |
| E59 | C (prov.) | A (prov.) | limit | metric controls; composite meaning differs by route | CW-SMF, CW-LOOP, DEF rated "Yes" | Composite redesign before any reuse |
| E60 | B (prov.) | A (prov.) | methods (stale-base refusal) | edit contract | documented property, census | none beyond run |
| **E63** | **D (final)** | B | none in RC1 | `tost_paired` exact HL (PB-39) | not run (registered disposition) | Reuse only after the HL fix and OD-R8-15 |
| E64 | B (prov.) | A (prov.) | methods (null control) | metric null invariance | DEF, FMT "Unknown" | none beyond run |
| E65 | B (prov.) | A (prov.) | methods (preset invariant) | preset routing | EVAL | none beyond run |

## 3. RC1 paid lines (RP-031 and the supplement R-1..R-6)

Process facts only: RUL §2b, §3b, §4, §20.1-§20.7, §23, §24; b49 §2.1. No adherence value, ITT or per-protocol number
is stated. Intended denominators are cells as registered; attempted = cells dispatched per the end checks.

| Line | Run status | Intended | Attempted (process) | Prov | Meth | Meas | Rep | Rel | Disposition | b40 | Pub / Eng | Limits / follow-up |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| RP-031 stage 1 | ended 12-09 | arms A-D on the tuning prompts | per stage-1 logs | Pa (two held reservations not traceable to a request, RUL §24) | P | P | U | high | B (prov.) | B | methods; L19 (PB-36 reservation journal) | Held reservations disclosed; journal is backlog |
| RP-031 stage 2 | recorded PASS (block end 22:18:02 EST 12-09) | P001-P030 x arms A, B, C, D (k = 10) | all cells; plan-refused cells 0 under ITT (RUL §20.1, §20.6) | P | Pa (arm C cell rule settled mid-lane, before any adherence value, §20.6) | P | U | high | A (prov.) | B | prior (bench, tuning prompts); L14, L15 | RUL §20.7: per-protocol C vs B not estimable; stated as such, no substitute. MG-1141: truncated roles fell back to offline silently (rc 0); per-song model-written share unknown until the b81 retroactive bound is applied; class stays provisional on it (RUL §70). |
| R-1 (B2-B4) | recorded PASS (T3) | arm B, seeds 2-4 | 2 end-check files, 0 FAIL | P | Pa (tool bound 2 under the registered limit) | P | U | high | B (prov.) | C | methods (route-limit behaviour); L14, MG-1101 | No per-protocol row (§20.7); v2 uses N = 3 with MG-1101 inside N |
| R-2 (A-low, A-high) | recorded PASS (T3) | arm A at two effort levels | 3 end-check files, 0 FAIL | P | **F for the effort contrast** (levels ran after the medium cells: drift confounded with effort) | P | U | medium | C (prov.) | B | limit; L36 | Interleave effort levels (v2 NE6' rotation) |
| R-3 (C3) | recorded PASS (T3) | arm C extra sample, P001-P030 | 30 end-check files, 1 FAIL allowed under amended K07 | P | Pa (three segments after a 39 s false stop; two M1 songs inside the pause, RUL §20.8) | P | U | high | A (prov.) | B | prior; L23 own-PID rule | Disclosed; segments do not change cells. MG-1141: truncated roles fell back to offline silently (rc 0); per-song model-written share unknown until the b81 retroactive bound is applied; class stays provisional on it (RUL §70). |
| R-4 (C-low, C-high) | recorded PASS (T3) | arm C at two effort levels | 60 end-check files, 0 FAIL | P | P (order alternated by brief, S4) | P | U | medium | A (prov.) | B | prior; plan-refusal class (MG-1128) | Per-effort plan refusals are descriptive only (RUL §4). MG-1141: truncated roles fell back to offline silently (rc 0); per-song model-written share unknown until the b81 retroactive bound is applied; class stays provisional on it (RUL §70). |
| R-5 (D2) + D1 rank | recorded PASS (T3); D1 audited PASS | arm D retest draw; 30 offline rank lines | 1 end-check file; 5 rank runs on the same folders | Pa (earlier rank outputs overwritten; final outputs audited, RUL §23) | P | P | U | medium | A (prov.) | B | prior; L25 one folder per attempt | D1 exact command line still open (REG open 2) |
| R-6 (C4) | recorded PASS (T3), clean end | arm C, P001-P015 | 15 end-check files, 0 FAIL; re-hash 46/46 | P | P | P | U | high | A (prov.) | A | prior | Counted in slot A, named apart (RUL §60 U-10). MG-1141: truncated roles fell back to offline silently (rc 0); per-song model-written share unknown until the b81 retroactive bound is applied; class stays provisional on it (RUL §70). |

Spend for the evidence lane reconciles to the wire logs with difference 0.000000 (RUL §20.2); the later share-minus-
ring residue (about 6.40 USD) is "unreconciled, under review" (RUL §62). That residue is a provenance limit for the
cost tables, not for any cell.

**Silent offline fallback (MG-1141; RUL §70 @ 6a715d265; REG item 56).** At 3190b5597 a role reply truncated at
max_tokens is refused (role.cpp:422), the specialist falls back to the offline generator without saying so
(specialist_util.cpp:161-163) and the song still ends rc 0. A song counted as model-written can therefore contain
offline-generated parts, and no field records which. RUL §70 makes this a measurement limit for every paid line that
counts or scores model output (RP-031, R-1..R-6, the MIDI lane, T1/T1b/T2, RR and O); REG item 10 lists 39 truncated
role answers in RC1. No class is changed now (§70 item 3); the A (prov.) classes of the paid lines stay provisional on
the b81 retroactive bound (truncated sends per cell, an upper bound on fallen-back roles), applied at T6.

## 4. Post-RC1 lines, E32 lines and the MIDI lane

All lines here are exploratory and are never pooled with RC1 (RUL §1, §60 U-6). Disposition uses the same rules.

| Line | What it is | Run status (process) | Intended | Attempted (process) | Prov | Meth | Meas | Rep | Rel | Disposition | b40 | Pub / Eng | Limits / follow-up |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| T1 | bench tools vs direct at limit 6, frozen build | done; re-reported under true method 10 (RUL §36, §40 N1) | one bench line, 120 cells (MLP) | one line | P | P (method corrected and disclosed) | P (bench plans, tuning prompts) | U (RR pending) | high | **A (final)** | B | prior, labelled bench, not full songs; MG-1129 | Seen tuning prompts; never used as an established full-song effect (DEF §3 A) |
| T1b | tools@6 vs tools@12 | L1 ended; L2 onward queued (RUL §27, §52, §58) | L1-L6 (60 medium + 30 high pairs, T1B) | L1: 30 cells | Pa (driver pin replaced by a read credit-gate change, RUL §23) | P | P | U | medium | A (prov.) | B | prior; L22 | Cap stop ends the study (T1B); verdict wording RUL §45, §49 addendum |
| T2 | role tokens x role turns, reserve build | **closed at 6 of 24 blocks** (24 of 96 rows; range set at launch; RUL §56) | 96 rows | 24 rows; rows 3-24 rerun as the same cells after a 0-token credit refusal (RUL §31, §32) | Pa (key and folder facts per run partly "unknown", RUL §50) | Pa (driver replaced twice; reduced-cap rule corrected before reading, §41) | Pa (several fields not recorded, §35) | U | medium | **C (final)** | B | limit (incomplete planned rows); L17, L24, MG-1128 | Blocks 7-24 not run (outcome-informed extension refused, §56) |
| RR | replication of T1 (RR-1a, RR-1b, RR-2..RR-5) | GO after item 47 (RUL §58); not started at the sources' time | RR-1: 2 arms x 30 prompts x 2 seeds | 0 sends (gap-test refusal, nothing sent, §52) | P (drivers read, shas pinned) | Pa (split by seed changes order only, §52) | P | n/a (it is the replication leg) | high | A (prov.) | B | prior; MG-1129 | Same briefs, new seed labels: not independent of T1 (DEF R row) |
| O (F vs O) | optimised settings vs frozen, MIDI lane | GO (RUL §61, §63, §64); runs in parallel on key-5 | 40 O songs (80-row order file with O-min) | not in the sources | P (wrapper, driver, order file shas) | **F for isolating a factor** (several settings bundled, §27) | Pa (form guard reports only, §34 O-g) | U | medium | C (prov.) | C | limit; design input (PB-59); the part 4 design has two arms (T vs P+), P vs P+ only as a 0 USD side table | Labelled exploratory; contention with frozen lines disclosed (§64) |
| O-min (T0) | tools-off pilot on development briefs | GO with O | 40 songs | not in the sources | P (binary 65bcd68d7, §39, §47) | Pa (role-turn context can differ between arms, §39) | P | U | high | C (prov.) | B | limit; FS-D hash-matched prompts (L37) | Skipped rows under cap priority are missing, not failures (§61) |
| E32 line 2 | corrected-build re-analysis (deviation item 46) | recorded, verified (RUL §28, §29) | E32-r2's recorded inputs | 1 analysis-only run (+1 rc 5 attempt for missing fixtures, disclosed) | P (3,682 inputs hash-verified; route envelope equal) | P (registered rule, RUL §25) | P | P (byte-identical on finite fixtures, §28) | medium | **C (final)** | B | limit beside the frozen not_run; writer fix c268946b9 | "Corrected or changed route" by definition; never a frozen-build result |
| E32 line 3 | exploratory rerun after MG-1111 | planned (RUL §25 (ii), §29 correction) | as registered | 0 | n/a | n/a | n/a | n/a | medium | not classed (not started) | B | MG-1111; b35 rerun protocol | Dated constants note before the run; labelled exploratory |
| E44 line 2 | analysis-only rerun E44-r2-analysis on the recorded calls (deviation item 49) | approved (owner ~12:13 EST, RUL §69; script GO, §71); not run at b80's check; runs at the driver's E13 boundary with builds held (§71 addendum) | E44-r2's recorded calls | 0 | n/a | n/a | n/a | n/a | medium | not classed (not started) | - | frozen 3190b5597 mg_evidence, identical command and 900 s bound | Reported beside the frozen not_run, never in its place; a second timeout is reported as is (§69) |
| M0-M4 (F) | frozen-build MIDI production | ended (s2 table) | 136 attempts across M0, M1+M1c, M2, M3, M4 | 136 (2 + 30 + 24 + 40 + 40) | P (run logs, out-repo backup) | n/a (production, no contrast) | P (attempt status codes) | U | high (failure classes, cost) | **B (final)** | B | methods (plan-limit and budget failure, W vs actual cost); L11-L13, MG-1128 | Also the F baseline of O (counts reused there, not re-classed) |
| M5a | plan16k first song at the 47.00 bound | stopped; refused at dry run, nothing sent (RUL §27) | 1 song | 1 dry run, 0 sends | P | n/a | n/a | n/a | low | **D (final)** | - | L12 (cap from the pilot, not W) | Superseded by M6a/M6b |
| M6a/M6b (plan16k) | plan limit 16000 on the frozen build | queued after T2 and the RR gap test (RUL §27) | 20 songs (brief 1 + briefs 2-20, seed 8) | not in the sources | P (mw7, mrun7 shas) | P (isolates the plan limit, §27) | P | U | high (MG-1128 limit) | B (prov.) | B | methods; descriptive only, no verdict (§60 U-5) | Never pooled with 8192 batches |

## 5. Counts (completed assessments only)

A row counts here only when its disposition is final (rule 5). Each experiment or line is counted once; E32's
registered entry is counted with the offline entries, and its line 2 with the post-RC1 lines; E44 the same way.

| Group | Rows | Final | A | B | C | D | Provisional (awaiting T6) | Not classed |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| RC1 offline entries | 42 | 6 | 0 | 0 | 0 | 6 | 36 | 0 |
| RC1 paid lines | 8 | 0 | 0 | 0 | 0 | 0 | 8 | 0 |
| Post-RC1, E32 lines 2-3, E44 line 2, MIDI lane | 12 | 5 | 1 | 1 | 2 | 1 | 5 | 2 |
| **All** | **62** | **11** | **1** | **1** | **2** | **7** | **49** | **2** |

Final rows: E31 D, E32 (frozen line) D, E43 D, E44 D (§69), E52 D, E63 D; T1 A, T2 C, E32 line 2 C, M0-M4 B, M5a D.

Every final D rests on a process fact fixed before or independently of any result (registered not_run dispositions,
a primary without a source on the build, a registered method guard, a runner timeout of record, a dry-run refusal). The final A, B and C rows rest
on completeness, design and provenance facts (method corrected and disclosed; production lane ended; a run closed
at its launched range; a corrected route), never on the direction of a result. No percentage of "usable" or
"publishable" work is given (DEF line 722; R19-09).

**Provisional rows by class** (listed so T6 can confirm or move each one; no totals):
- A (prov.): E02, E03, E06, E11, E17, E29, E50; RP-031 stage 2, R-3, R-4, R-5, R-6; T1b, RR.
- B (prov.): E01, E04, E05, E07, E08, E09, E13, E14, E15, E26, E34, E35, E36, E41, E42, E46, E47, E48, E49, E51,
  E58, E60, E64, E65; RP-031 stage 1, R-1; M6a/M6b.
- C (prov.): E10, E39, E56, E57, E59; R-2; O, O-min.
- Unknown-dimension cells: every queued entry has Prov U and Rep U until it runs; every row has Rep U except E32
  line 2 (P) and the rows where reproduction is not applicable.

**Change from b40.** b40 counted 28 A, 28 B, 4 C, 1 D over the rows it held (M5a and E44 line 2 have no b40 class) on its design-reuse scale, with
provisional rows inside the totals. This note counts only the 11 final rows, on DEF's evidence scale. The largest
shift is that most check, census and by-construction entries move from b40 A (reusable as is) to DEF B (technical or
methods result), and the entries whose primary is not estimable or not run (E31, E43, E44, E52, E63) are D here whatever
their design reuse.

## 6. Notes for the research lead

1. **Source of the definitions.** DEF is ChatGPT's 13.R3 text in steer.md on round8/integ, which research accepted in
   b29 §1 and 13.R4. If the owner wants different wording, only §1 of this note changes; the rule set in §1 was
   fixed before the rows.
2. **Rule 2 vs rule 3 on measurement entries.** E04, E05, E47, E48, E51 and E52 measure instruments with planted or
   labelled data. They are classed B ("measurement test"). If the lead prefers A for calibrated detector and checker
   accuracy, five provisional rows move; no final row changes.
3. **T1 as A (final).** Its analysis is complete and re-reported (§36, §40 N1). Its reuse limit is DEF's own: bench
   plans on seen tuning prompts, never a full-song effect. RR does not make it independent.
4. **T2 as C (final)** rests on §56 (24 of 96 planned rows, range set at launch) and on the unrecorded fields of §35.
   Neither depends on the §55 result.
5. **Open process facts that could move provisional rows:** E15 attempt 4; the six quiet-window entries; the E44-r2-analysis
   record (line 2 only; the registered E44 row is final); D1's command line (REG open 2); the 6.40 USD share-ring residue (§62); RR, O and M6 run records; the b81 retroactive truncation bound per paid line (MG-1141, RUL §70).

## 7. Could a separate technical or methods contribution later justify its own paper?

DEF's recommendation stands: one research programme, two study records and papers (RC1 internal, the new
prospective study), and "if an independently reproducible systems/methods contribution later justifies its own
paper, consider that as a separate explicit publication decision; no such decision now". No publication is started
or proposed here. Two candidates could meet that bar later; one could not:

1. **Outcome-blind governance of a paid, multi-key LLM experiment programme** (possible). Material: registration
   before outcome and dated rulings before reading (RUL §34, §35, §41); refused-before-any-token reruns as the same
   cell versus never resending uncertain requests (§31, §32); share-versus-ring cost reconciliation and its gap
   classes (§20.5, §62); guards that held (wrong_build and dirty_tree refusals, E52's method guard, dry-run W
   refusals, §27, §52); disclosed glimpses (§20, §38 §35 note, §53). All of it is B-type and independent of any
   musical result. Preconditions: X06 closeout, the reproduction legs, the open process facts of §6.5 closed, and
   the 6.40 USD residue reconciled or stated.
2. **Construct validity of symbolic-music metrics used as guards** (possible, conditional). Material: REG §3.1 and
   REV-12 (the key verdict passing C major on empty input, defaults scored as values, two different composites,
   gameable members), and the B/C entries built to test them (E09, E10, E41, E44, E59, E64, with E43 not run). It
   needs those entries to complete, an independent recomputation (NOPORT today covers one metric) and, for any
   quality claim, evidence beyond one listener (DEF risk list). Until then it is a limitations section, not a paper.
3. **The Newcombe method 8/10 label** (not a paper). It is a correction with goldens (RUL §36, §38 update, MG-1129),
   at most a short note inside a methods section.

The strongest single contribution remains the prospective controlled comparison of the typed tool-access policy on
real full songs (DEF), for which the rows above are design inputs, not data.
