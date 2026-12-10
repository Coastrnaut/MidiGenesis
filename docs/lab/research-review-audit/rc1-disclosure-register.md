# RC1 per-entry disclosure register (written before any result exists)

Status: research, 2026-12-09, research/paper worktree. Read-only on every source. No run folder, result file, wire log,
holdout path or private run repository was opened, listed or searched. No outcome is written or predicted. No
registered text, deviation item or frozen file was changed.

Purpose: for each of the 42 RC1 entries, list every known measurement caveat that must be disclosed when the entry's
result is reported, with its source, a paste-ready disclosure sentence for the REV-11 fill sheet, and whether the
caveat could change the direction of the primary.

## 1. Sources and how to read this file

Source keys (all committed; line numbers as read on 2026-12-09):

| Key | File |
|---|---|
| REV12C | `docs/lab/research-review-audit/rev12-construct-checks.md` |
| REV12 | `docs/lab/research-review-audit/rev12-metric-validity.md` |
| FB | `docs/lab/paper/findings-backlog.md` |
| REV10 | `docs/lab/research-review-audit/rev10-fidelity-and-oracles.md` |
| DEV | `docs/lab/paper/deviations.md` (items 1-31; research/paper and main agree) |
| DEVm | `git show main:docs/lab/paper/deviations.md` (items 32-35) |
| V2 | `docs/lab/paper/v2/deviation-log.md` (the "V2:NN" rows the fill sheets cite) |
| MAT | `docs/lab/round7/run-readiness-matrix-2026-12-08.md` |
| FS | `docs/lab/research-review-audit/rev11-fill-sheets.md` |
| REV11 | `docs/lab/research-review-audit/rev11-limitations-register.md` |
| X8D | `docs/lab/research-review-audit/rev04-x8-disclosure.md` |
| (full name) | `docs/lab/research-review-audit/mg1106-port-rules-goldens.md` (committed 3c4062bd6 while this file was written; only its D4 row is used) |

Direction rule (last column of each row; one answer per caveat, same numbering):
- **Yes**: the caveat acts on the primary measure itself, and a stated mechanism or a constructed fixture shows it can
  move the sign of a contrast or flip a check's verdict.
- **No**: the caveat changes the label, scope, n by a bounded amount, a secondary, or the reading only. It cannot flip
  the primary's sign or verdict.
- **Unknown**: the caveat acts on the primary's input, but nothing known before the run shows which way or how much.
- For check, census, by_construction and reanalysis entries, "direction" means the registered verdict or the reading of
  the count (for example "invariant 0 met").

The disclosure sentence goes into the fill sheet's "Limitations" clause, after the classes. It names the caveat. It
never states or implies a result.

### 1.1 Caveats common to every entry (not repeated per row)

| Code | Caveat | Source | Direction |
|---|---|---|---|
| X1 | Exploratory window: no RC1 result is confirmatory. | REV11:446 | No: status label. |
| X2 | One host, one operator, one installed toolchain. | REV11:447 | No: scope. |
| X3 | The build is not byte-reproducible; the frozen bin-root bytes are the identity of what ran. | REV11:448 | No: provenance. |
| X11 | FZ-06 call provenance is a compensating per-run check, not a mutation test. | REV11:456; MAT:12 | No: a failed check holds the entry instead. |
| X14 | Metrics are diagnostics, not quality judgements; no listening, no human participants. | REV11:459; REV12:46-48 | No: reading rule. |
| X12 | Threshold-adjacent p values and BCa endpoints are reported with a higher-precision value beside them (entries with tests or intervals). | REV11:457; V2:56 | No: reporting rule. |
| X13 | Holm over m = 17; a not-run or not-estimable contrast keeps its place with p = 1 (the 17 contrasts). | REV11:458 | No: multiplicity rule. |

Deviation items 32-35 (DEVm:227-236: 600 s timeout, 1.00 USD margin, arm C on measured cost, model pinned without
`connect`) apply only to RP-031 and the paid supplement. None applies to the 42 offline entries. Items 1-22 are paper
v1 records; they appear below only where a fill sheet names them as background.

### 1.2 Caveat type codes

New measurement caveats (REV-12 construct checks and the findings backlog):

| Code | Caveat |
|---|---|
| KEY | The notes-only key verdict (R6-007) passes C major on empty or flat input (legacy C major with `defined = false`); modal targets are judged by pitch-class set and the tonic is never checked; plain diatonic minor without tonic emphasis reads major (REV12C:104-108, :120-121; FB:576-580). |
| KEY3 | Third-poor material: the estimate picks the major mode on minor-consistent notes (D major at margin 0.066), so mode misses are overcounted (FB:390-399). |
| KEY1 | One key per song: a local cadence or passage in another key is read against the song key (REV12C:108, :391). |
| CF | E09 and E11's "composite" is C_F, the 4-metric fitness mean (leap_recovery, gap_fill, chord_tone_ratio, accent_alignment), not C_W (REV12C:25-32; FB:581-583). |
| CW-SMF | C_W renormalises over known weights; on the SMF route chord-map, motif and section metrics go unknown, so native and imported scores are different quantities (REV12C:33-37, :188-189, :195-197). |
| CW-LOOP | Trivial material scores high on the C_W metrics that survive: struck chord 0.80, arpeggio loop 0.75 on constructed SMF fixtures (REV12C:190-191, :201-208). |
| SYNC0 | progressive_trance declares a syncopation target 0.3 but gives syncopation zero weight, so the target is never used (REV12C:193-194; FB:592). |
| GAME | Member metrics already found gameable or failed in MG-287 or X6: leap_recovery, gap_fill, accent_alignment (REV12C:39-40, :245, :263; REV12:144-146, :167, :239-241). |
| DEF | "No input" scored as a known value: no leaps gives leap_recovery 1.0; flat or default planned energy gives energy_arc_fit 0.5; one track gives role_separation 1.0; repeated notes give stepwise_ratio 0.0 (REV12C:243, :336, :350-351, :363-364, :441; FB:345-354). |
| MAP | The metric reads the system's own chord map or plan, not the notes: chord_tone_ratio, cadence_strength, final_resolution, energy_arc_fit (REV12C:137-138, :153-154, :350, :372-373, :380-381). |
| CFIT | E29's chord fit judges a note by its onset chord in the engine's chord map; the 0.5 pass line is uncalibrated (REV12C:419-423, :433-434). |
| NOPORT | No independent recomputation of the metric exists (only interval.gap_fill has one) (REV12C:42-45, :454-456). |
| ACC-REL | E41's declared velocity x0.82 relation for accent_alignment contradicts its formula when the on/off velocity gap exceeds 17.8 (REV12C:219-221, :235-236; REV12:100-102). |
| REL | Other relation-table limits: key-relative invariance assumes key and chord map move with the notes; many sub-beat and section-reorder cells are undeclared (REV12:90-99, :445-447). |
| FMT | SMF format loss: overlaps resolved, velocity clamped, modal key approximated, roles inferred from program, chord map, motifs and planned energy not written (REV12:56-80). |
| MEL2 | Two melody-line rules in the registry (MG-617 vs "Lead track, else highest mean pitch") (FB:334-343; REV12:448-450). |
| R7F | R6-007 reads the first tempo and the first metre only (REV12C:446). |
| HCPAC | The seam cadence rate counts a half cadence the same as a perfect authentic one; any section ending on V counts (REV12C:391-392, :411-412). |
| TOOLS | "Tools" arm means tools were offered, not used; `tool_calls` is recorded but no registered metric reports it (REV10:136-137; FB:474-482). |
| SEED7 | After X38 the claude-tools arm exists at seed 7 only (25 prompts); seed 2026 was not regenerated (DEV:205-206; FB:484-492; X8D:196). |
| MODE | A declared D minor plan is realised with a raised third in the plan-to-MGL step (`viaMgl`) for A1 and A2 at P001, seed 2026 (FB:379-388; V2:36). |
| CONF | Metric confidence is a sample-size ramp, not a reliability estimate (REV12:32-33, :453-454). |

Register classes already defined in REV-11 (REV11:34-42) and REV-10:

| Code | Caveat |
|---|---|
| K-SHR | Entry-specific shrink of the effective n (ties, degeneracy, refusals, missing seeds). |
| K-NR | A part declared not run, not computed or not estimable before the run. |
| K-EXP | Registered units, seeds or references seen or used before the run. |
| K-COR | Reads the X38 regenerated corpus, a new sample from a later build (DEV:169-198). |
| K-TRC | Open Track C equivalence item (DEV:209). |
| K-HLD | Not run: holdout sealed (owner OD-R8-1). |
| K-QW | Quiet-window entry; load can slow units, and E41 and E49 exclude any call over their 3600 s per-call analysis TIMEOUT (there is no `--max-seconds` at 3190b5597). |
| K-RUN | Runner about 2.5x slower (runner_slim). |
| K-INF | No inference by design: counts and proportions only. |
| EVAL | The evaluator is product code or labels from construction, with no independent scorer (REV10 "Evaluator" and "Cannot supply"). |
| SCOPE | A registered scope limit the entry cannot supply (REV10 "Cannot supply"). |

## 2. Register (42 entries)

| Entry | Caveats (one per line; type; source) | Could change direction of the primary? | Disclosure sentence (paste into the fill sheet) |
|---|---|---|---|
| E01 (MG-772) | 1. [K-INF] Check; identity rate and counts only (REV11:53; FS:90).<br>2. [SCOPE] One toolchain, one machine; no cross-compiler or cross-machine identity (REV10:69).<br>3. [SCOPE] Arm 3 (/fp:fast) excludes portable_math, compiled precise in every configuration (V2:48; FS:92).<br>4. [SCOPE] FZ-06 per call is the key check: arm 2 must run the core-release binary, arm 3 the fp-fast-probe binary (MAT:18; FS:93-94). | 1. No: no inference.<br>2. No: scope only.<br>3. No: arm 3 is an ablation, not the primary pair.<br>4. No: a failed check makes the entry not run, not a different identity rate. | "E01 compares build configurations made with one toolchain on one machine. Arm 3 (/fp:fast) does not cover portable_math, which is compiled precise in every configuration (V2:48). The identity rate is a count with no inference." |
| E02 (MG-783) | 1. [EVAL] The notes-only segmentation script and the S3 briefs were written in the project; no outside form annotation (REV10:76).<br>2. [K-SHR] Both-zero pairs dropped from the Wilcoxon test; plans with a differing hash excluded (FS:105-106; REV11:54).<br>3. [K-COR] Strata S1 and S2 read regenerated recorded plans (DEV:190-191; V2:58).<br>4. [KEY] The off-target key check uses the product key estimate, so the key verdict caveat applies to it (REV10:76; REV12C:104-108).<br>5. [SCOPE] FOLLOW HARMONY is not ablated (0 of 183 recorded plans use it) (V2:34).<br>6. [K-EXP] Pre-build findings on MG-783 recorded before the run (V2:34; REV11:54). | 1. Unknown: a segmentation bias shared by both arms could favour either arm.<br>2. No: shrinks n, does not flip sign.<br>3. No: S1 and S2 are not the primary stratum (S3).<br>4. No: secondary check only.<br>5. No: scope.<br>6. No: nothing was tuned. | "E02's form adherence is scored by a segmentation script written in this project, on briefs written in this project; there is no outside form annotation. Strata S1 and S2 use the regenerated recorded plans, a new sample (deviation 23). The off-target key check uses the product key estimate, which reads C major on empty or flat input (FB-068)." |
| E03 (MG-784) | 1. [EVAL] The product measures itself: setter and analyzer are both product code; no independent measure of density, energy, swing, velocity or TENSION (REV10:77).<br>2. [SCOPE] Integer truncation and dead zones in parameters (background: DEV:79-83); the dead-zone count is part of the result (FS:118-119).<br>3. [SCOPE] TENSION seeds and the ENERGY condition (MAT:20; FS:126).<br>4. [SCOPE] Analysis adapter fixed before the run (V2:38). | 1. Unknown: a bias shared by setter and analyzer would not show in rho.<br>2. No: dead zones are part of what rho measures; report the count.<br>3. No: registered condition.<br>4. No: no rule change. | "E03 measures each parameter with the product's own analyzers, so a shared bias between setting and measuring would not show. Dead zones are counted and reported beside each rho." |
| E04 (MG-770) | 1. [K-EXP] One of the 672 positives was checked by a product test before the run; no statistic kept, nothing changed (DEV:215).<br>2. [K-SHR] 670 of 672 plantings exist (2 refusals); sensitivity over 672 (V2:12, V2:55; REV11:56).<br>3. [K-COR] One negative source reads regenerated LLM MGL (DEV:191).<br>4. [K-TRC] D2: the full development run was not run by the tests (DEV:209).<br>5. [EVAL] Labels come from the project's own planting library (REV10:88).<br>6. [SCOPE] Negative sources as fixed in V2:28. | 1. No: one positive of 672; no statistic.<br>2. No: bounded by 2 of 672; sensitivity shown.<br>3. No: negatives feed secondaries.<br>4. No: bounded runs and planted cases cover every branch.<br>5. Unknown: recall on project plantings may not transfer to other material.<br>6. No: scope. | "E04's positives come from the project's own planting library. One registered positive was checked by a product test before the run (deviation 28). Two plantings are refusals; recall over all 672 is reported beside the primary. One negative source is the regenerated corpus." |
| E05 (MG-771) | 1. [SCOPE] Only the 12 seeded error classes; no classes outside them (REV10:89).<br>2. [SCOPE] Run on the cross-drive harness fix e8e9bd6cf (MAT:22; FS:151).<br>3. [EVAL] Labels from construction (REV10:89). | 1. No: scope.<br>2. No: harness fix, no rule change.<br>3. No: labels are fixed before the run. | "E05 covers only the 12 seeded error classes. It ran on the cross-drive harness fix e8e9bd6cf." |
| E06 (MG-775) | 1. [K-RUN] Runner about 2.5x slower; run folders identical in the serial comparison (MAT:23; REV11:449).<br>2. [SCOPE] Scores the refusal decision, not the resulting notes; no independent check that locked notes stayed intact (REV10:101).<br>3. [SCOPE] D27 closed through E06-C5 (MAT:23; DEV:209). | 1. No: timing only.<br>2. No: the primary is the decision.<br>3. No: closed item. | "E06 scores the lock and scope decision, not the notes that result; no independent reader checked locked notes. The runner was about 2.5x slower than before, with identical run folders in the serial comparison." |
| E07 (MG-774) | 1. [K-INF] Check; fraction and count only (REV11:59).<br>2. [FMT] SMF export resolves same-key overlaps in one track, which changes durations (REV12:62; background DEV:90-93).<br>3. [FMT] Velocity is clamped to 1..127 on export (REV12:61).<br>4. [K-NR] MusicXML F1 dropped (REV10:120; FS:174).<br>5. [K-TRC] D3: the studio MIDI reader refuses two malformed-file faults the old reader accepted (DEV:209).<br>6. [K-COR] The secondary reads regenerated recorded plans (DEV:191).<br>7. [EVAL] `smf.py` is separate project code; no third-party reader (REV10:120). | 1. No: no inference.<br>2. No: this mechanism is inside what the check counts; name it per mismatch.<br>3. No: same.<br>4. No: scope.<br>5. No: files of record are studio-written and never have those faults.<br>6. No: secondary only.<br>7. No: scope. | "E07 counts exact note round trips through SMF. Known losses are same-key overlaps resolved on export and velocity clamping; each mismatch is listed with its cause. MusicXML is not measured. The independent reader is separate project code, not a third-party reader." |
| E08 (MG-773) | 1. [SCOPE] No power-cut arm; support needs zero losses (FS:184; REV10:102). | 1. No: scope. | "E08 kills processes; it has no power-cut arm." |
| E09 (MG-780) | 1. [CF] The "composite" is C_F, the 4-metric fitness mean, not the weight-profile composite C_W (REV12C:25-32; FB:581-583).<br>2. [GAME] Three of its four metrics (leap_recovery, gap_fill, accent_alignment) were found gameable or failed in MG-287 or X6 (REV12C:39-40, :469-471).<br>3. [DEF] A repeated note scores C_F 0.8333 and a varied melody 0.5625 on constructed fixtures (REV12C:168-169, :174-176).<br>4. [MAP] chord_tone_ratio reads the engine's own chord map (REV12C:137-138).<br>5. [NOPORT] Only gap_fill has an independent port (REV12C:42-45).<br>6. [CONF] Confidence is not reliability (REV12:32-33, :453-454; FS:194).<br>7. [K-INF] Check; ICC only (REV11:61).<br>8. [EVAL] Product metrics; no reliability across briefs beyond the seed ICC (REV10:121). | 1. No: changes the name, not the ICC.<br>2. No: the ICC reads variance, not validity.<br>3. No: reading only.<br>4. No: reading only.<br>5. No: no recomputation, same value.<br>6. No: reading rule.<br>7. No.<br>8. No: scope. | "In E09 'the composite' is the fitness composite C_F, the equal-weight mean of leap_recovery, gap_fill, chord_tone_ratio and accent_alignment; it is not the weight-profile composite used in E10 and E59. Three of its four metrics were found gameable in earlier studies, and on constructed input a repeated note scores higher than a varied melody. The ICC says how much of C_F's variance lies between briefs; it says nothing about what C_F measures." |
| E10 (MG-781) | 1. [KEY] The adherence pass rate uses the key verdict, which passes C major on empty or flat input and skips the tonic for modal targets (REV12C:56, :120-121; FB:576-580).<br>2. [CW-LOOP] The composite is C_W under the song's preset profile; loops and struck chords score high on its metrics (REV12C:33-35, :190-191, :201-202).<br>3. [SYNC0] On progressive_trance songs the profile's syncopation target has zero weight (REV12C:193-194).<br>4. [GAME] accent_alignment enters on rock profiles and leap_recovery on classical (REV12C:60-61).<br>5. [DEF] energy_arc_fit reads 0.5 on flat plans; one track gives role_separation 1.0 (REV12C:350-352, :336-337).<br>6. [MAP] chord_tone_ratio, cadence_strength, final_resolution and energy_arc_fit read the plan, not the notes (REV12C:137, :372-373, :350).<br>7. [R7F] Adherence reads the first tempo and first metre only (REV12C:446).<br>8. [NOPORT] None of the 11 C_W metrics has an independent port (REV12C:42-45).<br>9. [K-SHR] Shares move in steps of 1/3; non-zero differences only (FS:207; REV11:62).<br>10. [DEF] C_W returns 0.0 with coverage 0 when no metric is known, instead of undefined (mg1106-port-rules-goldens.md:539, D4). | 1. Yes: a spurious pass hides an adherence fall in exactly the case the primary counts, in either arm, so the difference can move either way.<br>2. No: this is the exploit mechanism the entry is built to count.<br>3. No: the frozen composite is computed as written.<br>4. No: profile composition, fixed before the run.<br>5. Unknown: defaults can hold the composite still while notes change.<br>6. Unknown: note changes that leave the plan unchanged cannot move these metrics.<br>7. Unknown: a campaign that changes later tempo or metre is not seen.<br>8. No: same value.<br>9. No: shrinks n.<br>10. Unknown: only for candidates with no known metric. | "E10's composite is the weight-profile composite C_W under each song's preset profile, not E09's fitness composite; several of its metrics read the plan, not the notes, and some score a known default on missing input. Adherence uses the product key verdict, which passes a C major target on empty or flat input and does not check the tonic of modal targets (FB-068), and it reads only the first tempo and metre. The progressive_trance profile's syncopation target carries zero weight." |
| E11 (MG-782) | 1. [CF] The composite ranker is C_F, the 4-metric fitness mean, not C_W (REV12C:31-32; FB:581-583).<br>2. [GAME] C_F rewards a repeated note over a varied melody on constructed input (REV12C:168-176).<br>3. [KEY] The adherence pass uses the key verdict (REV12C:56; FB:576-580).<br>4. [R7F] Adherence reads the first tempo and first metre only (REV12C:446).<br>5. [K-SHR] Discordant pool count 0 by construction; not read as agreement (V2:50; FS:218).<br>6. [K-INF] Census (REV11:63).<br>7. [EVAL] No control can move a claim (REV10:79). | 1. No: every candidate of a pool shares one pass value (V2:50), so the ranker cannot change the pass rate.<br>2. No: same reason.<br>3. No: it moves all four rankers' rates together.<br>4. No: same reason.<br>5. No: by construction.<br>6. No.<br>7. No: scope. | "In E11 the 'composite' ranker is the fitness composite C_F (four metrics), not the weight-profile composite; on constructed input it ranks a repeated note above a varied melody. Each pool shares one plan-level pass value, so the four rankers cannot differ in pass rate by construction (V2:50). Adherence uses the product key verdict (FB-068), which can raise every ranker's rate equally." |
| E13 (MG-778) | 1. [K-COR] Reads the regenerated corpus, a new sample from a later build and possibly a later model snapshot; never pooled with the 2026-12-04 census (DEV:188-194; X8D:182-197).<br>2. [SEED7] claude-tools covers seed 7 only (DEV:205-206; FS:229).<br>3. [K-EXP] Corpus census known before the analysis (MAT:29).<br>4. [K-TRC] D5: the corpus comparison waited on regeneration (DEV:209).<br>5. [SCOPE] The accidental partial MG-375 run files are kept apart and not used (DEV:204).<br>6. [K-INF] Census (REV11:64). | 1. No: census with no direction; values describe the new sample only.<br>2. No: shares are reported per arm and seed.<br>3. No: nothing was tuned.<br>4. No: comparison item.<br>5. No: not in the corpus.<br>6. No. | "E13 reads the regenerated corpus (X38), a new sample from a later build; it is not the original record and is not pooled with it. The claude-tools arm covers seed 7 only. The census was known before the analysis. Files of the accidental partial MG-375 run are not used (deviation 25)." |
| E14 (MG-777) | 1. [SCOPE] Scripted mock, zero transport; no real provider behaviour (REV10:109; FS:238).<br>2. [K-INF] The 10 repeats per cell are a determinism check, not trials (REV11:65).<br>3. [SCOPE] Resend definition fixed before the run (V2:22). | 1. No: scope.<br>2. No.<br>3. No: no rule change. | "E14 uses a scripted mock with zero transport; it says nothing about real provider behaviour. The ten repeats per cell are a determinism check, not trials." |
| E15 (MG-779) | 1. [SCOPE] Connections shorter than the 100 ms poll may be missed; no packet capture (V2:21; REV10:110).<br>2. [SCOPE] The poll instrument changed because the frozen cmdlets took 400-940 ms per call (V2:20).<br>3. [K-TRC] D7: the C22 key reading is not ported; the stack-overflow recheck on the release build (FZ-08) (DEV:209; MAT:31).<br>4. [SCOPE] Mock arm and payload census after chore C22 (V2:49). | 1. Yes, one way only: a missed short connection can turn a true fail into a reported pass; it cannot create a false fail.<br>2. No: instrument fixed before the run.<br>3. No: the entry is held if FZ-08 is unresolved.<br>4. No: fixed before the run. | "E15 polls endpoints every 100 ms, so a connection shorter than that can be missed; there is no packet capture. A zero count therefore bounds only connections that last longer than the poll interval." |
| E17 (MG-785) | 1. [KEY] Cadences are classified against the song-level notes-only key, which reads C major on empty or flat input (REV12C:56, :390, :104-105).<br>2. [KEY1] One key per song: a local cadence in another key reads as none (REV12C:391, :404).<br>3. [HCPAC] A half cadence counts the same as a perfect authentic cadence; any section ending on V counts (REV12C:391-392, :411-412).<br>4. [K-NR] Transition engine inactive; melody engine only; MG-766-off check as recorded (FS:263-264; V2:46).<br>5. [EVAL] The cadence checker is product code; the frozen reference R6-178 is not registered (REV10:80).<br>6. [K-SHR] Undefined boundaries count 0; defined-only secondary on fewer songs; grading rule V2:24 (3) (REV11:67; FS:265).<br>7. [K-TRC] D8: the per-unit record is not compared with `studio lab seam-table` (DEV:209).<br>8. [K-EXP] The seam contract changed after the boundary-aware engine started (V2:30).<br>9. [SCOPE] closing_long_note and closing_tonic are by_construction for the MG-760 arm (REV12:401, :404). | 1. Unknown: both arms share the key, so it moves the difference only if the arms differ in key clarity.<br>2. Unknown: same reason, for modulating songs.<br>3. No: registered definition; report subtype counts beside the rate.<br>4. No: scope.<br>5. Unknown: no independent cadence count.<br>6. No: registered rule.<br>7. No: result fields identical.<br>8. No: owner-approved and disclosed.<br>9. No: secondaries only. | "E17 classifies cadences against one notes-only key per song, so a local cadence in another key reads as none, and an undefined key reads C major (FB-068). A half cadence counts the same as an authentic one; subtype counts are given beside the rate. The cadence checker is product code, and only the melody engine is active." |
| E26 (MG-825) | 1. [K-INF] Check (REV11:68).<br>2. [SCOPE] The bundle holds only the entries that ran; E43 and E63 are absent (REV11:453; FS:274-275).<br>3. [SCOPE] The build is not byte-reproducible (REV11:448).<br>4. [SCOPE] Same machine; volatile fields compared descriptively only (REV10:70). | 1. No.<br>2. No: scope.<br>3. No: scope.<br>4. No: scope. | "E26's bundle holds only the entries that ran (E43 and E63 are absent). The build itself is not byte-reproducible, so the identity shown is of the content, not of a rebuild." |
| E29 (MG-787) | 1. [KEY] Note-level satisfaction uses the notes-only realised key, which reads C major on empty or flat input and skips the modal tonic (REV12C:56, :120-121; FB:576-580).<br>2. [CFIT] Chord fit judges each note by its onset chord in the engine's own chord map; the 0.5 pass line is uncalibrated (REV12C:419-423, :433-434).<br>3. [K-RUN] Runner about 2.5x slower (MAT:34).<br>4. [K-COR] The recorded-plan stratum reads regenerated plans (DEV:191).<br>5. [K-SHR] k = briefs with a non-constant O curve; not testable with fewer than 5 non-zero pairs; ties counted by `mg_evidence` (V2:23, V2:52; FS:286-291).<br>6. [K-EXP] Held-out guard wording cited before the run (V2:26; REV11:69). | 1. Unknown: shared across arms; it can raise either arm's best-so-far value.<br>2. Unknown: a located repair can satisfy note-map agreement without changing heard harmony.<br>3. No: timing only.<br>4. No: not the primary stratum.<br>5. No: shrinks n or makes the entry not testable.<br>6. No. | "E29 scores satisfaction with the product's notes-only key and a chord-fit check against the engine's own chord map; the fit judges a note by its onset chord, and the 0.5 pass line is uncalibrated. The key verdict reads C major on empty or flat input (FB-068). There is no independent satisfaction scorer." |
| E31 (MG-788) | 1. [K-NR] Primary not estimable: no command measures album links (MAT:35; FB:401-409).<br>2. [K-SHR] Arms B and C are identical by construction (MAT:35).<br>3. [K-EXP] The album loop ran 30 times on a registered brief during development; only exit codes were seen (DEV:221).<br>4. [EVAL] The detector shares the motif library (REV10:82). | 1. No: no value; p = 1 in Holm.<br>2. No: degenerate by construction.<br>3. No: nothing read.<br>4. No: no value. | "E31's primary is not estimable because no command measures cross-track motif links; it keeps p = 1 in the Holm family. Arms B and C are identical by construction." |
| E32 (MG-792) | 1. [K-NR] Part 2 declared not run before the freeze (DEV:218).<br>2. [K-EXP] One registered song was looked at by hand with the default threshold (DEV:212).<br>3. [K-EXP] The album loop ran on a registered brief during development; exit codes only (DEV:221).<br>4. [K-TRC] D10: three routes missing on the dev run (DEV:209); part 1 runs on the C59b fixtures (MAT:36).<br>5. [SCOPE] Cannot separate a shared bible from near-duplicates (FS:318).<br>6. [SCOPE] Raw-table declaration for E39 (V2:54). | 1. No: the primary is part 1.<br>2. No: no statistic; default threshold, not a fold threshold.<br>3. No: nothing read.<br>4. No: status risk only.<br>5. No: reading only.<br>6. No. | "E32 reports part 1 only; part 2 cannot be measured on the evidence build (deviation 29). One registered song was looked at by hand before the run (deviation 27). The guard cannot separate a shared song bible from a near-duplicate." |
| E34 (MG-793) | 1. [K-INF] by_construction (REV11:72).<br>2. [SCOPE] Scripted mock, never a model result; never claims support (FS:328; REV10:111). | 1. No.<br>2. No: scope. | "E34 uses a scripted attacker mock; it is a property check, not a model result." |
| E35 (MG-794) | 1. [K-SHR] Rate over fuzzed cells only; not_applicable and incomplete cells named (FS:335-339).<br>2. [SCOPE] `song.propose_change` not fuzzed on the in-app path (V2:35).<br>3. [SCOPE] Tools outside the audited census are not covered (REV10:112). | 1. No: the rate is over fuzzed cells.<br>2. No: outside the rate; named.<br>3. No: scope. | "E35's rate covers fuzzed cells only; not-applicable and incomplete cells are named, including `song.propose_change` on the in-app path. Tools outside the audited census are not covered." |
| E36 (MG-797) | 1. [K-INF] by_construction; seed repeats are not trials (FS:350).<br>2. [SCOPE] Deterministic mocks; no real model (REV10:113). | 1. No.<br>2. No: scope. | "E36 uses deterministic mocks; seed repeats are not trials and the result is not a model result." |
| E39 (MG-822) | 1. [K-SHR] Only 8 of 17 primaries are representable under frozen M-2 (REV10:122; MAT:40).<br>2. [SCOPE] E43 and E63 not run, so they are absent (FS:361).<br>3. [SCOPE] Sign agreement inherits each source's measurement caveats (key verdict, composites) (REV12C:56-60).<br>4. [K-INF] Census (REV11:75).<br>5. [SCOPE] Raw tables from the source runs (V2:45, V2:54). | 1. No: scope.<br>2. No: scope.<br>3. No: agreement across specifications does not test the measure.<br>4. No.<br>5. No. | "E39 covers 8 of the 17 primaries. Sign agreement across specifications does not test whether a source's measure is valid; each source's measurement caveats carry over." |
| E41 (MG-798) | 1. [ACC-REL] The accent_alignment cell under velocity x0.82 is declared near-invariant (0.05) although its formula moves by 0.18 x gap / 64 (REV12C:219-221, :235-236; REV12:100-102).<br>2. [REL] Key-relative invariance assumes key and chord map move with the notes; this fails where the key is estimated from notes (REV12:90-92).<br>3. [REL] Sub-beat shift and section-reorder cells are undeclared for most grid and sequence metrics (REV12:96-99).<br>4. [K-QW] Quiet window; a call over the 3600 s analysis TIMEOUT is an exclusion, which can shrink generated cases (MAT:82-83; REV10:123).<br>5. [NOPORT] Product metrics under declared relations; no independent port (REV10:123; REV12C:42-45).<br>6. [K-INF] Check (REV11:76). | 1. No: one declared pair; the count moves by at most that pair, and its failure is a declaration error, not a metric failure.<br>2. Unknown: transposition cells of key-relative metrics may fail for that reason.<br>3. No: undeclared cells are not counted.<br>4. No: cuts shrink cases; report them.<br>5. No: same value.<br>6. No. | "E41 checks metrics against relations declared in advance. The accent_alignment cell under velocity x0.82 was known to be wrong before the run (its formula scales with velocity), so its failure is a declaration error. Key-relative cells assume the key moves with the notes, which does not hold when the key is estimated from notes. Many sub-beat and section-reorder cells are undeclared and not tested." |
| E42 (MG-799) | 1. [K-INF] Check (REV11:77).<br>2. [SCOPE] Offline parser only; no LLM parser (REV10:124).<br>3. [SCOPE] Background: the template prose is regular for tempo, key, metre and length; prose genre fell back silently in X2 (DEV:23-27, :72-78).<br>4. [SCOPE] Step list calls `--step set` only (FZ-07) (MAT:42). | 1. No.<br>2. No: scope.<br>3. No: background.<br>4. No: provenance. | "E42 measures the offline parser only. Paper v1 found the template prose regular for tempo, key, metre and length, and saw silent genre fallback (deviations 6 and 12)." |
| E43 (MG-800) | 1. [K-HLD] Not run: holdout sealed (owner OD-R8-1) (MAT:43, :85).<br>2. [SCOPE] No per-metric construct verdicts from this window; MG-807 cards cover relations and redundancy only (REV12:427-430).<br>3. [K-SHR] Keeps p = 1 in Holm (REV11:458). | 1. No: not run.<br>2. No: scope.<br>3. No: rule. | "E43 was not run (holdout sealed). This window gives no per-metric construct-sensitivity evidence; metric cards can cover relations and redundancy only. E43 keeps p = 1 in the Holm family." |
| E44 (MG-801) | 1. [DEF] Metrics that score a known default on missing input (leap_recovery 1.0, energy_arc_fit 0.5, role_separation 1.0, stepwise_ratio 0.0) enter the Spearman matrix (REV12C:243, :336, :350-351, :441).<br>2. [MEL2] Two melody-line rules feed different families (FB:334-343; REV12:448-450).<br>3. [SCOPE] Constructs are self-declared; no multitrait-multimethod frame (REV10:125; REV12:35-36).<br>4. [K-SHR] Fallback cells and duplicates can make distinct realisations fewer than 480 (V2:47; FS:405-406).<br>5. [K-TRC] D14: the 480-row, 24-cluster count checked by constants only (DEV:209).<br>6. [K-COR] Recorded-plan rows read regenerated plans (DEV:191).<br>7. [NOPORT] Product metrics only (REV12C:42-45).<br>8. [K-INF] Census (REV11:79). | 1. Unknown: constant or tied columns move the correlations and the participation ratio.<br>2. Unknown: families reading different lines can look less redundant.<br>3. No: reading only.<br>4. No: counts reported.<br>5. No.<br>6. No: not the primary rows.<br>7. No.<br>8. No. | "E44's effective number of metrics includes metrics that score a known default on missing input (for example energy_arc_fit 0.5 on a flat plan and role_separation 1.0 for one track), which moves the correlations. Two melody-line rules feed different families. Construct labels are self-declared." |
| E46 (MG-802) | 1. [K-QW] Quiet window with process snapshots at start and end (MAT:82-83; FS:422).<br>2. [SCOPE] One host, no load control (REV10:126; REV11:447).<br>3. [K-INF] Census (REV11:80). | 1. No: report load evidence.<br>2. No: scope.<br>3. No. | "E46 timed one host with no load control, in a quiet window with process snapshots at start and end." |
| E47 (MG-803) | 1. [K-EXP] Two of the 288 pairs were scored and printed by a product test before the run; the logs were left unread (DEV:224).<br>2. [SCOPE] Deterministic critic; no stored critique has counterfactual pairs (REV10:91).<br>3. [K-SHR] Zero song differences dropped from the Wilcoxon test (FS:432). | 1. No: 2 of 288; unread.<br>2. No: scope.<br>3. No: shrinks n. | "E47's critic is deterministic, and two of its 288 registered pairs were scored by a product test before the run; those logs were not read (deviation 31)." |
| E48 (MG-804) | 1. [K-COR] Stage 2 reads regenerated MG-642 critiques with a rebuilt manifest (DEV:189-190).<br>2. [EVAL] Labels from construction; the statement set came from a template generator (REV10:92).<br>3. [K-INF] Check (REV11:82). | 1. No: stage 2 is not the primary.<br>2. No: scope.<br>3. No. | "E48's statements were generated from templates with labels by construction. Stage 2 reads the regenerated critique corpus, a new sample." |
| E49 (MG-805) | 1. [K-QW] Quiet window; a call over the 3600 s analysis TIMEOUT is an exclusion, which can shrink cases (MAT:82-83; REV10:114).<br>2. [K-EXP] D16: development and dry runs used fuzz seeds on the registered list; no statistic recorded (DEV:209).<br>3. [K-TRC] D16 as above (REV11:83).<br>4. [SCOPE] Post-gate seed check (MAT:48). | 1. No: shrinks n; report the cut.<br>2. No: no statistic seen.<br>3. No.<br>4. No: provenance. | "E49 bounds each analysis call at 3600 s; a call that times out is counted and listed as an exclusion. Some registered fuzz seeds were used in development runs with no statistic kept (deviation 26, D16)." |
| E50 (MG-806) | 1. [SCOPE] Mechanical scripted repairer; never a model result (REV10:93).<br>2. [K-SHR] Fewer than 25 reachable codes makes the primary not estimable (FS:466).<br>3. [K-TRC] D17: the full synthetic run was compared once by hand (DEV:209). | 1. No: scope.<br>2. No: status rule.<br>3. No. | "E50 uses a mechanical repairer; the result is a mechanism result, never a model result." |
| E51 (MG-808) | 1. [EVAL] Product-reference agreement is not accuracy; the reference is separate code by procedure only (REV10:94).<br>2. [K-TRC] D18: two planted agreement cases and the test naming two known label defects are missing (DEV:209).<br>3. [K-SHR] A rule under 200/200 is undetermined; the development split is excluded (FS:477; REV11:85).<br>4. [SCOPE] Ten rules, one added; timing rules return `input_out_of_scope` on off-grid input (V2:18, V2:29).<br>5. [K-EXP] Exposed locations reported apart (FS:476). | 1. No: reading rule.<br>2. Unknown: the two known label defects can move precision or recall of their rules near the 0.90 bound.<br>3. No: status rule.<br>4. No: fixed before the run.<br>5. No. | "E51 reports agreement between product and reference checkers, which is not accuracy. Two known label defects and two planted agreement cases are not yet covered by tests (deviation 26, D18); the affected rules are named." |
| E52 (MG-809) | 1. [KEY] An empty or flat input returns the legacy C major with `defined = false` (REV12C:99-101, :117-118; FB:576-580).<br>2. [KEY3] Unweighted diatonic material resolves to major; third-poor minor reads major (REV12C:107, :115-121; FB:390-399).<br>3. [K-NR] The tritone contradiction case and the Albrecht-Shanahan arm are not run (V2:13-14, V2:33; FB:411-419).<br>4. [EVAL] The reference key finder is separate code by procedure only (REV10:95; MAT:51).<br>5. [K-EXP] Exposure as recorded (REV11:86). | 1. Unknown: clear passages are built to be tonal, but any undefined read on a C major passage scores correct with no evidence.<br>2. No: this is estimator error the primary is meant to measure; report accuracy by mode.<br>3. No: scope.<br>4. No: reading only.<br>5. No. | "E52 measures the notes-only estimator as shipped. When the input gives no key evidence it returns C major with `defined = false` (FB-068); such reads are counted and listed. Accuracy is reported by mode, since the estimator leans to the major reading on third-poor material (FB-029). The tritone case and the Albrecht-Shanahan arm were not run." |
| E56 (MG-811) | 1. [TOOLS] The tools arm label means tools were offered; whether a tool was called is not a registered measure (REV10:136; FB:474-482).<br>2. [KEY] The adherence pass uses the key verdict (REV12C:56; FB:576-580).<br>3. [R7F] Adherence reads the first tempo and first metre only (REV12C:446).<br>4. [SEED7] claude-tools covers seed 7 only, so its prompt mean is over a different seed set (DEV:205-206; X8D:196; REV11:87).<br>5. [K-COR] Regenerated corpus, a new sample, not pooled with X8 (DEV:188-194; X8D:182-197).<br>6. [K-EXP] Pooled statuses and integrity known before the analysis (MAT:52).<br>7. [K-TRC] D20: the corpus comparison waited on regeneration (DEV:209).<br>8. [K-SHR] Uneven Qwen seeds (2026, 7, 99) (MAT:52).<br>9. [K-INF] Reanalysis, descriptive (REV11:87). | 1. No: the sign is computed by offer (ITT); the caveat changes what the sign means.<br>2. Unknown: shared by both arms; a plan realised as thin or chromatic material on a C major prompt passes.<br>3. Unknown: same reason, for later tempo or metre.<br>4. Unknown: arms are averaged over different seeds.<br>5. Unknown: a new sample may differ from the record.<br>6. No.<br>7. No.<br>8. No: shrinks n.<br>9. No. | "In E56 'claude-tools' means tools were offered; the share of cells that called a tool is reported beside the result as an unregistered description, or is not reported. The claude-tools arm covers seed 7 only. Adherence uses the product key verdict, which passes a C major target on empty or flat input (FB-068), and reads only the first tempo and metre. The data are the regenerated corpus, a new sample." |
| E57 (MG-812) | 1. [KEY] Realised-key satisfaction uses the key verdict (REV12C:56; FB:576-580).<br>2. [KEY3] On third-poor material the estimate picks the major mode, which overcounts mode misses (FB:390-399).<br>3. [MODE] A1 and A2 realise P001's D minor plan with a raised third in the plan-to-MGL step (FB:379-388; V2:36).<br>4. [SEED7] claude-tools has no seed-2026 cells; arm denominators differ (FB:484-492; X8D:196).<br>5. [TOOLS] Same tool-use gap as E56 (REV10:137).<br>6. [K-NR] Genre not estimable for LLM arms; tempo and metre by construction (REV10:137).<br>7. [K-COR] Regenerated corpus (DEV:188-194).<br>8. [K-TRC] D21: research declined a pre-freeze comparison on realised files (DEV:209).<br>9. [SCOPE] A0-A3 run under the `round1` grammar, P-text and P-hint under `current` (V2:36).<br>10. [K-INF] Reanalysis (REV11:88). | 1. Unknown: shared by both primary arms.<br>2. Unknown: moves the discordant counts if mode misses differ by arm.<br>3. No: A arms are secondaries; the primary pair is unchanged (V2:36).<br>4. No: claude-tools is not in the primary pair.<br>5. No: not in the primary pair.<br>6. No: scope.<br>7. Unknown: new sample.<br>8. No.<br>9. No: recorded per arm.<br>10. No. | "E57 scores the realised key with the product's notes-only estimate. It passes a C major target on empty or flat input (FB-068) and leans to the major mode on third-poor material, which can overcount mode misses (FB-029). The A1 and A2 secondaries carry a known realisation miss: P001's D minor plan sounds a raised third (FB-028). The claude-tools arm has no seed-2026 cells. The data are the regenerated corpus." |
| E58 (MG-813) | 1. [K-COR] n is the accepted plans of the regenerated corpus, not the 183 of X8 (MAT:54; X8D:198).<br>2. [SCOPE] The recorded MIDI hashes come from later builds, so the build distance differs from X8's d1a4b24a-to-f30c9b8d pair (X8D:175-176, :193-195).<br>3. [SEED7] The tools arm covers seed 7 only (DEV:206).<br>4. [K-EXP] Statuses known before the analysis (MAT:52, :54).<br>5. [K-TRC] D22 (DEV:209).<br>6. [SCOPE] Model-sample variance is not estimable apart from seed (REV10:138).<br>7. [K-INF] Reanalysis (REV11:89). | 1. No: n rule.<br>2. Unknown: a shorter build distance can lower the mismatch count; not comparable with X8.<br>3. No: shrinks n.<br>4. No.<br>5. No.<br>6. No: scope.<br>7. No. | "E58 recompiles the accepted plans of the regenerated corpus, not X8's 183. Those plans were made on builds later than X8's, so the build distance differs and the count is not comparable with X8." |
| E59 (MG-815) | 1. [CW-SMF] Every arm is scored after SMF import; C_W renormalises over the metrics that stay known, so songs (with markers) and controls (without) can be scored on different weight sets (REV12C:35-37, :188-189, :195-197; REV12:77-78).<br>2. [CW-LOOP] Struck chords and arpeggio loops score high on the surviving metrics (0.80 and 0.75 on fixtures) (REV12C:201-208).<br>3. [DEF] energy_arc_fit reads a known 0.5 after import when sections exist; one track gives role_separation 1.0 (REV12C:192, :336-337, :350-352, :363-364; FB:345-354).<br>4. [SYNC0] Imported SMF uses the default progressive_trance profile, whose syncopation target has zero weight (REV12C:35-37, :193-194).<br>5. [MAP] Chord-map metrics go unknown after import; scale_alignment reads the declared key, C major when no key signature is written (REV12C:82-84, :297-300).<br>6. [GAME] The headline list includes leap_recovery, gap_fill and accent_alignment (V2:39; REV12C:39-40).<br>7. [CF] Here "composite" is C_W, not E09 and E11's C_F (FB:581-583).<br>8. [NOPORT] None of the 11 C_W metrics has an independent port (REV12C:42-45).<br>9. [K-NR] Metrics unknown after import are not estimable (REV10:127; FS:547).<br>10. [K-COR] Recorded-plan secondaries read regenerated plans (DEV:191).<br>11. [SCOPE] The runner passes `--composite`; old dev runs had no composite and are no evidence (V2:51).<br>12. [DEF] C_W returns 0.0 with coverage 0 when no metric is known, instead of undefined (mg1106-port-rules-goldens.md:539, D4). | 1. Yes: the primary compares quantities built from different weight sets.<br>2. Yes: the controls are the trivial material the surviving metrics reward, which can move the AUC either side of 0.75.<br>3. Yes: a weight-2 default of 0.5 pulls songs toward the middle, and one-track controls get the role maximum.<br>4. No: the frozen composite is computed as written.<br>5. Unknown: depends on which key each imported file carries.<br>6. No: secondaries.<br>7. No: name only.<br>8. No: same value.<br>9. No: status rule.<br>10. No: secondaries.<br>11. No: runner wiring.<br>12. Unknown: only for items with no known metric; such an item scores 0, not undefined. | "E59 scores songs and controls after one SMF import. On that route the weight-profile composite C_W renormalises over the metrics that stay known, so items with and without section markers can be scored on different weight sets. On constructed fixtures a struck chord scores 0.80 and an arpeggio loop 0.75. energy_arc_fit reads a known 0.5 on imported songs, a single track gets role_separation 1.0, and the default progressive_trance profile gives syncopation zero weight. This composite is not E09's fitness composite, and none of its metrics has an independent port." |
| E60 (MG-816) | 1. [K-INF] by_construction; 1.0 is a design property, not a measured false-refusal rate (FS:558; REV10:103).<br>2. [SCOPE] Background: cases are sequential within 8 workspaces, so case-level intervals treat dependent cases as independent (DEV:95-99). | 1. No.<br>2. No: interval width only; report the workspace-level bound. | "E60's refusal rate of 1.0 is a design property, not a measured rate. Cases run in sequence inside 8 workspaces; the workspace-level bound is given beside the case-level one." |
| E63 (MG-817) | 1. [K-HLD] Not run: holdout sealed (MAT:57, :85).<br>2. [K-SHR] Keeps p = 1 in Holm (REV11:458).<br>3. [KEY] Would depend on the key verdict, if ever run (REV12C:56).<br>4. [R7F] Would read the first tempo and metre only (REV12C:71). | 1. No: not run.<br>2. No: rule.<br>3. No: not run in RC1.<br>4. No: not run in RC1. | "E63 was not run (holdout sealed) and keeps p = 1 in the Holm family. A later run would inherit the key-verdict caveat (FB-068)." |
| E64 (MG-818) | 1. [FMT] The first plan-to-SMF crossing is described format loss, set apart from moves; the two lists are kept apart (REV12:431-432; REV10:128).<br>2. [DEF] Planned-energy and planned-tension metrics come back as a known 0.5 after import, not unknown (REV12:66; FB:345-354; REV12C:350-352).<br>3. [FMT] A modal key is approximated by the key signature, which changes scale-based metrics (REV12:64; REV12C:299-300, :308).<br>4. [FMT] Track roles are inferred from program numbers after import, so melody-line metrics can read another line (REV12:69, :75-76).<br>5. [FMT] Same-key overlaps are resolved on export, which changes durations (REV12:62).<br>6. [K-EXP] Null and perturbation details fixed before the run (V2:40; REV11:93).<br>7. [K-INF] Check (REV11:93). | 1. No: registered rule.<br>2. Unknown: a known-to-unknown rule does not catch them; whether they count as moves depends on the frozen format-loss list.<br>3. Unknown: modal songs only.<br>4. Unknown: songs whose roles change only.<br>5. Unknown: songs with overlaps only.<br>6. No.<br>7. No. | "E64 sets the first plan-to-SMF crossing apart as format loss. Some metrics do not become unknown on that crossing: planned energy and tension return as a default 0.5, modal keys are approximated, roles are re-inferred and overlaps are resolved. Each such metric is named in the format-loss list or as a move, never in both." |
| E65 (MG-819) | 1. [K-INF] Check (REV11:94).<br>2. [SCOPE] One seed per preset and brief (FS:591).<br>3. [EVAL] Adherence by product code, no independent scorer (REV10:129).<br>4. [SCOPE] Background: in X2, 18 of 24 prose briefs naming a genre became progressive_trance (FB:421-429). | 1. No.<br>2. No: scope.<br>3. No: the primary reads the preset record, not adherence.<br>4. No: background. | "E65 uses one seed per preset and brief. It reads the preset from each realisation record; adherence is scored by product code." |

## 3. Summary counts

Counted from section 2: entries with at least one caveat of each type (42 entries). The common caveats of section 1.1
are not in the rows.

### 3.1 New measurement caveats (REV-12 and the findings backlog)

| Type | Entries | Count | Rated "Yes" in | Rated "Unknown" in |
|---|---|---|---|---|
| KEY | E02, E10, E11, E17, E29, E52, E56, E57, E63 | 9 | E10 | E17, E29, E52, E56, E57 |
| KEY3 | E52, E57 | 2 | none | E57 |
| KEY1 | E17 | 1 | none | E17 |
| CF | E09, E11, E59 | 3 | none | none |
| CW-SMF | E59 | 1 | E59 | none |
| CW-LOOP | E10, E59 | 2 | E59 | none |
| SYNC0 | E10, E59 | 2 | none | none |
| GAME | E09, E10, E11, E59 | 4 | none | none |
| DEF | E09, E10, E44, E59, E64 | 5 | E59 | E10, E44, E59 (D4 line), E64 |
| MAP | E09, E10, E59 | 3 | none | E10, E59 |
| CFIT | E29 | 1 | none | E29 |
| NOPORT | E09, E10, E41, E44, E59 | 5 | none | none |
| ACC-REL | E41 | 1 | none | none |
| REL | E41 | 1 | none | E41 |
| FMT | E07, E64 | 2 | none | E64 |
| MEL2 | E44 | 1 | none | E44 |
| R7F | E10, E11, E56, E63 | 4 | none | E10, E56 |
| HCPAC | E17 | 1 | none | none |
| TOOLS | E56, E57 | 2 | none | none |
| SEED7 | E13, E56, E57, E58 | 4 | none | E56 |
| MODE | E57 | 1 | none | none |
| CONF | E09 | 1 | none | none |

Note: the brief lists 8 primaries fed by the key verdict (E10, E11, E17, E29, E52, E56, E57, E63; REV12C:56). E02 is a
ninth row only through its off-target key secondary, rated "No".

### 3.2 Register classes

| Type | Entries | Count |
|---|---|---|
| K-INF | E01, E07, E09, E11, E13, E14, E26, E34, E36, E39, E41, E42, E44, E46, E48, E56, E57, E58, E60, E64, E65 | 21 |
| K-SHR | E02, E04, E10, E11, E17, E29, E31, E35, E39, E43, E44, E47, E50, E51, E56, E63 | 16 |
| K-NR | E07, E17, E31, E32, E52, E57, E59 | 7 |
| K-EXP | E02, E04, E13, E17, E29, E31, E32, E47, E49, E51, E52, E56, E58, E64 | 14 |
| K-COR | E02, E04, E07, E13, E29, E44, E48, E56, E57, E58, E59 | 11 |
| K-TRC | E04, E07, E13, E15, E17, E32, E44, E49, E50, E51, E56, E57, E58 | 13 |
| K-HLD | E43, E63 | 2 |
| K-QW | E41, E46, E49 | 3 |
| K-RUN | E06, E29 | 2 |
| EVAL | E02, E03, E04, E05, E07, E09, E11, E17, E31, E48, E51, E52, E65 | 13 |
| SCOPE | E01, E02, E03, E04, E05, E06, E08, E13, E14, E15, E17, E26, E32, E34, E35, E36, E39, E42, E43, E44, E46, E47, E49, E50, E51, E57, E58, E59, E60, E65 | 30 |

These row counts differ from REV-11's class counts (REV11:462-470) where this register files a caveat under a more
specific type (for example E49's seed overlap appears as K-EXP and K-TRC, and E35's coverage as K-SHR and SCOPE). REV-11
stays the class register; this file is the caveat register.

### 3.3 Direction answers

- Entries with at least one caveat: 42 of 42 (every entry has at least one entry-specific caveat beyond section 1.1).
- Entries with at least one "Yes": 3. E10 (KEY: a spurious key pass can hide an adherence fall), E15 (a missed short
  connection can turn a true fail into a reported pass; one way only), E59 (CW-SMF, CW-LOOP, DEF act on the composite
  AUC itself).
- Entries with at least one "Unknown" and no "Yes": 13. E02, E03, E04, E17, E29, E41, E44, E51, E52, E56, E57, E58,
  E64.
- Entries with only "No": 26. E01, E05, E06, E07, E08, E09, E11, E13, E14, E26, E31, E32, E34, E35, E36, E39, E42,
  E43, E46, E47, E48, E49, E50, E60, E63, E65.
- Check: 3 + 13 + 26 = 42.

## 4. Top caveats

1. **The key verdict passes C major on no evidence** (KEY; FB-068; REV12C:104-108, :120-121). It feeds 8 primaries.
   It is rated "Yes" for E10, because a spurious pass can hide the adherence fall that E10 counts, and "Unknown" for
   E17, E29, E52, E56 and E57.
2. **E59's composite changes meaning on the SMF route** (CW-SMF, CW-LOOP, DEF; REV12C:188-208, :350-364). Songs and
   trivial controls can be scored on different weight sets, and the surviving metrics reward loops and struck chords.
   This acts on the primary AUC directly.
3. **Two different "composites"** (CF; FB-069; REV12C:25-40). E09 and E11 use the 4-metric fitness mean C_F, whose
   members include three gameable metrics. E10 and E59 use C_W. Every report must name which one it is.
4. **"Tools" means offered, not used, and claude-tools has seed 7 only** (TOOLS, SEED7; FB-037, FB-038). This applies
   to E56 and E57, and SEED7 also to E13 and E58.
5. **E41's accent_alignment velocity cell is wrong before the run** (ACC-REL; REV12C:235-236). Its failure is a
   declaration error. Key-relative cells assume the key moves with the notes (REL).
6. **Known defaults read as values** (DEF; FB-025). energy_arc_fit 0.5, role_separation 1.0 and leap_recovery 1.0
   enter E09, E10, E44, E59 and E64 as if measured.
7. **E15 can only miss, never invent, a connection** (V2:21). A zero count bounds connections longer than 100 ms only.

## 5. Not done here

- No register cell, registry entry, protocol, deviation log, fill sheet or report was edited.
- No value, outcome or effective n was written or predicted.
- No run folder, holdout path or private repository was opened, listed or searched.

## 6. Carried into fill sheets

Added 2026-12-09 to `rev11-fill-sheets.md`, one sheet per entry, matched by entry id and MG id. Each sheet got a new
"Disclosures (pre-run)" field holding this register's sentence, caveat codes and direction call with its reason. E10,
E15 and E59 (rated Yes) also got a new "Interpretation guard (pre-run)" field naming the sensitivity check that must
agree before the result is read as a direction claim. No outcome field, registered field or existing pre-run declaration
was changed. The RP-031 and paid-supplement sheets have no row here and were not changed.

| Entry | Field added | Direction call |
|---|---|---|
| E01 (MG-772) | Disclosures (pre-run) | No |
| E02 (MG-783) | Disclosures (pre-run) | Unknown |
| E03 (MG-784) | Disclosures (pre-run) | Unknown |
| E04 (MG-770) | Disclosures (pre-run) | Unknown |
| E05 (MG-771) | Disclosures (pre-run) | No |
| E06 (MG-775) | Disclosures (pre-run) | No |
| E07 (MG-774) | Disclosures (pre-run) | No |
| E08 (MG-773) | Disclosures (pre-run) | No |
| E09 (MG-780) | Disclosures (pre-run) | No |
| E10 (MG-781) | Disclosures (pre-run); Interpretation guard (pre-run) | Yes |
| E11 (MG-782) | Disclosures (pre-run) | No |
| E13 (MG-778) | Disclosures (pre-run) | No |
| E14 (MG-777) | Disclosures (pre-run) | No |
| E15 (MG-779) | Disclosures (pre-run); Interpretation guard (pre-run) | Yes |
| E17 (MG-785) | Disclosures (pre-run) | Unknown |
| E26 (MG-825) | Disclosures (pre-run) | No |
| E29 (MG-787) | Disclosures (pre-run) | Unknown |
| E31 (MG-788) | Disclosures (pre-run) | No |
| E32 (MG-792) | Disclosures (pre-run) | No |
| E34 (MG-793) | Disclosures (pre-run) | No |
| E35 (MG-794) | Disclosures (pre-run) | No |
| E36 (MG-797) | Disclosures (pre-run) | No |
| E39 (MG-822) | Disclosures (pre-run) | No |
| E41 (MG-798) | Disclosures (pre-run) | Unknown |
| E42 (MG-799) | Disclosures (pre-run) | No |
| E43 (MG-800) | Disclosures (pre-run) | No |
| E44 (MG-801) | Disclosures (pre-run) | Unknown |
| E46 (MG-802) | Disclosures (pre-run) | No |
| E47 (MG-803) | Disclosures (pre-run) | No |
| E48 (MG-804) | Disclosures (pre-run) | No |
| E49 (MG-805) | Disclosures (pre-run) | No |
| E50 (MG-806) | Disclosures (pre-run) | No |
| E51 (MG-808) | Disclosures (pre-run) | Unknown |
| E52 (MG-809) | Disclosures (pre-run) | Unknown |
| E56 (MG-811) | Disclosures (pre-run) | Unknown |
| E57 (MG-812) | Disclosures (pre-run) | Unknown |
| E58 (MG-813) | Disclosures (pre-run) | Unknown |
| E59 (MG-815) | Disclosures (pre-run); Interpretation guard (pre-run) | Yes |
| E60 (MG-816) | Disclosures (pre-run) | No |
| E63 (MG-817) | Disclosures (pre-run) | No |
| E64 (MG-818) | Disclosures (pre-run) | Unknown |
| E65 (MG-819) | Disclosures (pre-run) | No |

Research lead acceptance (2026-12-09, about 20:00 EST, before any RC1 outcome was read). The three interpretation
guards for E10, E15 and E59 are accepted as written. They are reading rules for the internal paper, not registered
analyses. If a guard's check is not computed, the entry's primary gets no direction reading. They change no
registered text.

## Offline RC1 start condition and execution order (research ruling, 2026-12-09 evening)

Owner direction, verbatim via the PM session: "have the offline runs wait until after the paid runs". The 40 offline
RC1 entries start only after every paid line has finished. The operator record names the end time of the last paid
line, and no offline entry starts while any paid request is in flight. The bin-root re-hash against cddd8b152 and the
X38 MANIFEST.sha256 check run first; a mismatch stops the run.

Rule B (E13, E26) still holds: each operator line records the concurrent paid line ("none") and the active agent
count, and E26 runs last among the non-quiet entries. Rule D is satisfied by the grouping ruling: the 35 non-quiet
entries run in frozen.json matrix order, then E06, E29, E41, E46 and E49 run in matrix order in one quiet window,
each in its own fresh process and output folder, after the lead confirms no input list names an rc1/offline path.
A broken window is disclosed, never rerun. Disclosure line for the operator record and the K-QW sheets:
"The five quiet-window entries (E06, E29, E41, E46, E49) ran consecutively in one quiet window after the other 35
entries, not in frozen.json matrix order. Order changed execution timing only; inputs, binaries and parameters were
unchanged. All offline entries started after the last paid line ended."

### Superseded start condition (2026-12-09, later the same evening)

Owner direction, verbatim via the PM session: "do all the offline runs except the 2 wuiet ones, in tandem with the
midi runs, think fo ways to suplement the midi runs and experiments to spend the full 1000". The PM reads "the 2 quiet
ones" as the five quiet-window entries; research agrees. This replaces "after the paid runs" above. The 35 non-quiet
entries run in frozen.json matrix order beside the MIDI paid lane. Rule B: each operator line records the concurrent
paid line by name and the active agent count, and E26 runs last among them. Rule D: E06, E29, E41, E46 and E49 run in
matrix order in one quiet window with no paid line in flight, no gate, no build and no agents, under the four
grouping conditions. The disclosure line's last sentence becomes: "The other 35 entries ran beside the paid MIDI lane;
each operator line names the concurrent paid line."

## Spending outside the RC1 evidence lines (2026-12-09 evening)

Owner direction, verbatim via the PM session: "yes, increase the midi batches to use the leftover, its fine, spend
the extra 100 on an unfrozen build if required". Disclosure lines for the RC1 report and the operator record:
1. "Research-share room left after the RC1 exploratory supplement was spent on MIDI-lane batches under the research
   share, labelled 'MIDI lane, owner reallocation, not evidence'. Those batches are not RC1 entries, not evidence and
   not pooled into any RC1 estimate; RC1 spend figures are reported per evidence line, apart from them."
2. "A separate unfrozen build (one change: the 100 USD reserve share selectable, capped at 100) was used for
   MIDI-lane spending only. No RC1 entry, stage, supplement block or offline entry used it; every RC1 operator line
   records a binary hash that matches the frozen bin-root manifest cddd8b152."
Research conditions on provenance: the unfrozen binary lives outside the frozen bin-root and never replaces a frozen
file; every RC1 operator line records the binary sha256 it ran; the unfrozen build's spend runs only after
research's last evidence line has ended, unless the lead first shows on a mock or dry run that its spend records
leave the frozen guard's accounting and replay checks unchanged; the one-stream process lock applies to it too.

## Addendum: MG-769 reopen and re-record (2026-12-09)

This addendum records a ledger correction. It changes no RC1 entry, caveat or count above.

The first MG-769 pass record (244efc807, 17:29 EST) ticked tasks T015-T021 and T023 in specs/769 tasks.md after the
post-freeze gate. That made the spec drift from the gated revision. The lead corrected the record under the owner's
standing rule of 2026-12-06, with the PM's GO (about 18:20 EST). The correction is described in
specs/769-mg-769-evidence-build-freeze/amendments/002.md.

Sequence, as the commits on origin main show:
1. 077cfc9ee (17:50 EST): the ledger note became an amendment note naming amendments/002.md.
2. Correction gate 20261209T225056Z failed governance.r6_ledger_lint and governance.r6_spec_frozen_at_gate (the pass
   record was not reopened). The fix was the reopen.
3. 3f9a0d94f: MG-769 reopened, pass -> in_progress. The ledger stamp is 2026-12-09T23:31:42Z (18:31:42 EST); the
   commit time is 18:31:55 EST.
4. Correction gate 20261209T233207Z failed only governance.owner_review. 539659b55 (19:16 EST) fixed it by
   regenerating the evidence index and the owner review.
5. Correction gate 20261210T001944Z on 539659b55 passed every step (Release, core build and core tests).
6. 6834610c2 (20:25 EST): MG-769 re-recorded pass, source_revision 539659b55, attempts 3.

The failed gates and their fixes are named in the ledger's re-record note in 6834610c2. The gate revisions of the two
failed gates are not named in any commit.

The reopen window was local to main's ledger. Origin main moved from 244efc807 straight to 6834610c2 at 20:25 EST, so
origin's tip never showed MG-769 as in_progress. Origin main is now 6834610c2ef8fcfe07f20b264d2407ac91920f23.

The reopen changed no frozen input, no frozen binary and no registration. Its four commits (077cfc9ee, 3f9a0d94f,
539659b55, 6834610c2) touch only .autonomy/ledger.json, amendments/002.md, feature-evidence.md and owner-review.md.
The freeze facts are unchanged:
- freeze on 3190b5597;
- freeze record 3b30d4a9b;
- bin-root manifest cddd8b152;
- post-freeze gate 20261209T213937Z on 06b90be17 (2007/2007 Release, 921/921 core).

Origin main between the two records also carries three owner-approved deviation commits, appended verbatim:
412db032c (item 35 / row 34), 09b64b285 (item 36 / row 35) and 6deba9dcf (item 37 / row 36). They touch only
docs/lab/paper/deviations.md and docs/lab/paper/v2/deviation-log.md. Research byte-checked them on origin (as relayed
by the PM).

## Addendum: runner binary provenance (2026-12-09, research ruling before R-1)

Facts from the lead (relayed by the PM): rv.sh (sha256 db1bc9f5...3633) was created at 17:32:31 EST and is unchanged
since; its exec line is the fixed bin-root path to mg_qt_tests.exe. It records no per-invocation binary hash.

Disclosure lines for the RP-031 report and the operator record:
1. "Stages 1 and 2 recorded no per-invocation binary hash. Binary provenance rests on the runner's fixed bin-root path
   (rv.sh, sha256 db1bc9f538e372259a40b2132ebb3d34a15fd0b379ad84ce267199d6285c3633) and on bin-root checks against
   manifest cddd8b152: the window manifest at 17:32:11 EST (equal to cddd8b152), the executable check at 20:11:17,
   the whole-bin-root re-hash at 21:03:40 (46/46) and the re-hash at stage 2 close. Stage 1's paid lines
   (17:32:42-18:14:51) are bracketed by the 17:32:11 manifest and the 20:11:17 check. The no-send records before
   17:32 spent nothing."
2. "From R-1, R-1 to R-6 ran through rv2.sh (sha256 <final>, MidiGenesis-out commit <sha>), and the offline entries
   through me2.sh (sha256 <x>). Each hashes the executable before every invocation, logs it against the cddd8b152
   value (mg_qt_tests.exe 379ee276...1741; mg_evidence.exe 07c1b190...1c20) to a fixed log path, and refuses on a
   mismatch with nothing run; command lines are unchanged. Every block end re-hashes all 46 bin-root files."

Status: disclosure, not a deviation (no protocol step changes). Placeholders are filled from the lead's evidence.

## Addendum: offline execution root (2026-12-09, research ruling)

Facts from the lead (via the PM): at 21:09:26-21:09:52 EST, E15, E04, E32, E08, E03, E31, E52 and E17 were each
refused before execution (`wrong_build`: the evidence-build record's relative bin_root resolved against --root = the
freeze worktree, where it does not exist; tools/evidence/runner_checks.cpp:220-229 at 3190b5597). Nothing ran; no
result values exist; the refused folders are kept.

Ruling (operator-contract.md items 1-3 at 3190b5597): run from a fresh detached worktree at 3190b5597 (rc1-exec), used
only for runs, with a directory junction to the bin-root folder alone (never out/ as a whole); the freeze worktree
stays untouched (its T016 __pycache__ would fail item 2). Re-run the 8 into Exx-r2/.

Disclosure lines (filled from the lead's evidence):
1. "The offline entries ran with --root = a fresh detached worktree at 3190b5597 (rc1-exec), not the freeze worktree.
   The bin-root, recorded relative to --root, was reached through a directory junction to the frozen bin-root folder
   (no copy; bytes checked against cddd8b152). The freeze worktree was left untouched."
2. "E15, E04, E32, E08, E03, E31, E52 and E17 were first refused before execution (wrong_build; nothing ran, no
   result values); the refused folders are kept in Exx/ and the entries were run in Exx-r2/."
3. "The operator log first recorded the refusals as rc 0 (mg_evidence exits 0 on a refusal); a correction line
   records each outcome from summary.json."

Status: disclosure, not a deviation (the registered items 1-3 are followed).
4. "evidence-build.json, which is not tracked at 3190b5597, was written into rc1-exec from the committed record
   3b30d4a9b as raw blob bytes (sha256 43dd397e4e4069cd4b5878128c0f9cee116407d3b1832aba50e1d581d041b869, equal to
   freeze-env's evidence_build_sha256; LF, 0 CR). It lies outside the class paths scripts/ and tests/fixtures/."

## Addendum: offline root at the freeze-record commit (2026-12-09, research ruling)

Facts from the lead (via the PM): E15-r2 (root rc1-exec at 3190b5597) was refused before execution with
`dirty_tree`: the frozen runner reads the record from <root>/docs/lab/engineering/rounds/round6/evidence-build.json
(runner_checks.cpp:460) and requires `git status --porcelain` over the whole root to be empty (:318, :509-511); the
record is untracked at 3190b5597. The frozen-location checks (:466-468) passed through the bin-root junction.

Checked by research: `git diff --stat 3190b5597 3b30d4a9b` = 3 files under docs/lab/engineering/rounds/round6/
(evidence-build.json, freeze-env.json, qt-listing.txt; 930 insertions), parent 3190b5597, no build input.
freeze-env refuses a root whose HEAD is not source_commit (run.cpp:257-258), so the pre-run compare stays at a
3190b5597 root.

Disclosure line 5:
"Runs of record cannot start from a root at exactly 3190b5597: the frozen runner reads evidence-build.json from
--root and refuses an unclean tree, and the record exists only in the freeze-record commit 3b30d4a9b (parent
3190b5597; three added files under docs/lab/engineering/rounds/round6/, no build input). The offline entries
therefore ran from a detached worktree at 3b30d4a9b, so their manifests record root_head 3b30d4a9b. The pre-run
freeze-env compare (contract item 9) ran with --root at 3190b5597, because freeze-env refuses a root whose HEAD is
not source_commit. E15 was refused twice before execution (wrong_build, then dirty_tree) and ran as E15-r3."

Status: a registration gap (contract item 1 cannot meet runner_checks.cpp:318/460 at the freeze SHA itself),
disclosed; no input, threshold or analysis changes.

Disclosure line 5, addition (research ruling 2026-12-09, option (a)): "In that worktree (core.autocrlf=true, as for
the freeze worktree) the record is checked out with CRLF line endings (sha256
053d6c96851470c178516f3d8045157d2a5cfb3568df998b87a736f6cc78ed2e); it is the 3b30d4a9b blob 43dd397e... with CRs
added, and the runner reads it only as parsed JSON (run.cpp:423, runner_checks.cpp:460, selfcheck.cpp:206,
registry.cpp:288, release.cpp:675). freeze-env, which hashes the record (run.cpp:268), ran at the 3190b5597 root on
the LF bytes 43dd397e...." Both hashes are logged before every entry.

## Addendum: no `--max-seconds` at 3190b5597 (2026-12-09, research correction)

The frozen commit 3190b5597 has no `--max-seconds` option (`git grep max-seconds 3190b5597 -- tools src scripts`
finds nothing). E41 and E49 bound every analysis call with a 3600 s `TIMEOUT` and record a timed-out call as an
exclusion (tools/evidence/entries/e41.cpp:62, :208 and e49.cpp:84, :122 at 3190b5597). Three cells were reworded in
place; the old text was:

- K-QW (section 1.2): "Quiet-window entry; `--max-seconds` or load can cut units."
- E41 item 4: "[K-QW] Quiet window; `--max-seconds` can cut generated cases (MAT:82-83; REV10:123)."
- E49 item 1: "[K-QW] Quiet window; `--max-seconds` can cut cases (MAT:82-83; REV10:114)."
- E49 disclosure sentence, first clause: "E49 may stop at its time limit; reached cases are reported."

No caveat, class, count or direction answer changes: a timeout exclusion shrinks n exactly as the old wording said a
stop would, and it is reported the same way (count and list).

## Addendum 2026-12-09 (late): R-1 interruption and key switch (draft, final after R-1 ends)

These lines are drafted now and finalised with the block's end record. They are run-notes disclosures, not deviation
rows: no protocol term changed. Corrected after the lead's wire.jsonl reading: the 400 came on key-1, not key-2.

1. **R-1 in two segments.** 63 of 90 cells completed on key-1. The 64th dispatch, run#127 (P022 s2, 22:36:33 EST),
   went out on key-1 and was refused with HTTP 400 invalid_request_error, "You have reached your specified API usage
   limits" (an account-level console limit; provider request id recorded in wire.jsonl). The frozen binary classed it
   as spend_limit, mapped it to credit_exhausted, rolled the ring to key-2 without resending, and the line stopped with
   rc=3 at 22:37 EST. No request reached key-2. The rest run after the owner's words "Try keys 3-5 now", starting on
   the next key in ring order. Model, frozen binary, flags, checkpoint and output folder unchanged; the key affects
   billing only. If R-1 is never completed, the cells after P022 s2 are reported as not run for a reason unrelated to
   outcomes (provider usage limit).
2. **Key-2 local cap.** Before the wire record was read, the lead set key-2's local cap to 0.01 USD (frozen
   `studio keys caps`, announced) on the mistaken reading that key-2 had been refused, then restored it to 200 as a
   correction. No dispatch happened in between, so it had no effect on any cell. Any later key skipped by a local cap
   is listed here with its time.
3. **P022 s2.** Refused by provider (usage limit) on key-1, not resent by the frozen replay rule (marked
   uncertain_not_resent). Its worst case 0.188600 is kept as its charge in the wire and the research share, because
   the provider received the request (real_validation.cpp:483-484 at 3190b5597); the ring recorded 0. This is the
   whole growth of the share-vs-ring gap during R-1 (0.402274 to 0.590874). Main analysis: operational missingness,
   excluded from ITT; sensitivity row: counted as 0.
4. **R-1 outcomes.** The 63 completed cells all ended with `tool.loop_limit` at the registered `--tool-iterations 2`
   (as stage 1's 6 of 6), failures and 0 under ITT (ruling 15883d90a). The plan was not changed after seeing them.
5. **Key credit.** Key-1 was stopped by an account-level console usage limit at 135.753128 USD of ring spend
   (22:36 EST 2026-12-09). The owner reported the remaining credit at 22:46 EST, verbatim: "there is now exactly 800
   left accross the keys 2 to 5, try to spend it all before the deadline". The physical bound on all remaining paid
   work (evidence and MIDI lanes together) is therefore 800 USD, below the research share's room; if it binds, the
   frozen rank-order cut applies to the R-blocks. Key-2 accepted R-1 segment 2's first new dispatch at 22:45 EST, and
   the response model matched segment 1.
6. **R-3, P010: HTTP 503 after send** (lead's report, 23:50 EST 2026-12-09). P001..P009 ended clean.
   - **The event:** P010 (medium) made 9 calls normally. Call 10 got HTTP 503 `server_error` (`http.503`, `failed_before_sending` false). It was not resent, and nothing was uncertain: dispatched 10, without a result 0, uncertain_not_resent 0.
   - **Charges:** the run charged 0.262968 USD, of which 0.02104 is the 503's charge. The frozen rule charges a request that failed after sending, with no reported usage, at its worst case (real_validation.cpp:483-484 at 3190b5597).
   - **Spend:** research spend went 151.015138 → 151.278106.
   - **Ring reserved:** grew 0.130600 → 0.147432 (+0.016832). This is the same class as the 0.130600 held since key-1's 400 on P022 s2: a ring-level hold left by a request that failed after sending.
   - **Rulings (research):**
     - P010 is recorded as a failed song (rc 3, plan `proposed`) under ITT, as for P022 s2, and is not re-run.
     - Block check K07 is read as: the reserved amount may grow only by holds tied to listed failed-after-send requests (request id and amount); any other growth is still a stop.
     - The 0.147432 total, and why the ring hold (0.016832) differs from the run's charge (0.02104), join the XC-04/05 reconciliation.
   - **No result value was read.**
