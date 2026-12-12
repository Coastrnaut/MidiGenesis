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

## 7. Lines added after the runs (2026-12-12)

Sections 1 to 6 were written before any result and are not changed. The lines below were written after the runs, for
RP-300, and are copied into the fill sheets. No caveat code and no direction rating changed. An entry that is not listed
has no extra line; E02, E04, E05, E08, E47 and E50 had their sentences corrected in the sheets directly (record-trace.md
section 1).

| Entry | Line added | Source |
|---|---|---|
| E06 | Narrow claim: one-note changes next to a region lock are committed, and overlapping ones refused, in the tested cases. | support-validity-review.md |
| E07 | Narrow claim: re-importing and re-exporting MidiGenesis's own MIDI files changed nothing in 50 songs. The first export was never compared with the composition. | support-validity-review.md |
| E09 | Narrow claim: for a fixed plan, seed noise is small beside the differences between plans. It says nothing about the variance when a model writes the plan again. | support-validity-review.md |
| E10 | Guard check not computed in this run; no direction is read from this result. | section 6 acceptance note |
| E11 | True by construction: every candidate in a pool has the same pass value, so the rankers could not disagree on it. It is no evidence that rankers agree. | support-validity-review.md |
| E15 | The operator log first gave the wrong reason "runner timeout"; an appended line corrects it to the bundle failure (deviation item 69). The run is over, so the register sentence is used in place of the neutral pre-run wording (rc1-fill-fixes.md). | deviation items 65, 69; rulings §172 |
| E26 | The run is over, so the register sentence is used in place of the neutral pre-run wording (rc1-fill-fixes.md). E26 did not run, so it shows nothing about reproduction. | deviation item 54 |
| E31 | The run is over, so the register sentence is used in place of the neutral pre-run wording (rc1-fill-fixes.md). | rc1-fill-fixes.md |
| E32 | The run is over, so the register sentence is used in place of the neutral pre-run wording (rc1-fill-fixes.md). | rc1-fill-fixes.md |
| E39 | Narrow claim: labels exist for three entries only (E02, E47, E50), and E02's label could not have been otherwise. | support-validity-review.md |
| E41 | The run is over, so the register sentence is used in place of the neutral pre-run wording (rc1-fill-fixes.md). | rc1-fill-fixes.md |
| E42 | Narrow claim: the parser gives the same answer for a paraphrase in 97% of pairs; tempo and key are also correct in all of them, length never is. | support-validity-review.md |
| E43 | The run is over, so the register sentence is used in place of the neutral pre-run wording (rc1-fill-fixes.md). | rc1-fill-fixes.md |
| E44 | The cause of the time-out is not established: the second attempt timed out without other load. The run recorded 481 calls; 491 is the number of the last call, which also counts ten check and analysis lines (deviation item 71). | rulings §180, §187 |
| E46 | All 35 stage timings at 16 tracks failed with mgl.arr.too_many_tracks, in both censuses, so there is no slope. | bench-census-1.json and bench-census-2.json, 35 failures each, counted here |
| E48 | Narrow claim: the checker labels 600 template sentences correctly. The registered sanity check failed and the stored-text stage did not run. | support-validity-review.md |
| E49 | Use the register sentence: "E49 bounds each analysis call at 3600 s; a call that times out is counted and listed as an exclusion." None was excluded. | section 2; result.json |
| E52 | Deviation item 67 records this not-run: the registered guard found 10 clusters and the method needs at least 12. | deviation item 67 (main c1101c723) |
| E59 | Guard check not computed in this run; no direction is read from this result. | section 6 acceptance note |
| E60 | The run is over, so the register sentence is used in place of the neutral pre-run wording (rc1-fill-fixes.md). | rc1-fill-fixes.md |
| E63 | The run is over, so the register sentence is used in place of the neutral pre-run wording (rc1-fill-fixes.md). | rc1-fill-fixes.md |
| E65 | Narrow claim: no preset request was reported as replaced by another preset, as the program itself reports it. Only 5 of 57 presets have any adherence pass. | support-validity-review.md |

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

### Addendum 2026-12-10, part A: RC1 (evidence lane, supplement and offline entries; items 7-24)

7. **R-1 end (finalises items 1-5).**
   - **What happened:** segment 2 ran on key-2, rc 0, 26 cells. R-1 totals: 63 completed cells plus P022 s2 refused
     in segment 1, plus 26 in segment 2, so 90 of 90 cells were started. Spend 5.947180 + 2.637196 = 8.584376 USD
     (allocation 21.55). Segment 1's room.log line (22:37:14) shows 5.75858; the end check's 5.947180 adds P022 s2's
     worst case of 0.188600 (item 3). The room.log line at 22:37:14 says the HTTP 400 came on key-2; the lead's lines
     at 22:43 and 22:44:44 correct this to key-1, as item 1 states. Both lines are kept.
   - **When:** segment 2 22:45:40-22:53:02, 2026-12-09; end check clean 22:54:05; lock free 22:54:05.
   - **Effect on evidence:** missing, one cell (P022 s2, as item 3). Otherwise none.
   - **Ruling:** register items 1-3; standing key-switch rule (rc1-supplement-block-checks.md, owner 23:00 EST
     2026-12-09); rulings §20.1 (R-1 T3 PASS).
   - **Status:** closed. P022 s2 is operational missingness, excluded from the main analysis and counted 0 in a
     sensitivity row (item 3, confirmed by §20.6). Cells that ended at loop_limit count as failures (item 4).

8. **No key switch during the R-blocks after item 6.**
   - **What happened:** every R-2..R-6 end check reports "active key key-2". The spend-total snapshots at 06:23 and
     08:27 show `"active":"key-2"` and `"rollovers":1`; the one rollover is item 1's key-1 to key-2. No usage-limit
     400, no `studio keys caps` line and no ks.sh switch appears in room.log through the end of R-6. Key-2's local cap
     stayed 200 USD (restored 22:44:44, item 2).
   - **When:** 22:45, 2026-12-09, to 06:23:07, 2026-12-10 (end of R-6).
   - **Effect on evidence:** none.
   - **Ruling:** standing key-switch rule ("Each switch is logged ... goes into the RC1 disclosure register
     addendum"); rulings §20.2 ("Key-1 rolled to key-2 once ... no other switch").
   - **Status:** closed. a3 expected the next switch to be a `key_cap_reached` rollover. It came instead as a credit
     refusal on key-2 in the post-RC1 T2 lane (items 28-30). No RC1 cell was affected.

9. **Failed-after-send requests charged at worst case: two in the supplement.**
   - **What happened:** only two supplement results were refused after sending with no usage reported. R-1 run#127,
     P022 s2: HTTP 400 spend_limit, request `req_011ChsM235NjRqw4gHuqDbnP`, charged 0.188600. R-3 P010 run#10:
     HTTP 503, request `req_011ChsSMHWeP1NfxBr7H7tcc`, charged 0.021040, its dispatch worst case. Together 0.209640.
     R-2, R-4, R-5 and R-6 have none. The ring's reserved amount rose only once, by +0.016832, tied to P010 (item 6).
     It then stayed 0.147432 on every end check from P011 to R-6 P015, and at 08:27.
   - **When:** 22:36:33, 2026-12-09 (P022 s2); 23:46, 2026-12-09 (P010).
   - **Effect on evidence:** missing, one cell (P022 s2). P010: none (see item 14).
   - **Ruling:** real_validation.cpp:483-484 at 3190b5597 ("sent without reported usage: charged at the worst
     case"); amended K07 (15394c207); rulings §20.4.
   - **Status:** closed. Correction applied from §20.4: the 0.130600 in the ring's 0.147432 is not "left by" P022 s2
     or any supplement request. It was present before stage 1 (item 11). The ring and real_validation use different
     worst-case estimators, which is why P010's ring hold (0.016832) differs from its charge (0.021040).

10. **Share-vs-ring gap: 41 listed failed results, 39 of them truncated answers charged at reported usage.**
    - **What happened:** over the evidence lane the gap between research-share spent and ring spent grew by 1.752356
      USD. All of it is tied to 41 listed failed results (`ok` false):
      - 2 failed-after-send requests charged at worst case (item 9), 0.209640;
      - 39 truncated role answers: HTTP 200, `stop_reason` max_tokens, `failure_kind` limit_exceeded,
        `failure_code` response.truncated, `usage_reported` true. They were charged at reported usage
        (real_validation.cpp:479-482) and booked as unbilled by the ring (key_ring.cpp:406, :646 at 3190b5597), in
        all 1.542716.
    - The 39 are: stage 2, 6 (0.178876); R-3, 5 (0.190616); R-4, 27 (26 C-high 1.112700, 1 C-low 0.028016); R-6, 1
      (0.032508). Every brief listed ended rc 0 with `plan.status` proposed, and none was resent. Each request is also
      counted in its brief's S2 tally. The 33 supplement requests are listed below with run# and request id. The 6
      stage-2 requests are in folders `c-P014`, `c-P022`, `c-P024`, `c2-P005`, `c2-P014` and `c2-P018` (a2 §3.2);
      their run# and request ids are to be copied from the stage-2 wire logs.

      | Block / brief | run# | time (EST) | charged | dispatch worst | request id |
      |---|---|---|---|---|---|
      | R3-C3-P007 | 19 | 12-09 23:41:49 | 0.031000 | 0.037755 | req_011ChsRzgPUmenjUnxEcRh4i |
      | R3-C3-P011 | 21 | 12-09 23:53:21 | 0.034556 | 0.041900 | req_011ChsSsjiKbZUWJ2vL7tgtY |
      | R3-C3-P014 | 17 | 12-09 23:58:16 | 0.050044 | 0.059635 | req_011ChsTFT16usm3orZ655WXq |
      | R3-C3-P019 | 9 | 12-10 00:06:02 | 0.042876 | 0.051980 | req_011ChsTqmazpdxghL6CaiH4a |
      | R3-C3-P021 | 20 | 12-10 00:09:44 | 0.032140 | 0.038765 | req_011ChsU8ApSP4hHWXfDwpscb |
      | R4-Chigh-P002 | 5 | 12-10 02:48:48 | 0.010776 | 0.013110 | req_011ChsgFgYTJsLxnNteKKdqV |
      | R4-Chigh-P002 | 8 | 12-10 02:48:57 | 0.051620 | 0.062565 | req_011ChsgGLoL8vH6D6AbYx6t2 |
      | R4-Chigh-P002 | 23 | 12-10 02:49:43 | 0.036184 | 0.044275 | req_011ChsgKjXQKzDosCKXNziG8 |
      | R4-Chigh-P004 | 3 | 12-10 02:54:23 | 0.025656 | 0.031340 | req_011ChsggNo4Pq58aA4sJ7H9q |
      | R4-Chigh-P005 | 21 | 12-10 02:59:08 | 0.036376 | 0.043550 | req_011Chsh3PDgs64nCbegxTBa2 |
      | R4-Chigh-P006 | 17 | 12-10 03:00:39 | 0.049876 | 0.059290 | req_011ChshA5mu2rLvQ12i2SxQV |
      | R4-Chigh-P007 | 16 | 12-10 03:04:36 | 0.036332 | 0.044195 | req_011ChshTYopFNQFh9sLkpH5m |
      | R4-Chigh-P008 | 18 | 12-10 03:06:58 | 0.079892 | 0.099540 | req_011Chshe1JnrMFffuPR9m56D |
      | R4-Chigh-P009 | 17 | 12-10 03:11:57 | 0.033592 | 0.040960 | req_011Chsi26f7vxgq8icwGQqKB |
      | R4-Chigh-P009 | 20 | 12-10 03:12:08 | 0.032840 | 0.039675 | req_011Chsi2smG1gQR8vD62nAFg |
      | R4-Chigh-P010 | 21 | 12-10 03:14:36 | 0.034180 | 0.041475 | req_011ChsiDq84braLTpB25ZRJa |
      | R4-Chigh-P011 | 17 | 12-10 03:18:14 | 0.081704 | 0.101880 | req_011ChsiVroDnGyer8sC55yh9 |
      | R4-Chigh-P014 | 16 | 12-10 03:25:17 | 0.031160 | 0.039415 | req_011Chsj35QMm8W8wyGbRnvcq |
      | R4-Chigh-P015 | 17 | 12-10 03:28:58 | 0.049728 | 0.058965 | req_011ChsjKLTgGztuaXWqSAk9x |
      | R4-Chigh-P015 | 20 | 12-10 03:29:09 | 0.031628 | 0.038415 | req_011ChsjLAoXcLHVB8NufXV4z |
      | R4-Chigh-P016 | 17 | 12-10 03:30:42 | 0.083400 | 0.103860 | req_011ChsjT18JtXvwFwAB65oPK |
      | R4-Clow-P016 | 18 | 12-10 03:32:34 | 0.028016 | 0.034670 | req_011ChsjbH6xZ97GJ9jTXwLtw |
      | R4-Chigh-P017 | 24 | 12-10 03:36:16 | 0.039244 | 0.047195 | req_011ChsjsbYvCWmopu4STDrEB |
      | R4-Chigh-P018 | 16 | 12-10 03:37:34 | 0.032240 | 0.039545 | req_011ChsjyMahvZSfJMBGcWvHb |
      | R4-Chigh-P020 | 8 | 12-10 03:42:27 | 0.043400 | 0.052785 | req_011ChskLyTYfM4fbyj41BUef |
      | R4-Chigh-P021 | 3 | 12-10 03:46:47 | 0.029684 | 0.036375 | req_011ChskgBLTBkdDUQZFDJmqJ |
      | R4-Chigh-P022 | 18 | 12-10 03:49:24 | 0.049472 | 0.058990 | req_011Chsksj6Ty2FpGUYJNK4pa |
      | R4-Chigh-P022 | 21 | 12-10 03:49:36 | 0.032660 | 0.039555 | req_011ChsktZmf3f6bAbfQUNJ71 |
      | R4-Chigh-P023 | 17 | 12-10 03:52:36 | 0.082036 | 0.102030 | req_011Chsm7qwN5K35s8dnvhYRy |
      | R4-Chigh-P024 | 5 | 12-10 03:54:09 | 0.012912 | 0.015365 | req_011ChsmEkm1RhfoT8QjutUzf |
      | R4-Chigh-P028 | 20 | 12-10 04:07:33 | 0.034432 | 0.041630 | req_011ChsnG37uMLNyjUAwcyQgM |
      | R4-Chigh-P029 | 17 | 12-10 04:11:42 | 0.051676 | 0.061165 | req_011ChsnaLAaiPSzNvRECG6MD |
      | R6-C4-P008 | 23 | 12-10 06:11:28 | 0.032508 | 0.040095 | req_011Chswi47xLJhu5jinRzYB4 |

    - **Label correction:** the end checks passed these under the label "gap growth = worst-case charges on refused
      results". The amounts and request lists are right; the label is not. The class is now labelled "failed results
      charged to the share, not booked by the ring".
    - **Clause widened:** the standing GO's gap clause covers every failed result charged to the share and not booked
      by the ring, under either charging rule (:479-482 or :483-484), if it is listed with request id and amount. Any
      other gap growth is still a stop.
    - **Credit consequence:** ring spent understates provider billing. The key-credit gate therefore uses share spent
      (or ring spent plus the gap), not ring spent alone. The MIDI-lane drivers carry this as `ring-gap.txt` = 10.00
      (sha256 13cfff71…0c0b), logged with each check (§23).
    - **When:** stage 2 (12-09, 18:14-22:18) to R-6 (06:11:28, 2026-12-10).
    - **Effect on evidence:** none. A truncated role answer is part of its brief's recorded outcome, not missing data.
      K06 held: on every end check the research delta equals the wire charge.
    - **Ruling:** S2 (fcb838c67): truncated answers are counted only, are not a stop, and their cost counts. Rulings
      §20.5 (supersedes a3 item 10's count and wording) and §23 (credit gate).
    - **Status:** closed for RC1. Stage 1 had no gap growth (0.223398 unchanged, 228/228 ok; item 38), so the growth
      starts at stage 2. The engineering-share part of the gap (MIDI lane) is outside this register.

11. **Two holds from before stage 1 (corrects item 6).**
    - **What happened:** the ring's reserved 0.130600 and the research share's reserved 0.137250 both appear in the
      first stage-1 spend-total (rp031/stage1/00-spend-total.txt, 16:27:57 EST 2026-12-09). Both were unchanged at
      22:42 and through R-6 ("pending unchanged" on every end check). Item 6's phrase "the 0.130600 held since key-1's
      400 on P022 s2" is wrong and is superseded. Wording for the record: "held reservations from uncertain
      pre-stage-1 requests, kept by the no-resend rule; request not identifiable from the per-key ledger". They are
      kept by design (key_ring.cpp:576-585, `settle(..., keepReserved)`). They differ because the share and the ring
      book worst cases at different points. Research's earlier figures 0.331444 (ring reserved) and 0.191055
      (engineering reserved) were read while a MIDI-lane request was in flight. They are not end-of-block values.
    - **When:** present at 16:27:57, 2026-12-09; unchanged through 06:23:07, 2026-12-10.
    - **Effect on evidence:** none. They change no block check. Room is computed with them subtracted.
    - **Ruling:** rulings §20.4, §24; amended K07 (15394c207) holds as written.
    - **Status:** accepted. A per-request reservation journal is in the engineering backlog (lead). Whether the two holds
      are the same request is unknown and stays so.

12. **R-3 ran in three segments; one 39 s false stop.**
    - **What happened:** segments were P001-P010, P011-P018 and P019-P030. After item 6's stop, R-3 resumed at P011
      after a re-hash of 46/46. After P018 the chain stopped with "process still running" (room.log 00:04:35 STOP;
      CHAIN2 r3 rc=9). The lead's correction at 00:05:03 says the lead script's name-only process check had matched
      slot-8's Round 8 test binary (`mg_qt_tests.exe`, PID 3824), not a paid-lane process. P018's end check had passed
      with fails 0. The check became path-based (frozen bin-root or reserve build only). R-3 resumed at P019 after a
      re-hash of 46/46.
    - **Disclosure line:** "A Round 8 build slot was running product tests on the same machine during R-3. This was
      allowed: Round 8 work ran in parallel with the paid lanes. A lead-script process check mistook its test binary for a
      paid process and stopped the chain for 39 s. No request was in flight and nothing was resent."
    - **When:** stop 23:46:30, resume 23:51:33 (2026-12-09); false stop 00:04:35, resume 00:05:14; END CLEAN 00:24:46,
      lock free 00:24:44 (2026-12-10). 30/30 briefs.
    - **Effect on evidence:** none.
    - **Ruling:** K12 (no resend), K02; rulings §20.8.
    - **Status:** closed.

13. **Two M1 MIDI songs inside R-3's pause; block order.**
    - **What happened:** between P010's end and R-3's restart, M1 ran two songs (house-1 s1 and s2) on the engineering
      share, labelled "MIDI lane, engineering share; not evidence". The lead paused M1 at the song boundary for R-3,
      citing research ruling 15394c207. No two paid processes overlapped: P010 ended 23:46:30, M1 started 23:47:11,
      its second song ended 23:51:29, and R-3 restarted at 23:51:33. Later, M1's rest (M1c-1..10, 00:27-01:24) and
      the T1 MIDI study (to 02:44:48) ran between R-3 and R-4. R-4, R-5 and R-6 then ran back to back
      (02:44:51-06:23:07), and M2 began at 06:26.
    - **When:** 23:47:11-23:51:29, 2026-12-09.
    - **Effect on evidence:** none. MIDI songs are not RC1 entries.
    - **Ruling:** K08 as amended by the standing GO's interleave item 4 (322862a25: one MIDI batch between R blocks).
      M1 starting inside an R block's stop, not between blocks, departs from that order. Rulings §20.8 names this for
      disclosure.
    - **Status:** disclosed; no further action.

14. **rc 3 cells classified by plan status (supersedes item 6's ITT line for P010).**
    - **What happened:** the lead read `plan.status` from result.json only (09:12 EST). 18 rc 3 cells: 1 proposed
      (R3-C3-P010) and 17 refused: R-3 P017; R-4 C-low P002, P004, P007, P011, P012, P013, P015, P019, P022, P023,
      P024; R-6 P001; stage-2 c2 P001, P009, P021, P025. For the 13 supplement refusals each end check shows replay
      refused 0, dispatched without result 0, uncertain_not_resent 0, model claude-opus-5-5, no offline fallback,
      research delta equal to the wire charge, ring reserved unchanged and gap growth 0. R-4 C-low's 11 charges sum to
      1.285816 and count toward S1 and the block spend.
    - **Rule applied:** a cell is 0 under ITT only when no usable plan exists. The 17 refused cells are 0 under ITT and
      are not re-run. R3-C3-P010 has a proposed plan and a committed song; its route then failed (call 10, HTTP 503).
      Its plan is realised offline at engine seeds 1-5 in the main analysis. The route failure counts in the
      route-completion rate and in a sensitivity row as 0. Item 6's "failed under ITT, as for P022 s2" is superseded.
      P022 s2 stays operational missingness (item 7).
    - **When:** cell end times 12-09 23:46 (P010) to 12-10 05:59:50 (R-6 P001); classification 09:12, 2026-12-10.
    - **Effect on evidence:** none. Classification is fixed before any adherence value exists.
    - **Ruling:** K02 with 1386e257b; rulings §4, §2b, §20.6, §23; arm C rule 15883d90a.
    - **Status:** closed.

15. **E2 re-size lines: no block was cut.**
    - **What happened:** R-2 A-high m6 = 0.173660, so n = min(30, floor(19.77 / 0.347320)) = 30. R-4 C-low m6 =
      0.484328 and C-high m6 = 0.731684, so n = 30 for both. Every planned cell and brief was started (R-2 30 + 30; R-4
      C-low 30/30 and C-high 30/30).
    - **When:** R-2 at 23:07:05, 2026-12-09, before cell 7; R-4 at 03:02:38, 2026-12-10, before brief 7.
    - **Effect on evidence:** none.
    - **Ruling:** E2; ruling 5 of the block-check file.
    - **Status:** closed.

16. **S1 room checks and time stops: none fired.**
    - **What happened:** each R-3, R-4 and R-6 brief has an S1 line reading "-> run". The thresholds followed the rule
      (5.00 before the first medium or low brief, 10.00 before the first high brief, then 2 x the largest charged brief
      so far). For R-4 the block-wide maximum was used, the larger of the two the rule allows. Failed briefs count
      toward the maxima; none raised them. Every line ended by 06:23:07, far before the K13 stops (22:00 / 22:30 /
      23:59 EST on 2026-12-12).
    - **When:** from R-3 P001 (evening of 2026-12-09) to 06:23:07, 2026-12-10.
    - **Effect on evidence:** none.
    - **Ruling:** S1; K13; rulings §2b.
    - **Status:** closed.

17. **R-5 D1 offline rank: earlier script attempts, outputs overwritten by the final run.**
    - **What happened:** the lead's script r5-d1-rank.sh (59345eea…5670) made five runs that reached the frozen
      midigenesis_ws.exe (sha256 5d935f57…ef77, equal to the cddd8b152 manifest), all writing the same
      `R5-D2-rank/Pnnn` folders. The earlier runs logged rc 1 per brief (brief names read with CR line endings; one
      attempt also hit a Python syntax error in the lead script). The final run (08:27:51-08:27:54) ranked the other briefs
      rc 0; the briefs without an R-5 plan (list in the D1 output folders) gave rc 5 with
      `studio.validation.lab.pool_file` (empty candidates array), because they have no plan. The earlier runs' outputs
      were overwritten by the final run. Research and reserve shares were unchanged across all runs; M3 was running on
      the engineering share at the time.
    - **Disclosure line:** "D1 was run by a lead script after earlier attempts that sent nothing and whose outputs the
      final run overwrote. Pools were built per brief from the R-5 plans that exist. An rc 5 brief is recorded as 'no
      candidate'."
    - **When:** 08:26:59-08:27:54, 2026-12-10, after R-6 and after the sentinel (08:22:19).
    - **Effect on evidence:** none. lab rank is offline and deterministic and spends nothing; the §3b audit of the
      final outputs stands.
    - **Ruling:** D1; rulings §3, §3b (D1 PASS), §23 (traces). Rule for later rank runs: each attempt writes to its
      own folder.
    - **Status:** closed. The exact command line per run is still owed by the lead (§20.9 (c)).

18. **Block status, block spend and the research sentinel.**
    - **What happened:** block status from endcheck-summary.txt at MidiGenesis-out 358c4f95 (sha256
      54529eef…3b23): stage 2, R-1, R-2, R-3, R-4, R-5 and R-6 all PASS (T3). R-3's one FAIL line (R3-C3-P010, "ring
      reserved unchanged 0.130600 -> 0.147432") is allowed under amended K07. Block spend, all inside allocation: R-1
      8.584376 (21.55); R-2 6.619792 (29.66); R-3 16.867320 (46.17); R-4 28.353344 (138.51); R-5 20.195320 (49.23);
      R-6 8.354504 (23.09). Total 88.974656 (130.396822 -> 219.371478), against 308.20 + 50. Stage 1 9.235848 (share
      59.320934 -> 68.556782, equal to the wire sum; item 38). Stage 2 61.840040. For
      every block and run folder the share's rise equals the wire charged_usd sum (difference 0.000000). The lead wrote
      the sentinel (content 499.00, the cap) when R-6's end check was clean. T4 room = 499.00 - 219.371478 - 0.137250
      = 279.491272 USD (replaces 279.628522).
    - **When:** sentinel 08:22:19, 2026-12-10; spend read at 06:23 and 08:27.
    - **Effect on evidence:** none.
    - **Ruling:** K06, F4; standing GO amendment item 3; T4; rulings §2, §2b, §20.1, §20.2, §20.3.
    - **Status:** closed. The K06 per-cell check uses the wire sum or result.json `wire_log_totals.charged_usd`, never
      cells.jsonl usd, which is cumulative across resumed bench lines.

19. **E15-r3 timed out under load; attempt 4 in the quiet window.**
    - **What happened:** E15-r3 ended rc 3, outcome selfcheck_failed, reason "runner timeout" after 3 h 16 min, with
      the paid lanes running. A timeout under load is an environment failure, not a result. Attempts 1-2 were refused
      before execution (wrong_build, then dirty_tree; earlier addenda). Suggested addition to the offline-root
      disclosure line 5: "E15-r3 then timed out under load (rc 3, runner timeout); attempt 4 runs in the quiet
      window."
    - **When:** 21:44:23, 2026-12-09, to 01:00:26, 2026-12-10.
    - **Effect on evidence:** missing until attempt 4 runs.
    - **Ruling:** rulings §5 (option (a)).
    - **Status:** open. Attempt 4 runs in Sunday's quiet window with nothing else on the machine, last of its six
      entries, after E06, E29, E41, E46 and E49 (item 37). If attempt 4 fails, it is recorded not_run with its reason
      and log, counts as recorded for T6, and is not rerun in the window. The attempt count goes into E15's status
      line.

20. **E04 held, then released; its hold reason.**
    - **What happened:** the operator log gave two reasons for holding E04: "research condition d: corpus sources"
      (01:00:27) and "quiet window" (08:51:34). Condition (d) held E04 until the corpus question was decided. Deviation
      item 42 (owner "Run as frozen (Recommended)", PM session 21:44 EST 2026-12-09; main 74acb434b) decided it and
      also released the nine corpus entries held at 21:43:42. Source c needs the MG-286 corpus, which is absent, so it
      reports `not_estimable` ("MG-286 evidence absent from this checkout", e04.cpp:231-236, :694-697). The primary
      recall and sources a and b run.
    - **When:** held 01:00:27, 2026-12-10; ruled in §19 on 2026-12-10.
    - **Effect on evidence:** missing for source c only (not_estimable as the code reports it).
    - **Ruling:** deviation item 42; rulings §5, §19, §37.
    - **Status:** closed. Condition (d) lifted; E04 runs of record as frozen. The "HELD (quiet window)" line was not a
      load hold: the operator log at 08:54:41 shows the hold was the corpus condition (d). E04 runs in the normal driver
      queue, not in the quiet window (item 37). The lead adds one operator-log line citing deviation item 42.

21. **E32: frozen run not_run (analysis_error); corrected-build re-analysis (deviation item 46).**
    - **What happened:** E32-r2 ended run_failed, result not_run, reason `analysis_error: RuntimeError`, with no message
      or input line. Engineering's diagnosis (f1f4240ab on round8/e32-nonfinite) found that fold A's cross-fit
      threshold was k = +inf, a registered candidate meaning "flag nothing" (e32.cpp:506-521 at 3190b5597). The analysis
      wrote it raw to /result/primary/thresholds/A, and the canonical writer refuses a non-finite number. A backlog fix
      (round8/e32-nonfinite c268946b9) writes non-finite values as null with `k_status` "infinite" or "not_a_number"
      and changes nothing else. Byte-identity against a frozen-equivalent build was shown on five finite planted cases
      (report.json bfaf89b7…55cf). The analysis step alone was re-run on E32-r2's recorded results, hash-checked, with
      mg_evidence copied out of the Round 8 build (sha256 57769b49…aa65), with no studio call and no spend, into
      E32-r3-analysis. E32-r2 was not written. The re-analysis first ran rc 5 (fixtures missing under --root); the two
      fixture folders were then extracted from `git archive 3190b5597`, and the rerun ended rc 0. The route envelope
      a29cef8b… equals the one the frozen run recorded, so the inputs are the same bytes.
    - **When:** E32-r2 01:00:27-01:07:50, 2026-12-10; recorded not_run 08:51:34; owner "for e32 go with whats
      receommneded" (PM session, 09:22 EST); deviation item 46 appended before the run (main ca639d7ac; owner "Yes,
      append and run (Recommended)", 10:28 EST, lead session; "Yes, approve it", 10:28 EST, research session).
    - **Effect on evidence:** changed run. The RC1 record stays not_run on the frozen build. The corrected-build
      re-analysis is reported beside it, never as a frozen-build result. The primary is graded under the registered
      rule with k = +inf, not marked not_estimable.
    - **Ruling:** rulings §5, §22.2, §25, §28 (read as citing deviation item 46 at ca639d7ac, §48), §29 (and its
      correction line); deviation item 46.
    - **Status:** re-analysis done and verified by research (§29). Its result is recorded in §29 and is not restated
      here. E39 shares the E32 oracle path; E39's frozen run is not affected and is not re-analysed. The exploratory
      rerun is item 25.

22. **Rule B: offline operator lines named the paid line at entry start only.**
    - **What happened:** the operator lines for E15-r3 and E32-r2 record "concurrent paid line: room.log:21:29:37 var-a
      start", which is the paid line at or before each entry's start. E15-r3 overlapped stage 2, R-1, R-2, R-3, M0
      and M1; E32-r2 overlapped the M1c MIDI lines. Rule B is met for the start time only. From the E04 pass on,
      offline-run3.sh (sha256 b5d44dce…f1a) adds "Exx end: paid-lane last line at entry end".
    - **Disclosure line:** "For offline entries run before the E04 pass, the operator line names the paid line running
      at the entry's start only. Other paid lines that ran during the entry are listed from room.log and the MIDI run
      logs. Later entries also name the paid line at their end."
    - **When:** 2026-12-09 21:44 onward; fix from the E04 pass.
    - **Effect on evidence:** none.
    - **Ruling:** Rule B (register, "Superseded start condition"); rulings §20.9 (b), §24.
    - **Status:** closed for new entries; the per-entry overlap list for earlier entries is owed. It now also covers
      E08-E52, whose concurrency field repeats the 21:29:37 start value (item 41).

23. **Run-data backups were not pushed for about 7.7 h; E32-r2's bundle is not in the run repository.**
    - **What happened:** MidiGenesis-out commit 235d633f says that 55 automatic backups did not push.
      `rc1/offline/E32-r2/bundle.zip` (358 MB) is over GitHub's 100 MB file limit and blocked every push. The backups
      were re-made as one commit without that file. The file stays on disk and is excluded locally.
    - **When:** blocked from 01:07; backups 01:22-08:38; fixed 08:48, 2026-12-10.
    - **Effect on evidence:** none on any result. It bears on the "experiments done" item 2 (every record saved to
      MidiGenesis-out with its sha256 index).
    - **Ruling:** none yet. The final secret sweep (§19) scans this bundle inside the zip.
    - **Update (research, 2026-12-10 12:39 EST, agents-1210b/b53 §1, b83 B1):** storage route stated; item closed.
      The whole `rc1/offline/E32-r2/bundle.zip` (375,654,142 bytes, sha256
      4ff48fcd18fa7f848d90281015cbd48bdaed6e514da0eff852037b9e919e9eef, re-hashed by research 11:57 EST: equal) is
      excluded from MidiGenesis-out by `.git/info/exclude` because it is over GitHub's 100 MB file limit. Its
      byte-exact content is in git as 4 tracked parts (`bundle.zip.part-00` to `-03`, 94,371,840 x 3 + 92,538,622 =
      375,654,142 bytes), each with its sha256 in the tracked `bundle.zip.parts.sha256`; the tracked
      `bundle.zip.sha256` records the whole file's sha256, size and mtime (01:07:45 EST) and the exclusion. Rejoin:
      `cat bundle.zip.part-* > bundle.zip` in name order, then compare the whole sha256. The whole file is also kept on
      disk at its run path and in the lead's backup folder C:/GIT/MidiGenesis-evidence-large/rc1/offline/E32-r2/.
      Tracked at MidiGenesis-out 2b0788763 (sha files since 5d4fef48b; unchanged at e8e876d1a). E52-r2's bundle uses
      the same route (147,566,147 bytes, sha256 473bea03…e434, 2 parts), as do E03-r2 and E08-r2 (item 40). E32 stays
      recorded not_run (analysis_error); its record does not rest on the bundle. The MG-1031 sweep scans the whole zip
      (or the rejoined parts) inside the archive (§19).
    - **Status:** closed. Earlier (before this update): open; E32-r2's bundle needed a recorded sha256 and a stated
      storage place outside the repository, or an exclusion note. The same storage problem arose for E52-r2's bundle
      and the E03/E31 songs; those are closed (item 40).

24. **Fill-ins for the runner binary provenance addendum (line 2).**
    - **What happened:** rv2.sh sha256 `a7d15e0ca236026af05d42313564fc11dfdf98470e88cdc21f9b50656977f600`; me2.sh
      sha256 `ba8af076b4a1e26db346b4072938fba858fc19bfddf0e949ed1ee4ef8e672cbd` (`OS/runner/SHA256SUMS`, re-hashed:
      equal). Last MidiGenesis-out commit touching them: dcb10585 ("hard-coded operator log paths"). operator-binary.log
      has 118 lines (107 aisong, 8 bench, 2 spend-total, 1 preflight); every binary_sha256 equals 379ee276...1741 at
      manifest cddd8b152 (0 mismatches). The D1 binary hash is in item 17.
    - **When:** commit dcb10585, 21:07, 2026-12-09.
    - **Effect on evidence:** none.
    - **Ruling:** runner binary provenance addendum (2026-12-09).
    - **Status:** placeholders filled.

### Addendum 2026-12-10, part B: post-RC1 exploratory studies (items 25-34)

None of these lines is an RC1 entry or evidence of record. Each is labelled exploratory and never pooled with RC1.

25. **E32 exploratory rerun after the album-route fix, backlog item MG-1111 (planned).**
    - **What happened:** the album-route fix is a backlog feature under its own id (MG-1111, on round8/integ), with its
      own spec, tests and gate. A rerun after it is outcome-informed and is labelled "E32 rerun on Round 8 build <sha>
      after the album-route fix; exploratory, not RC1, not confirmatory". Before the rerun, research records in a dated
      note the build sha, the one changed step with its diff, and that every other input, registered constant
      (REUSE_RATE 0.05, MU 0.8, AUC limit, seeds, folds, fixtures) and analysis rule is unchanged. It runs offline on a
      copied-out binary, with no spend, outside quiet windows, into a new folder. Part 2 stays not run (deviations
      29/30) unless the owner decides otherwise. The §29 note first said this rerun was "not planned"; research
      corrected that note.
    - **When:** not yet run.
    - **Effect on evidence:** none on RC1. When it exists, E32 is reported in three lines (frozen not_run,
      corrected-build re-analysis, exploratory rerun); none replaces another.
    - **Ruling:** rulings §25 (ii), §29 correction line; owner, PM session, 09:22 EST.
    - **Status:** planned.

26. **MIDI lane plan16k: pair rule, a driver fault caught before running, the M5a dry-run refusal, the 75.00 bound.**
    - **What happened:**
      - Plan16k raises the plan output limit to 16000. It runs only with both `--max-tokens 16000 --plan-max-tokens
        16000`, because the budget layer would refuse a 16000 plan request under an 8192 session limit. This also
        raises the song's cumulative output limit, so it is a song configuration. Wrapper mw6 accepts only 8192/8192
        or 16000/16000.
      - The first mrun6.sh had a fallback check whose grep pattern was invalid, so the fallback could never fire.
        Research held GO until a structured check on result.json replaced it (mrun6.sh 80194a18…7f75; no-send test
        e95007f3…2773).
      - M5a's first song (lofi-1 s8) was refused at dry run: worst case 71.413790 against the per-song bound S +
        47.00. Nothing was sent. At 16000/16000 every plan16k song's worst case is about 71, so plan16k could not run
        under the 47.00 bound.
      - For plan16k only, the bound became min(S + 75.00, share cap) + 1e-6; a song with W > 75.00 is not run. The
        6.00 USD tail alarm, the credit gate with ring-gap.txt, the plan16k label, ks.sh, and no start after Sat 22:30
        EST are unchanged. New copies mw7.sh (5af71ffb…18ee8) and mrun7.sh (328b78ed…89eb) change only 47.00 to
        75.00 and their log text; research diffed both. New batches M6a and M6b; M5a stays a stopped folder.
    - **When:** §1 ~08:30; §1b, §1c later that morning; M5a refusal and §27 ~10:20 EST, 2026-12-10.
    - **Effect on evidence:** none (not evidence). M5a: nothing sent.
    - **Ruling:** rulings §1, §1b, §1c, §27 (research's own bound, reversible).
    - **Status:** plan16k songs are labelled with the setting, reported apart from the M1-M3 songs at 8192 and never
      pooled with them.

27. **T2 driver change and queue wait-check fault.**
    - **What happened:** t2run.sh pinned in protocol A8 (068667a9, cited by deviation item 43) was replaced by
      d4c04da9…c964. Two lines changed: `st()` reads spend-total with the reserve build (8555d5e46 mg_qt_tests.exe,
      re-hashed 44d35cd1…), because the frozen binary has no reserve spent field; an empty S now stops the driver
      instead of ending the study. The 10:40 false stop (0 songs, nothing sent) is kept in T2-run.log with the lead's
      explanation. Separately, three queue wait checks (t2-after-plan16k bc470f23, after-t2-chain a246b6bc,
      m6-after-chain 24cbc7c7) counted PowerShell processes in their command-line count and waited without cause. They
      now leave them out. A stale duplicate after-t2-chain was stopped by the lead (its own PID).
    - **Disclosure line:** "T2 ran with driver d4c04da9 instead of the pinned 068667a9. Only the spend read and the
      empty-spend stop changed; sends, caps, seeds, cells, block order and the 100.00 bound did not."
    - **When:** lane time lost 10:13-10:38; false stop 10:40, 2026-12-10.
    - **Effect on evidence:** none (not evidence). About 25 minutes of T2 lane time lost; no spend affected.
    - **Ruling:** rulings §30 (read-only correction; no new deviation entry needed).
    - **Status:** closed.

28. **Key-2 credit refusals on T2 rows 3-24.**
    - **What happened:** T2 rows 3-24 got HTTP 400 "credit balance is too low" on key-2, with 0 tokens, about 0.4 s
      each. ks.sh (f5c34f3d) matched only "reached your specified API usage limits", so no key switch ran and t2run.sh
      continued row by row. Rows 1-2 ended rc 0 on attempt 1. The ledger booked 0.191 USD for each refused row,
      4.20 USD in all, booked but not billed (reserve S 5.69 against about 1.48 true). The lane was paused and the
      chains stopped. This is the reverse of item 10's gap: it understates the reserve's room, so it only makes the
      100.00 bound more conservative.
    - **When:** before ~10:52 EST, 2026-12-10 (row times in T2-run.log).
    - **Effect on evidence:** changed run (rows rerun, item 30). Attempt 1 of each row stays in T2-run.log. No model
      output was produced, so no outcome was seen.
    - **Ruling:** rulings §31 (a)-(c). The ledger is not edited. The analysis reports true spend from the wire logs
      beside the booked figure, labelled "booked at worst case, refused before any token, not billed".
    - **Status:** closed. How the rows are analysed is fixed in item 45 (G2, T2-7, G5). Driver lesson for the post-run
      sweep: a run of consecutive 0-token rc 3 results should stop the driver.

29. **ks.sh match change and cap-at-spent fix; T2 restart files.**
    - **What happened:** ks.sh 3893f7aa adds the match "credit balance is too low" to `usage_limit_hit`, the same event
      class as the owner's automatic key-switch rule. `keys caps --cap-usd 0.01` is refused once a key has spent more
      (keyring.cap_below_spent), so a refused key is now capped at ceil(spent + reserved, 0.01). Key-2 was capped at
      192.42 (spent 192.399724 + reserved 0.016832). t2run.sh 611ed183 adds FROW (rows before it logged as skipped, no
      send) and SUF (attempt suffix on every row folder, so attempt 1 stays untouched). The mwt2 state was set from 24
      to 2 by hand (logged; backup t2-state.txt.bak-row24; mwt2.sh 759b4d30 unchanged). Matcher test on ks.sh 3893f7aa
      (credit 400, usage-limit 400, ok, no file, T2 row-3 attempt-1 refusal) gave the expected results.
    - **When:** before the T2 restart, ~10:55, 2026-12-10.
    - **Effect on evidence:** none (driver and key-ring settings; nothing sent).
    - **Ruling:** rulings §31 (a), §32, §32 update 3. The disclosure wording "the refused request is not resent" is
      superseded for billing refusals with 0 tokens (item 30).
    - **Status:** accepted. A driver-level mocked-400 test goes to the post-run sweep.

30. **Reruns of cells refused before any token; keys 3-5.**
    - **What happened:** under protocol A6 the row in flight at a key refusal is logged and not rerun. Owner, research
      session, ~10:52 EST, verbatim: "restart the runs with the next key, dont lose any work". Row 3's refusal was
      certain (HTTP 400 before any token, nothing billed), so rerunning it resends nothing uncertain. T2 rows 3-24 were
      rerun as the same cells (same row, brief, seed, configuration and order), attempt 2, on the next key. Key-3
      accepted T2 row 3 (dispatched 10:56:34), so key-3 is funded separately from key-2. The owner had answered "Not
      sure" about funding and chose "try key-3 once"; with key-3 working, ks.sh continues through keys 4-5
      automatically under the standing rule and stops when all refuse. Owner, PM session, ~10:56 EST (confirmed in
      the lead session 11:01 EST; time per main 1c5fcbf2a and rulings §57), verbatim (excerpt): "next time we run into our spending limit for key 3, automatically switch to key 4 and repeat the runs to not lose any
      work" (added to CLAUDE.md on main d411c809d). Reading: in every lane a cell refused by a spend or credit HTTP 400
      before any token is rerun as the same cell after the switch. A cell that failed after tokens were produced is
      still not resent. rr.sh, t1brun.sh and mrun7.sh already resume the same cell after a key switch; only t2run.sh
      needed FROW/SUF.
    - **Reported as:** 2 valid first attempts and 22 billing refusals rerun, disclosed.
    - **When:** owner 10:52; restart and key-3 dispatch 10:56:34; owner rule ~10:56, confirmed 11:01, 2026-12-10.
    - **Effect on evidence:** changed run (22 T2 cells rerun as attempt 2).
    - **Ruling:** rulings §31 (b) and §31 update, §32 and §32 updates 1-3. This replaces the protocols' "logged, not
      rerun" for spend or credit refusals before any token.
    - **Status:** in force for all lanes. Analysis of the rerun rows is fixed before any T2 row is read: a cell's
      outcome is its last attempt that reached the model (G2); rows 3-24 are read from their "-a2" folders (T2-7); cost
      is billed wire-log USD with booked-not-billed beside it (G5) (item 45).

31. **Key split for lane O.**
    - **What happened:** owner, lead session, 11:07 EST: "as recommended". O runs on key-5 only, fenced from the old
      binaries; the frozen lanes use key-3, then key-4. If key-5 runs dry, O stops, and resumes on what is left on keys
      3-4 only after the frozen lines end, rerunning the same cell. If keys 3 and 4 run dry first, the frozen lines take
      key-5, and O yields at its next song boundary with missing reason "credit: yielded to registered lines".
    - **When:** 11:07 EST, 2026-12-10 (rulings §33 time corrected from 11:13).
    - **Effect on evidence:** missing, possibly: O pairs missing for these reasons are listed with the reason and are
      not failures.
    - **Ruling:** rulings §33; §43 ruling 3.
    - **Status:** open until GO. §43 adds that the v2 binary's own key ring holds key-5 only and that the lead logs the
      ring contents before the first send (item 52). Research checks both rules in the O driver and in itemO before
      GO.

32. **Protocol O amendment O4: owner-only blind listening as limited evidence.**
    - **What happened:** owner, research session, 11:01 EST: "Yes, limited evidence"; owner, PM session, ~10:59 EST,
      verbatim: "for listening, i dont wanna spend more than 1 hour listening to songs". O3 item 1 is replaced by
      `listening-plan-owner-60min-draft.md`: one session of at most 60 minutes, the owner as the only listener (not a
      human-participant study), blind and randomised with a recorded seed, answer key outside the folder. Part A: 20
      complete F/O pairs of 45 s excerpts, at most one per brief. Part B: a 10-excerpt garbage screen, cut first if
      time runs short. Counts only, one listener's preferences; the O3 sign test is dropped; never pooled with metrics;
      never a primary outcome; no general listener claim. The recorded seeds are now fixed: 20261210 (draw) and
      20261211 (A/B order), with the packet defaults in item 47 and the O8 additions in item 48.
    - **When:** 2026-12-10, before any O send (commit 63de26bfd).
    - **Effect on evidence:** none (design fixed before any O send or listening).
    - **Ruling:** protocol O §5 amendment O4.
    - **Status:** fixed.

33. **Protocol O amendment O5: O-min arm, an exploratory tool-turn pilot.**
    - **What happened:** owner, PM session, 11:04 EST, verbatim: "Fold into O, ~$30-100 (Recommended)". O-min uses the
      same v2 binary, preset and options as O, except fewer role tool turns, on the same 20 M3 briefs x seeds 4 and 5
      (40 O vs O-min pairs). O and O-min run back to back within each pair, alternating which goes first. The F vs O
      primary is unchanged. O vs O-min is a separate contrast labelled "exploratory tool-turn pilot on development
      briefs; not RC1, not confirmatory". It is paid inside O's 300.00 cap; production batches are cut first, and
      complete O pairs take priority over O-min pairs. The 400 USD study uses fresh briefs and seeds. O4 listening
      stays F vs O.
    - **When:** 2026-12-10, before any O send (commit 053bbbb6b).
    - **Effect on evidence:** none (before any O send). Missing O-min pairs, if the cap binds, are listed with their
      reason.
    - **Ruling:** protocol O §5 amendment O5; design in `tool-use-pilot-feasibility.md` (2cd94b5e6).
    - **Status:** fixed; item 1 amended by O6. O-min is T0 (item 51), so its line carries the O6 T0 label
      "exploratory tools-off pilot on development briefs" (rulings §42). The O vs O-min pair order is fixed by O-f
      (item 45), and the order file has 80 rows (item 52).

34. **Protocol O amendment O6: O-min variant rule (tools off if ready, else 2 turns).**
    - **What happened:** owner, PM session, 11:08 EST, verbatim: "Tools off if ready, else 2". Variant T0 is
      `--role-tools off`. Variant T2 (fallback) is `--role-tool-turns 2`. O-min is T0 only if, before the first O send,
      the option is in the copied-out, identity-checked v2 binary with defaults unchanged, its no-send refusal tests
      pass, and research has given GO. Otherwise O-min is T2. Research records the choice in a dated rulings line
      before the first O send. The variant never switches once O has started. Labels: T0 "exploratory tools-off pilot
      on development briefs"; T2 keeps "exploratory tool-turn pilot".
    - **When:** 2026-12-10, before any O send (commit fe7489d06).
    - **Effect on evidence:** none (before any O send).
    - **Ruling:** protocol O §5 amendment O6 (amends O5 item 1 only).
    - **Status:** closed. Research recorded T0 on binary 65bcd68d7 at 11:38 EST (rulings §39; item 51). The T0 label
      stands as written here; §39's "tool-turn pilot" wording is superseded (rulings §42).


### Addendum 2026-12-10, part A continued: RC1 (items 35-42)

35. **Paired Newcombe interval: the stats code computes method 8 under the label "method 10"; no RC1 registered
    entry uses it.**
    - **What happened:** research checked Newcombe 1998 (Statistics in Medicine 17:2635-2650, p. 2639). Method 10 is
      method 8 with a continuity-corrected numerator of phi. The package function `paired_risk_difference`
      (scripts/experiments/stats.py:558-578) and its C++ port `pairedRiskDifference`
      (src/analysis/experiment_stats_proportion.cpp:220-242) at the frozen build 3190b5597 compute method 8 (plain
      phi) under the label "method 10". Their test (tests/r6/stats/test_effects.py:122-133) uses the same plain
      formula, so it could not catch this. The corrected numerator reproduces 17 of 18 method-10 rows of Newcombe's
      Table III; plain phi reproduces 7. `tost_paired_proportions` (stats.py:784-790) and `studio stats proportion`
      paired (studio_stats.cpp:344) inherit the label. The engineering backlog's stats oracle (round8/integ-next,
      tests/oracles/stats_methods/proportion.cpp:145-176, goldens newcombe_paired_score.json) repeats the plain
      formula under the method-10 label.
    - **RC1 scope (b18):** no RC1 registered analysis calls the function. The package lists it as not validated and
      refuses any entry that names it (validated_methods.json:332-334; stats.py:1931-1936). The paired-binary entries
      (E10, E29, E32, E50, E52) use exact McNemar. No RP-031 stage or R-1..R-6 block calls it. Paper v1's post hoc
      Newcombe intervals (docs/lab/paper/exp/posthoc_genre.py:22-40) are true method 10 and need no change.
    - **Disclosure line:** "The stats library's paired risk-difference interval computes Newcombe method 8 but is
      labelled method 10. No RC1 registered entry uses it. Research's own T1 script used the same plain-phi formula,
      so the post-RC1 T1 MIDI study's interval is the one reported interval affected; it is re-reported under method 10
      (item 43)."
    - **When:** found and ruled 11:30-11:35 EST, 2026-12-10 (rulings §36, agents-1210b/b11 and b18).
    - **Effect on evidence:** none for RC1.
    - **Ruling:** rulings §36 rulings 1 and 4; §36 update (under §38); §40. Fix is MG-1129 (post-run sweep): keep the
      existing function's numbers (frozen parity), relabel it method 8, add a separate method-10 function in Python and
      C++ with the §36 goldens, and replace the backlog stats oracle's goldens. No frozen binary or registered script is
      touched.
    - **Status:** closed for RC1. The research text corrections are done (rev-redteam-fix-log-b.md and
      r8-oracle-protocol-review-2.md, dated notes at 6530ad21b). scripts/experiments/README.md:153 is a product path
      and goes with MG-1129. The 400 USD study's oracle row stays blocked until the oracle is fixed.

36. **E52-r2: not_run by the registered validity guard; no rerun, no re-analysis.**
    - **What happened:** E52-r2 exited 7 at 11:29 EST: the run took 46 minutes, the bundle stage about 51 more. summary.json gives result_outcome not_run,
      reason "method_not_validated": the cluster bootstrap interval had fewer clusters than its validated minimum.
      Selfcheck and preflight passed; the manifest's extra `cluster_count` check is `fail`. The lead reviewed it as a
      registered method guard, not an infrastructure fault (operator log lines 38-39). Outputs are kept in
      MidiGenesis-out/rc1/offline/E52-r2 (manifest 74c70124…, plan 52f271e7…, registry b70ad7ab…).
    - **Why it is not treated like E32 (item 21):** E32 failed on a code fault in a registered method, so a corrected
      build could compute the registered analysis. E52 was stopped by the registered guard working as designed: the
      data have fewer clusters than the method's validated minimum. Any re-analysis would be a new, unregistered
      analysis.
    - **Disclosure line:** "E52 is not_run: its registered validity guard refused the cluster bootstrap because the
      data have fewer clusters than the method's validated minimum. This is a design finding (the entry was
      under-clustered for its registered method). No estimate is reported."
    - **When:** run 09:52:58 to 11:29:54 EST, 2026-12-10 (the bundle stage took about 51 min after the run ended at
      10:38:55); ruled 11:32 EST.
    - **Effect on evidence:** missing (E52 estimate, by registered rule).
    - **Ruling:** rulings §38.
    - **Status:** closed. Reported with its reason and cluster count only (the count is in the run record; §38 gives
      the reason). A redesigned entry with enough clusters is listed in the post-run backlog as a candidate for a later study.

37. **Quiet window: six entries, a no-rerun failure rule; E04 moved to the normal queue.**
    - **What happened:**
      - The quiet window holds 6 entries: E06, E29, E41, E46, E49, then E15 attempt 4.
      - E04's "HELD (quiet window)" line was not a load hold. The operator log at 08:54:41 shows the hold was the
        corpus condition (d), lifted by deviation item 42 (item 20). E04 therefore runs in the normal driver queue,
        not in the quiet window.
      - A quiet-window entry that fails is recorded not_run with its failure reason and log. It counts as recorded for
        T6 and is not rerun inside the window. A later exploratory rerun needs its own deviation entry.
      - The 15-minute MidiGenesis-out backup pauses for the quiet window and resumes after T5.
    - **When:** ruled 11:31 EST, 2026-12-10, before the window opens.
    - **Effect on evidence:** none (rule fixed before any quiet-window entry runs). A quiet-window failure, if any,
      would be missing under this rule.
    - **Ruling:** rulings §37; deviation item 42; rulings §5, §19.
    - **Status:** rule fixed. E04's placement is settled. E15 attempt 4 is still to run (item 19).

38. **RP-031 stage 1: share rise equals the wire sum, 9.235848 USD; no gap growth.**
    - **What happened:** the stage 1 wire-log sum over its eight run folders (02-ab, 03-d, 04-c-P001..P006) is
      9.235848 USD. The research share rose 59.320934 -> 68.556782, delta 9.235848, difference 0.000000 in every
      folder. The ring rose 59.097536 -> 68.333384 by the same amount, so the share-vs-ring gap stayed 0.223398
      through stage 1. 228 dispatched, 228 results, 228 ok; 0 without result, 0 uncertain not resent, 0 refused by
      cap. No truncated answer of the item 10 class and no failed-after-send request occurred. 17 results stopped at
      max_tokens but were ok with usage reported, charged at reported usage and booked by the ring, so they are not in
      item 10's class. Two runs sent no paid request: 01-connect (rc 3, keyfile.path_empty; its one transport attempt
      was the loopback LM Studio probe) and 04-c-P001 attempt 1 (rc 2 before dispatch). Both left share spent
      unchanged. Ring reserved stayed 0.130600 (the pre-stage-1 hold, item 11). Key-1 was active throughout; no switch.
    - **When:** wire span 17:34:37-18:14:50 EST, 2026-12-09; reconciled 2026-12-10.
    - **Effect on evidence:** none.
    - **Ruling:** K06; rulings §20.4, §20.5, §24; agents-1210b/b28.
    - **Status:** closed. It confirms that item 10's gap growth starts at stage 2. The XC-08 stage 1 line is filled;
      T6 item 3 no longer names stage 1 as open.

39. **Offline entries E08, E03, E31 and E52: process integrity pass.**
    - **What happened:** a read-only check (hashes and file reads, no binary run) covered the four entries' records.
      All four ran on the frozen bin-root (46 of 46 files match the cddd8b152 manifest by sha256 and size), from the
      clean run root 3b30d4a9b, with the frozen entry text, fixture set (manifest b9cc8ccd…, set e274c2e7), evidence
      registry (b70ad7ab), multiplicity registry (7b3c1117) and claim-table rules (4c3d727d). The driver binary hash
      equals the frozen value on every operator-binary line. Selfcheck build identity reads sourceCommit 3190b5597,
      Release. The outbound probe shows no endpoints and no violations; manifests carry `mock: false`, `mode:
      registered`, `of_record: true`. In each folder the journal is complete (8 records, every checksum recomputes),
      every journal output hash matches disk, the bundle agrees with disk (the one difference is the journal itself,
      whose bundled copy is a verified prefix), and the recorded-inputs index matches the manifest. The E03 and E31
      song indexes match disk with no unindexed file. E08, E03 and E31 ended rc 0, process outcome complete. E52 is a
      consistent record of a refused run (item 36).
    - **Notes, not failures:** the run-root diff against 3190b5597 is 3 provenance files only
      (evidence-build.json, freeze-env.json, qt-listing.txt). E08's 595 call timeouts are the entry's designed kill
      moments, not exclusions. E31's `deviations.md` holds 4 notes written by the frozen analyzer; they are ruled in
      item 42. Two path corrections: the frozen entry text is docs/lab/round6/experiments-r6.md and the entry hashes
      are in scripts/experiments/frozen.json.
    - **When:** entries ran 08:51:35-11:29:54 EST, 2026-12-10; checked about 11:45 EST.
    - **Effect on evidence:** none.
    - **Ruling:** none needed (check only); agents-1210b/b20.
    - **Status:** closed. E31's notes are ruled (item 42); the storage gaps are closed (item 40).

40. **E52 bundle, and E03/E31 song files, not stored in the run repository at first; now stored.**
    - **What happened:** the 11:25 MidiGenesis-out backup (78434d178) ran before E52 ended. E52-r2's bundle.zip
      (147.6 MB, sha256 473bea03…) and bundle-manifest.json were untracked; E52-r2.txt and journal.jsonl were
      modified. The bundle is over GitHub's 100 MB file limit and had no split parts or sha256 sidecar, unlike E08 and
      E03, whose bundles are split with tracked parts. Separately, the E03 and E31 song files (9,216 and 1,296 indexed
      files) existed only under the worktree rc1-exec2/out/experiments/; only their index hash was in the summary and
      in the repository.
    - **Fix (lead):** the E52-r2 bundle was split at 11:40 EST into two parts with sha256 files and pushed to
      MidiGenesis-out at b641bbc85. The exec2 entry songs were copied to MidiGenesis-out/rc1/offline/exec2-experiments
      with SHA256SUMS.txt (12,407 files).
    - **When:** found about 11:45 EST; fix reported by the lead the same day, 2026-12-10.
    - **Effect on evidence:** none on any result. It bore on "experiments done" item 2 (every record saved to
      MidiGenesis-out with its sha256 index), as item 23 does for E32-r2.
    - **Ruling:** rulings §42 (backups line).
    - **Status:** closed. E32-r2's own bundle gap (item 23) is a separate fact and stays open.

41. **Operator-log concurrency field repeated; operator log carries result values.**
    - **What happened:** every operator-log line since attempt 2 (21:37, 2026-12-09) reads "concurrent paid line:
      room.log:21:29:37 var-a start | Round 8 agents active: 6". The E08-E52 lines (31-37) repeat it unchanged, so it
      likely does not show the load at run time. The same lines also print each entry's result field next to the
      process fields.
    - **Disclosure line:** "The operator log's concurrency field repeats one start-time value for entries run on
      2026-12-10. The paid lines that ran during each entry are taken from room.log and the MIDI run logs, not from that
      field."
    - **When:** 2026-12-09 21:37 onward.
    - **Effect on evidence:** none. No integrity check uses the field.
    - **Ruling:** Rule B (register); rulings §24 (item 22).
    - **Status:** open, joined to item 22's owed per-entry overlap list, which now also covers E08-E52. Reader rule:
      outcome-blind readers use the `Exx.txt` process fields, not operator-log lines 31-37.

42. **E31: analyzer notes and exits ruled (two minor deviations, one material deviation); C18 not evaluated in RC1.**
    - **What happened:** E31's 4 notes in `deviations.md` are written by the frozen analyzer
      (tools/evidence/entries/e31.cpp:42-52 at 3190b5597), so they were fixed before the run. Research ruled them
      outcome-blind (agents-1210b/b33):
      1. Briefs built from the 24 songs: **minor deviation, disclosed.** Neighbouring briefs share 5 of 6 songs, so
         the 24 units are not independent albums; the entry's power text does not say this.
      2. How arms A, B and C are realised: **accepted as registered.** Disclosed: A's conformance and duplicate
         secondaries come from the loop's own checks; B and C use the album commands.
      3. B equals C by construction: **material deviation, disclosed.** The run cannot produce the registered B vs C
         ("shared bible vs independent songs") number, and arm C also has a bible. The paper must not report it as
         "no shared-bible effect". It was declared before the run (readiness matrix line 35).
      4. Exports for listening only: **accepted as registered**; they feed no metric.
    - **Exit 2 (216 calls):** these are `studio album links` (`studio.usage.unknown_command`), expected by design (the
      analyzer's BLOCKER constant; readiness matrix "Primary not_estimable"). The primary and the link-based
      secondaries have no source on this build.
    - **Exit 5 (72 calls), second minor deviation:** these are arm A's `studio auto log` (`orch.auto.run_unknown`).
      The cause is the entry script, not the product: scripts/experiments/e31/analysis.py:75 passes `auto album`'s
      `log_run` (a decision-log index) to `auto log --run`, which looks up branch `auto/run-N`, while `auto album`
      creates only `auto-album/run-N`. The product has no way to read an album run's log. It was on record before the
      freeze (fixture tests/evidence/entries/e31/real/auto_log.json, b0e55ed88, 12-07; round7/equivalence/e31.md:64)
      but was not carried into the entry text, the readiness matrix or the deviation log. E31 is the only entry that
      calls `auto log` after `auto album`; E29's use is correct. Arm A's order-percentile secondary has no source in
      any cell. No exclusion follows and no rerun is made.
    - **Other design facts disclosed (rulings §46):** the frozen analyzer writes the within-album diversity check (A
      vs C) as `not_estimable` by design (e31.cpp:495-496). B's bible holds only the key set and tempo band
      (e31.cpp:48-49). The E31 summary writes A's order percentile and A's `relations_pass` through `meanOr0`, which
      gives 0 when an arm has no values (e31.cpp:326-329, 461, 488-490); these are reported as "no source", never as 0,
      citing the per-cell `orders.json` nulls. E31 is the only member of C18-R2's Holm family, so p = 1 there and last
      at round level (m stays 17); no other entry's adjusted p changes. experiments-r6.md:565 says Holm for
      secondaries where the registry says BH; the registry governs (frozen text not edited).
    - **Disclosure line:** "E31's primary and its link-based secondaries have no source on the frozen build (the
      album links command does not exist there), as declared before the run; E31 keeps p = 1 in its Holm family.
      Arm A's order-percentile secondary has no source in any cell, because the entry script passed the wrong run
      reference to `auto log`, a fault on record before the freeze (minor deviation). Neighbouring briefs share 5 of 6
      songs (minor deviation). Arms B and C are equal by construction, so the registered B vs C contrast cannot be
      computed (material deviation). Claim C18 is not evaluated in RC1."
    - **When:** E31 ran on 2026-12-10 within 08:51:35-11:29:54 EST (item 39); notes ruled 11:42 EST (f018dd0a5); paper
      use 11:46 EST (9cc1ed6d4); exit 5 ruled 11:47 EST (a6462227f).
    - **Effect on evidence:** missing (E31 primary, its link-based secondaries, arm A's order-percentile secondary,
      the within-album diversity check, and the registered B vs C contrast; C18 has no RC1 test). Exclusions 0 is
      correct: the registered rule excludes only crashes and timeouts.
    - **Ruling:** rulings §42, §46, §48 (meanOr0 backlog), §49; agents-1210b/b33, b38.
    - **Status:** closed. Backlog follow-ups: a product id so `auto log` can address an album run (own test), a
      separate entry id for a new E31 version that uses it, and the `meanOr0` fix (lead's backlog). C18 wording
      changes go with the post-run manuscript pass (b7).


### Addendum 2026-12-10, part B continued: post-RC1 exploratory studies (items 43-57)

None of these lines is an RC1 entry or evidence of record. Each is labelled exploratory and never pooled with RC1.

43. **T1 MIDI study interval re-reported under true Newcombe method 10.**
    - **What happened:** T1 (exploratory, not evidence) registered method 10 (midi-lane-studies-protocol.md:39-40;
      t1-report.md:28), but research's own script computed it with plain phi, which is method 8 (item 35). The first
      report's lower limit also carried a double rounding. Research recomputed T1 under method 10 at 90%, with method
      8 beside it. The cited protocols are read the same way (rulings §40): N1, the MIDI-lane protocol's "method 10"
      is true method 10; N2, the T1b protocol's interval uses the corrected phi, its script is checked first against
      the §36 goldens, and decision rule (b) is read on the method-10 interval; N3, the RR protocol's quoted T1
      interval (line 26) is method 8, and the RR-1 criterion and the pooled T1 + RR-1 estimate are read on method 10;
      N4, older dated working notes that say "method 10" are read as true method 10 and are not rewritten. No cited
      protocol file was edited.
    - **Disclosure line:** "T1's interval was first reported under method 8 labelled method 10. It is re-reported under
      method 10 (rulings §36 ruling 3). The T1 verdicts are unchanged."
    - **When:** T1 first reported 08:27 EST (4030b3f67; follow-up 2d3384181, 08:29); ruled 11:30 EST; protocol notes 11:40 EST
      (fed116b43); t1-report.md corrected with a dated note 11:42 EST (6530ad21b), 2026-12-10.
    - **Effect on evidence:** changed run (re-analysis of the same T1 data; nothing re-sent). Not RC1.
    - **Ruling:** rulings §36 rulings 2-3; §36 update; §40 N1-N4. All post-RC1 analyses (T1b, RR, O, the 400 USD
      study) use true method 10, with method 8 beside it as a sensitivity row.
    - **Status:** closed. The method-10 and method-8 limits are in §36 ruling 3 and t1-report.md and are not restated
      here.

44. **Protocol O amendment O7: which Newcombe method.**
    - **What happened:** "method 10" in protocol O §2, §5 and O5 item 3 means Newcombe's method 10 (Wilson score limits
      combined through the continuity-corrected phi), with method 8 beside it as a sensitivity row. This covers the F
      vs O primary and the O vs O-min contrast. The product's `paired_risk_difference` and `studio stats proportion`
      paired are not used for these intervals. Research computes both intervals with its own script and checks it
      first against the §36 goldens. No other part of the protocol changes.
    - **When:** 11:40 EST, 2026-12-10 (fed116b43), before any O send and before O's protocol sha is pinned in its
      deviation entry.
    - **Effect on evidence:** none (before any O send). The O driver computes no intervals, so no paid tooling depends
      on MG-1129.
    - **Ruling:** protocol O §5 amendment O7; rulings §36; b26 P8.
    - **Status:** fixed.

45. **Pre-outcome analysis rulings for T1b, T2, RR and O.**
    - **What happened:** before any T1b, T2, RR or O outcome was read, research adopted b4's defaults, with G1 settled
      by §36:
      - **General:** a cell's outcome is its last attempt that reached the model, deduped on (line, arm, prompt or
        brief, seed) (G2). "Provider-refused" means refused before any answer and not successfully rerun; failures
        after an answer are outcomes (G3). A cap or budget refusal mid-cell is operational missingness, excluded from
        the primary and counted failed in a sensitivity row; T2's `budget.tokens` refusals stay outcomes under A4 (G4).
        Cost is billed wire-log USD, with booked-not-billed beside it (G5).
      - **T1b:** the 5% threshold rounds down (as T1's A2). Scope is all run medium cells, with a complete-pairs row;
        0 accepted cells at a limit is "not estimable" and fails (c).
      - **T2:** blocks with 0 role loops count for the tokens estimand only; a complete block has all 4 rows with an
        analysable final attempt; a route failure after tokens is a failed outcome; tolerance floor(2n/24); bootstrap
        with Python `random.Random(20261209)`, `choices` over blocks, nearest-rank percentiles, and [0, 0] does not
        exclude 0; rows 3-24 are read from their "-a2" folders (T2-7).
      - **RR:** RR-1's verdict is the replication criterion only. Pooled T1 + RR-1 is reported with a method-10
        interval and no verdict. The sample map is fixed (A 6-7 = RR-1 direct, B 6-7 = RR-2, C4 = RR-3, C5 = RR-5,
        D3 = RR-4).
      - **O:** the T0/T2 line is written before the first O send (O-a; item 51). A transport failure after tokens is
        "not complete", with a sensitivity row excluding those pairs (O-b). Complete means rc 0, a committed song and an
        indexed .mid (O-d). §33 yields and key-5 stops are missing reasons, not failures (O-e). Pairs are numbered 1-40
        in fixed brief order, seed 4 before seed 5; odd pairs run O first, even pairs O-min first, and the pinned order
        file must match (O-f; item 52). Listening seeds are fixed (O-h; item 47).
      - **T1b and RR-1 script choices (rulings §45, b31, no row read):** "reached the model" (G2) means input plus
        output tokens above 0, as for T2. A sent request with 0 output tokens and a provider or transport code is
        provider-refused (G3); a provider failure after output tokens is an outcome. T1b rule (a) counts only the @12
        medium cells that reached the model. If no @12 cell reached the model, rule (a) does not hold vacuously: the
        verdict is "not estimable at 12", with the reason; if rule (c) cannot be computed because billed USD is
        missing, the verdict is "not estimable at 12: billed USD not given". "No gain per USD shown at 12" is used only
        when a cost ratio was computed and is above 1.25. Rule (c) and every G5 figure use billed USD from the wire logs, passed per line; the
        cells.jsonl `usd` fallback is reported only as a labelled sensitivity ("not G5"). RR-1 per-arm USD is the sum
        of that arm's wire-log request charges.
    - **Disclosure line:** "Before these rulings research had seen only the two aggregates already disclosed in §27 and
      O1 (b4)."
    - **When:** recorded 11:27 EST (fc202eee4); T1b and RR-1 script choices 11:45 EST (867d88390) and addendum 11:47
      EST (813109f3c), 2026-12-10.
    - **Effect on evidence:** none (rules fixed before outcomes).
    - **Ruling:** rulings §34 (G1 by §36; method 10 per item 43); §45 and its addendum under §49.
    - **Status:** fixed. These rules settle how item 30's attempt-2 cells are analysed (G2, T2-7, G5).

46. **T2 field mapping and reduced-cap rule fixed before any T2 row was read; a later commit-flag glimpse.**
    - **What happened:** from the lead's map of real_validation.cpp at 8555d5e46, research fixed: role loops =
      `generation.tool_loops` (the lead then confirmed `generation.tool_loops_durable` is a subset, so the denominator
      is `tool_loops` alone); failed loops = entries in `generation.tool_loop_failures[]` with code
      `response.tool_input`, `response.truncated`, `tool.loop_limit` or `budget.tokens`, each counted once; h = count of
      `tool.loop_limit` entries; approved proposals = `generation.proposals.approved`; completed song =
      `final.committed` true; USD = `wire_log_totals.charged_usd`; plan validity = `plan.status` and `plan.real_path`.
      Not recorded and so not reported: turns per role loop, a successful loop's outcome, role per send and a
      budget.tokens counter.
    - **Reduced caps (corrected by §41):** reduced caps are not in result.json; they are counted from wire-log
      dispatch lines. §35 as first written counted every dispatch below the cell's `role_max_tokens`. That would have
      marked the fixed role literals (lead composer 1024, critic 800 and the others, kept by A4) as failures in the 1500
      cells although no session total ran low. The corrected rule: a dispatch is a reduced cap only when its
      `max_tokens` is not one of the values the request would carry with a full session (the plan limit, the cell's
      `role_max_tokens`, the run's `max_tokens`, and each role literal in role.cpp at 8555d5e46 computed through
      min(literal, max(maxOutputTokens, roleMaxTokens)) for that cell). The script reads the literals from the source
      once and lists them. Reduced caps are added to the numerator with f capped at 1 (primary) and left out in a
      sensitivity row; per-cell lists of below-cap dispatch values are still printed.
    - **Commit-flag glimpse:** at about 11:35 EST a song-keeping check (b23) read `final.committed` on T2 rows while T2
      was running, so research learned per-attempt commit counts, a T2 secondary. The field map and denominator were
      fixed before this. The §41 correction came after it; it is a code-reading fix (role.cpp), made with no T2 row
      read, and does not use the commit flag.
    - **Disclosure line:** "During T2, a song-keeping check read the per-row commit flag, so research saw per-attempt
      commit counts (a T2 secondary) before the analysis. The T2 field rules were fixed earlier. One later correction
      (which dispatches count as reduced caps) was made from the source code, with no T2 row read."
    - **When:** map ruled 11:29 EST; denominator settled 11:31-11:32 EST; glimpse note 11:35 EST; reduced-cap rule
      corrected 11:41 EST (d64ed86e0), 2026-12-10.
    - **Effect on evidence:** none.
    - **Ruling:** rulings §34 T2-4, §35, §35 update (under §37), §35 note (under §38), §41; agents-1210b/b27. The five
      observability items named in §35 and `--plan-max-tokens` in result.json go to MG-1128.
    - **Status:** closed.

47. **Listening packet defaults (protocol O amendment O4).**
    - **What happened:** research confirmed b5's packet defaults. The draw seed is 20261210 and the A/B order seed is
      20261211. Part B's garbage-screen pool leaves out O comparison and O-min songs. Loudness is matched by RMS (-23
      dBFS, -1 dBFS peak ceiling), not LUFS. Short material is padded with silence; the excerpt start is never moved
      earlier. The renderer is FluidSynth with FluidR3_GM; the oscillator is used only by a dated ruling and only for a
      whole packet. MG-500 A/B alignment and MG-632's inferential ranking are not used.
    - **When:** 11:27 EST, 2026-12-10, before any listening packet was built.
    - **Effect on evidence:** none.
    - **Ruling:** rulings §34 O-h and packet-defaults line; protocol O §5 amendment O4 (item 32).
    - **Seed scope (rulings §44):** the second seed (20261211) covers side assignment within each pair, presentation
      order and the blind file codes. The first seed (20261210) covers only the draw of songs.
    - **Status:** fixed. Packet tooling is an engineering hand-off (b5). O8 adds details (item 48).

48. **Protocol O amendment O8: listening details from the literature check.**
    - **What happened:** O4 stays as written, with six additions that change no count, pair or draw: a 15 ms linear
      fade-in beside the 1 s fade-out; the BS.1770 integrated loudness (LUFS) of each excerpt logged in the key after
      RMS matching, with pairs more than 1 LU apart flagged in the report and not re-matched; the section of the 30%
      start recorded for both sides of each pair (from the song's own section map); a time stamp per trial, with Part A
      counts also reported for the first and second ten trials, descriptively; a 1-2 minute pause between parts A and
      B, and "no preference" stated as a valid answer; and the report table and limitation wording committed before the
      session. Not adopted: repeated swapped pairs and a synthetic garbage anchor (they would add trials to a fixed 60
      minutes).
    - **When:** 11:40 EST, 2026-12-10 (fed116b43), before any O send and before the listening packet is drawn.
    - **Effect on evidence:** none.
    - **Ruling:** protocol O §5 amendment O8; agents-1210b/b25, b43; rulings §44, §50.
    - **Status:** fixed. Rulings §44: the BS.1770 loudness method must be checked against the primary text (ITU-R
      BS.1770-5 Annex 1) and recorded in the source register before the tool is built. §50 (agents-1210b/b43) found b36's
      method matches BS.1770-5 Annex 1 and cleared the 48 kHz coefficient test; LUFS stays a logged guard only, never
      a matching step.

49. **Protocol O form guard: stated-form rules fixed from the brief texts.**
    - **What happened:** no code implements the form guard; it exists only in protocol O's wording and only reports.
      Before any O song is read, research fixed a per-brief stated-form table from the brief texts
      (m-batch-briefs-v1.txt, sha256 76e4d18c…6994; table in b12) and three rules: (1) the five ambiguous rows keep
      their ranges (pop-1 8-9, latin-1 5-6, jazz-1 3-4, chiptune-1 4 or more, gospel-1 4-5), and a count inside the
      range is "within"; (2) length uses the run option `--duration 180` with ±20% (144-216 s), measured to the last
      note end; (3) sections are scored by count only, not label or order. Key, tempo and metre are checked exactly as
      stated; trap-1's "half-time feel" is 4/4.
    - **When:** 11:29 EST, 2026-12-10, before any O send.
    - **Effect on evidence:** none.
    - **Ruling:** rulings §34 O-g and its form-guard line.
    - **Status:** fixed.

50. **O-c: no 0-token billing refusal among the M3 (F arm) cells.**
    - **What happened:** the lead scanned M3-run.log (95 lines) and all 40 M3 result.json files. None holds a credit,
      usage-limit or billing refusal. The only failure codes are provider.max_tokens and response.truncated. The rc 3
      stops are plan refusals or max-token stops after tokens were produced. No F cell becomes operational
      missingness under O-c.
    - **When:** 11:28 EST, 2026-12-10.
    - **Effect on evidence:** none.
    - **Ruling:** rulings §34 O-c result. The plan-token fix is backlog item MG-1128 (citing 7c01540bd).
    - **Status:** closed.

51. **O-min = T0 (`--role-tools off`) on binary 65bcd68d7, recorded before any O send.**
    - **What happened:** research reviewed branch chore/reserve-role-tools-off, head 65bcd68d7 on a5e6992e2 (one
      commit, two files), reading the full real_validation.cpp diff. With tools off, each role asks in one plain request
      with no tool loop. Invalid values, off combined with role tool turns, use on any command but aisong, and a resume
      with the other value all exit 2 with nothing written or sent. Off records `role_tools: "off"` and
      role_tool_turns 0. O6's three conditions held: (a) identity report 63/63 files identical between a5e6992e2 and
      65bcd68d7, and the copied-out mg_qt_tests.exe has sha256 128b46a9…1dfa
      (MidiGenesis-out/reserve-build/v2-tools-off-65bcd68d7/release); (b) `TestRealValidationConnect::reserveRoleToolsOff`
      passes, and the targeted ctest ran 358/358 passed; (c) research GO.
    - **Condition, now resolved (rulings §47):** §39 required a new identity report, copy-out and re-check if the
      base-build check added commits to a5e6992e2, with a T2 fallback if it failed. The lead's check added no commits.
      The quality files match byte for byte and defaults identity against 8555d5e46 is 77/77. Its one test failure
      (`cli.r6_studio_client_cli_parity` e057) also occurs on 8555d5e46, comes from long Windows working paths
      (`ws.archive.io`, archive_container.cpp:291) and does not touch aisong; it is a separate backlog fix. No fullsong
      ran. O and O-min use the single binary 65bcd68d7, O-min stays T0, and the a5e6992e2 copy is kept for reference
      only. The choice never switches once O has started.
    - **Label (rulings §42):** O6 item 4 governs. The O-min line is labelled "exploratory tools-off pilot on
      development briefs". §39's "exploratory tool-turn pilot" wording is superseded.
    - **Report caveat:** each role's user turn can differ between arms because the songs develop differently; system
      prompts are byte-identical up to the tool guidance. The contrast is "tools offered (with loops) vs one plain turn
      per role", and calls per song are reported beside it.
    - **When:** 11:38 EST, 2026-12-10 (c21390feb), before any O send; label settled 11:42 EST (f018dd0a5); base-build
      re-check recorded 11:46 EST (da4688758).
    - **Effect on evidence:** none (before any O send).
    - **Ruling:** rulings §39, §42, §47; protocol O §5 amendment O6; rulings §34 O-a.
    - **Status:** closed.

52. **Protocol O: eight run-file questions ruled before GO.**
    - **What happened:** with no O outcome in existence, research ruled the lead's run-file questions (agents-1210b/b30):
      1. Preset: "the documented model maximum v2 accepts" is read from v2's own ranges: `--role-max-tokens 4096`,
         `--session-output-tokens 65536`, `--role-tool-turns 32`, `--aisong-repairs 5`. Any `budget.tokens` refusal or
         reduced cap is reported per arm.
      2. Plan tokens: the plan limit stays as in M3's logged command ("no other option changes"). O3 item 3 still
         reports plan length against 8192. The plan-limit question belongs to plan16k (M6a/M6b) and MG-1128, not O.
      3. Keys: the v2 binary's own key ring holds key-5 only, so O cannot draw on keys 3-4 except through §33's marker
         that the frozen lines have ended. The lead documents the ring contents in the run log before the first send.
      4. Share: O spends from its own named share on the v2 ring, so S - S0 is O's spend alone; if that is not
         possible, O's spend is the sum of its own wire logs and the bound uses that sum.
      5. Label: as item 51.
      6. The 6.00 USD GO file name carries the arm: `O-GO-<brief>-s<seed>-<arm>` (arm O or Omin).
      7. Reruns: a refusal before any token is rerun as the same cell in a fresh `-a2` folder (§32). A refusal after
         answered calls is never resent; on resume that song continues from its checkpoint with no resend of answered
         or uncertain requests.
      8. Cap priority: the order file runs as fixed. Before each O-min song the driver checks that the headroom under
         S0 + 300.00, after that song's W, still covers the W of every remaining O song. If not, the remaining O-min
         songs are skipped (missing reason "cap priority for O") and the remaining O songs run.
      - Counts: 40 O songs and 40 O-min songs, so the order file has 80 rows. Its expected LF sha256 is
        6411c6e30ae2a589acdca21ddb7609fff3afe7d20145829d157364fcb1e7ef80; the lead's file must match.
      - Lane check: the O driver watches only its own recorded PIDs, never any process that merely uses the reserve
        build or r6-evidence.
    - **When:** 11:42 EST, 2026-12-10 (c85a22b65), before any O send.
    - **Effect on evidence:** none (before any O send). O-min songs skipped for cap priority are missing with that
      reason (as item 33).
    - **Ruling:** rulings §43; §32, §33; protocol O §5.
    - **Status:** fixed. The pre-GO checks are open (see the open list): ring contents logged, order file sha match,
      and research's check of both key-split rules in the O driver and itemO (item 31).

53. **T2 closed at the 6 launched blocks (24 of 96 planned rows); no extension.**
    - **What happened:** the queue script launched `t2run.sh 1 6` (blocks 1..6), and every start and END line says
      "blocks 1..6". No cap stop, time stop or alarm fired. The protocol plans 24 blocks (96 songs). The lead reported
      "T2 is complete", and research ran the registered analysis (rulings §55) on the 6 launched blocks. Only then did
      research learn that the block range had been set at launch. The range was fixed in the launch command before any
      T2 result existed, so the sample was not chosen by outcome, but research had already read the 6-block result.
    - **Disclosure line:** "T2 ran 24 of its 96 planned rows; the block range was set at launch. The order of events
      was: the lead's 'complete' report, research's read of the result, then the block-range fact. T2 was closed at 6
      blocks and not extended, because adding blocks after the read would be an outcome-informed extension."
    - **When:** T2 END 11:49:52 EST; analysis recorded 11:56 EST (7388ec987); ruling 11:58 EST (d18586c67), 2026-12-10.
    - **Effect on evidence:** reduced sample (24 of 96 planned rows). Exploratory, not RC1, never pooled with RC1.
    - **Ruling:** rulings §56; §55 is the final T2 report. Lesson: a batch report states the planned block range beside
      "complete", and research checks the row count against the protocol before reading a line (b40 L22 group).
    - **Status:** closed.

54. **RR-1 seed split approved by the owner; an agent displayed six offline entries' outcome field.**
    - **What happened:** (a) RR-1's whole-bench dry run was refused before any send (worst case above the research
      share's room; nothing sent). Research ruled a split by seed, RR-1a `--seeds 31` then RR-1b `--seeds 32`, with
      every other option, the cells, the estimand, the pairs, the analysis and the 150.00 cap unchanged (rulings §52).
      Owner, research session, 11:57 EST, verbatim: "yes, approve the RR-1 seed split". RR-1a and RR-1b run once the
      lead's dated deviation note with the new driver sha is appended. (b) While gathering process fields for the T6
      snapshot, a research agent (b49) displayed the `result_outcome` field of six finished registered offline entries
      (E02, E03, E08, E17, E31, E42). Their analysis was frozen before they ran, so no rule can follow from it. The
      values are not reproduced anywhere and the research lead has not seen them. Briefs that read status files now
      exclude `result_outcome`/`result`.
    - **Disclosure line:** "RR-1 runs as two seed lines (31, then 32) after its whole-bench dry run was refused before
      any send; the owner approved the split. During a status snapshot, a research agent displayed the outcome field of
      six frozen offline entries; the values were not reproduced and not seen by the research lead."
    - **When:** split ruled 11:52 EST (47df8d342); owner approval 11:57 EST (4fd7d28ac); glimpse at the 11:49 EST
      snapshot, recorded 11:53 EST (3aee0fd16), 2026-12-10.
    - **Effect on evidence:** (a) changed run order only (seed 31 first, then seed 32), before any RR send; (b) none.
    - **Ruling:** rulings §52 and its §55 approval line; rulings §53 (agent glimpse).
    - **Status:** closed. The lead's dated deviation note (new driver sha, the split, rulings §52) is a precondition of
      the first RR send under §52, not a register open item.

55. **A second agent glimpse: cells.jsonl `status` values and a role-result token.**
    - **What happened:** while collecting process fields for the block tallies, a research agent (b62) tallied the
      cells.jsonl `"status"` values in six paid folders (R1-B2B4, its seg1 copy, R2-A-low, R2-A-high-n6, R2-A-high,
      R5-D2). It also saw the "S2 truncated/failed role results" token on aisong end lines. Neither the counts nor the
      token were recorded or used, and the research lead has not seen them. cells.jsonl `"status"` is not a process
      field.
    - **Disclosure line:** "While collecting process fields, a research agent tallied the per-cell status values of six
      paid folders and saw a role-result token on song end lines; neither was recorded or used, and the research lead
      has not seen them."
    - **When:** ruling 12:06 EST (1eb1ad657), 2026-12-10.
    - **Effect on evidence:** none. No rule changed after it.
    - **Ruling:** rulings §65 (glimpse); alongside rulings §53 (item 54 (b)).
    - **Status:** closed. Briefs now exclude cells.jsonl `status` and any role-result token, beside `result` and
      `result_outcome`.

56. **Silent offline fallback after a truncated role answer.**
    - **What happened:** at 3190b5597, role.cpp:422 refuses a reply that stopped at max_tokens. The specialist then
      falls back to the offline generator without saying so (specialist_util.cpp:161-163), and the song still ends
      rc 0. A song recorded as model-written can therefore contain offline-generated parts, and no field records which.
      This applies to RC1's paid lines (RP-031, R-1..R-6) as well as the post-RC1 lines; it is filed here in sequence.
    - **Disclosure line:** "When a role answer was cut at the token limit, the product silently used its offline
      generator for that part, so songs recorded as model-written may contain offline parts. Each line reports its
      count of truncated role answers beside its result."
    - **When:** lead fact and ruling 12:14 EST (6a715d265), 2026-12-10.
    - **Effect on evidence:** measurement limit for every paid line that counts or scores model output (RP-031,
      R-1..R-6, the MIDI lane, T1/T1b/T2, RR, O). No result is reclassified now. At T6 each line reports its count of
      truncated role answers as a process field, with "includes offline fallback parts where roles were truncated"
      (see item 10 for the RC1 truncation records).
    - **Ruling:** rulings §70.
    - **Status:** open. Per-line counts at T6; the per-role fallback count and an "all roles model-written" flag are
      needed before the 400 USD study (b70 part 4 §5); the silent fallback goes to engineering as a product defect.
    - **Update 2026-12-11 (lead code trace, review/discovery tcrit/tcrit-evidence-001.md, relayed by the PM):** notes
      are compiled offline from the plan before any role runs. The fallback discards the truncated role's model
      contribution (commentary, critic diff or proposal) and the role falls back to Offline; it does not replace notes.
      The narrower disclosure line: "When a role answer was cut at the token limit, that role's model contribution
      (commentary, critique or proposal) was silently discarded and the role fell back to its offline behaviour; the
      notes, compiled from the plan, were not replaced." Note-level metrics are unaffected; role and critique
      measures stay limited.
    - **Update 2026-12-12 (rulings §186, xc13-role-truncation.md):** counted for RP-031 arms C and C2, R-3, R-4 and R-6.
      Disclosure line: "In 128 of the 146 songs at least one role answer was cut at the token limit and discarded without
      notice. These answers are comments and change no notes. All note edits after the plan come from offline rules, not
      from the model." This replaces the earlier lines for these lanes.

57. **E44 not_run of record; owner-approved analysis-only rerun.**
    - **What happened:** E44 (an RC1 offline census entry, filed here in sequence) ended with runner exit 7, not_run,
      analysis_error (operator.log 12:11:51). The 491 recorded matrix calls and the gate (seq 492) exited 0. `entry
      analyze` (seq 493) hit the runner's 900 s bound under load, with the M6b paid line and 6 Round 8 agents running.
      Research recommended an analysis-only rerun on the recorded calls, as for E32-r3 (deviation item 46). Owner,
      research session, about 12:13 EST, verbatim: "Yes, rerun it (Recommended)".
    - **Disclosure line:** "E44 is not_run of record: its analysis step timed out at the 900 s bound under load. An
      analysis-only rerun on the recorded calls, with the identical command and bound, was approved by the owner and
      is reported beside the not_run, never in its place."
    - **When:** not_run 12:11:51 EST; ruling 12:13 EST (8f87d42c1); owner approval about 12:13 EST (ee18fa352, time
      corrected in 74fb36f0c), 2026-12-10.
    - **Effect on evidence:** E44 stays not_run of record. It is not one of the 17 primaries, so no Holm term changes.
      The rerun uses the frozen 3190b5597 mg_evidence (copied out, hash-checked), the identical registered command and
      900 s bound, a new folder `E44-r2-analysis`, no studio call and no spend, at a low-load moment and never inside
      the quiet window. A second timeout is reported as is; no longer bound is tried without a new ruling.
    - **Ruling:** rulings §69 and its owner-approval line.
    - **Status:** open. The rerun waits for the lead's deviation item with the owner's words and research GO on the
      exact command line.


### Still open after this addendum (2026-12-10, about 12:05 EST)

Carried from b8:
1. Run# and request ids of the 6 stage-2 truncated answers, from the stage-2 wire logs (item 10).
2. D1 exact command line per run (item 17; rulings §20.9 (c)).
3. Per-entry overlap list of paid lines for offline entries run before the E04 pass, now also for E08-E52 (items 22,
   41).
4. ~~E32-r2 bundle.zip sha256 and storage place outside the repository, or an exclusion note (item 23).~~ Closed
   2026-12-10 (item 23 update, agents-1210b/b53 §1): sha256 in the tracked index, whole file excluded, content
   tracked as 4 hashed parts, on-disk copies named.
5. E15 attempt 4, last in the quiet window (items 19, 37).
6. Request times of the T2 rows 3-24 refusals, from T2-run.log (item 28); and, per rulings §50 (b41), each T2 run's
   starting key, folder suffix and the MIDI batch beside each block, from the lead's process records (otherwise
   "unknown"). The §50 part is closed: the lead supplied the §50 table at about 11:55 EST (rulings §55). The request
   times stay open.

New:
7. Protocol O pre-GO checks (rulings §43, §51): no stray O-* file before the first send, ring contents logged, order
   file sha256 match, and research's check of both key-split rules in the O driver and itemO (items 31, 52).
9. MG-1129 (post-run sweep): relabel method 8, add method 10 with the §36 goldens, replace the backlog stats oracle's
   goldens, fix the inherited labels and scripts/experiments/README.md:153; the 400 USD study's oracle row stays
   blocked until then (item 35).
10. Silent offline fallback after truncated role answers (item 56, rulings §70): per-line truncated-role counts are
    reported beside each paid line's result at T6; MG-1141 lands before the 400 USD study.
11. E44 analysis-only rerun (item 57, rulings §69, §71): deviation item 49 with the owner's words, then the run and
    its report beside the frozen not_run.

Tracked in the engineering backlog, not counted here: the `auto log` album-run product id and the new E31 entry id, the
e31.cpp `meanOr0` fix (item 42), the e057 long-path test failure (item 51), and MG-1128 (item 46).

Closed by this merge: b8 open 5 (E04 part) and 6 (O-min choice); b32's new items 1 (E31 notes, §42; exit 5, §49),
2 (storage, item 40), 3 (research text corrections done at 6530ad21b; README:153 moved to open 9) and 4 (O-min label,
§42); the T1 re-report (item 43); the O-min base-build condition (item 51, §47); and new open 8, the BS.1770 method check
(rulings §50, agents-1210b/b43; the source-register entries are applied with the listening tool's MG id).

**Count:** items 7-57 (51 items: Part A 26, items 7-24 and 35-42; Part B 25, items 25-34 and 43-57; items 56 and
57 also concern RC1 entries and are filed in Part B in sequence). Open: 9 (5 carried from b8, 4 new: 7, 9, 10, 11; open 4 closed by the item 23 update, open 8 closed by
§50).
