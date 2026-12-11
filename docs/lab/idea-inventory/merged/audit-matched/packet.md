# Matched audit packet v2 (blinded)

This packet is for one reviewer working alone. Each block shows a source passage and every candidate ledger item that could cover it. Who mapped the passage, and how, is not shown; the answer key is sealed and kept separately.

## Instructions

1. Read the source passage. Lines marked `>` are the cited lines; unmarked lines are up to 3 lines of context. A block shows at most 40 lines (`[passage cut at 40 lines]` marks a cut), and lines longer than 1200 characters are cut.
2. Decide what the passage asks for: one or more concrete behaviours, checks or deliverables. If it asks for nothing actionable, say so.
3. For each candidate (letters), judge whether its scope and acceptance specify what the passage asks for: `full`, `partial` or `none`. Judge the text shown, not the item's name. The candidates are in random order and some were added by a title search, so several may be unrelated.
4. Give a block verdict:
   - `a`: one candidate alone fully specifies the ask (name it);
   - `b`: no candidate fully specifies it, but a candidate could be amended or a new item is needed (name the nearest, if any);
   - `c`: the ask needs no ledger item, or it cannot be a ledger item (for example, information only, a research question, or a human-only check);
   - `abstain`: you cannot decide. Give the reason (for example, the passage is cut, the ask is unclear, or the candidate text is missing).
5. Optionally, note whether the passage itself shows that the behaviour is already implemented (`yes`, `partial`, `no`, `unclear`). This is separate from the verdict: a specified item is not an implemented one.

Answer one line per block in a TSV with these columns: `block`, `ask` (one sentence), `per_candidate` (for example `A=full;B=none`), `verdict` (a, b, c or abstain), `best_candidate`, `abstain_reason`, `implemented`, `note`.

Ledger text: MG items from main at df11201c3 (.autonomy/ledger.json); RP items from docs/lab/paper/ledger.json at 6924d668c. A candidate marked "no ledger text found" was named but has no entry in either ledger.

## M01

### Source passage

`docs/lab/research-review-audit/rc1-disclosure-register.md` lines 72-173

```
    72  | DEF | "No input" scored as a known value: no leaps gives leap_recovery 1.0; flat or default planned energy gives energy_arc_fit 0.5; one track gives role_separation 1.0; repeated notes give stepwise_ratio 0.0 (REV12C:243, :336, :350-351, :363-364, :441; FB:345-354). |
    73  | MAP | The metric reads the system's own chord map or plan, not the notes: chord_tone_ratio, cadence_strength, final_resolution, energy_arc_fit (REV12C:137-138, :153-154, :350, :372-373, :380-381). |
    74  | CFIT | E29's chord fit judges a note by its onset chord in the engine's chord map; the 0.5 pass line is uncalibrated (REV12C:419-423, :433-434). |
    75> | NOPORT | No independent recomputation of the metric exists (only interval.gap_fill has one) (REV12C:42-45, :454-456). |
    76  | ACC-REL | E41's declared velocity x0.82 relation for accent_alignment contradicts its formula when the on/off velocity gap exceeds 17.8 (REV12C:219-221, :235-236; REV12:100-102). |
    77  | REL | Other relation-table limits: key-relative invariance assumes key and chord map move with the notes; many sub-beat and section-reorder cells are undeclared (REV12:90-99, :445-447). |
    78  | FMT | SMF format loss: overlaps resolved, velocity clamped, modal key approximated, roles inferred from program, chord map, motifs and planned energy not written (REV12:56-80). |
   112  | E06 (MG-775) | 1. [K-RUN] Runner about 2.5x slower; run folders identical in the serial comparison (MAT:23; REV11:449).<br>2. [SCOPE] Scores the refusal decision, not the resulting notes; no independent check that locked notes stayed intact (REV10:101).<br>3. [SCOPE] D27 closed through E06-C5 (MAT:23; DEV:209). | 1. No: timing only.<br>2. No: the primary is the decision.<br>3. No: closed item. | "E06 scores the lock and scope decision, not the notes that result; no independent reader checked locked notes. The runner was about 2.5x slower than before, with identical run folders in the serial comparison." |
   113  | E07 (MG-774) | 1. [K-INF] Check; fraction and count only (REV11:59).<br>2. [FMT] SMF export resolves same-key overlaps in one track, which changes durations (REV12:62; background DEV:90-93).<br>3. [FMT] Velocity is clamped to 1..127 on export (REV12:61).<br>4. [K-NR] MusicXML F1 dropped (REV10:120; FS:174).<br>5. [K-TRC] D3: the studio MIDI reader refuses two malformed-file faults the old reader accepted (DEV:209).<br>6. [K-COR] The secondary reads regenerated recorded plans (DEV:191).<br>7. [EVAL] `smf.py` is separate project code; no third-party reader (REV10:120). | 1. No: no inference.<br>2. No: this mechanism is inside what the check counts; name it per mismatch.<br>3. No: same.<br>4. No: scope.<br>5. No: files of record are studio-written and never have those faults.<br>6. No: secondary only.<br>7. No: scope. | "E07 counts exact note round trips through SMF. Known losses are same-key overlaps resolved on export and velocity clamping; each mismatch is listed with its cause. MusicXML is not measured. The independent reader is separate project code, not a third-party reader." |
   114  | E08 (MG-773) | 1. [SCOPE] No power-cut arm; support needs zero losses (FS:184; REV10:102). | 1. No: scope. | "E08 kills processes; it has no power-cut arm." |
   115> | E09 (MG-780) | 1. [CF] The "composite" is C_F, the 4-metric fitness mean, not the weight-profile composite C_W (REV12C:25-32; FB:581-583).<br>2. [GAME] Three of its four metrics (leap_recovery, gap_fill, accent_alignment) were found gameable or failed in MG-287 or X6 (REV12C:39-40, :469-471).<br>3. [DEF] A repeated note scores C_F 0.8333 and a varied melody 0.5625 on constructed fixtures (REV12C:168-169, :174-176).<br>4. [MAP] chord_tone_ratio reads the engine's own chord map (REV12C:137-138).<br>5. [NOPORT] Only gap_fill has an independent port (REV12C:42-45).<br>6. [CONF] Confidence is not reliability (REV12:32-33, :453-454; FS:194).<br>7. [K-INF] Check; ICC only (REV11:61).<br>8. [EVAL] Product metrics; no reliability across briefs beyond the seed ICC (REV10:121). | 1. No: changes the name, not the ICC.<br>2. No: the ICC reads variance, not validity.<br>3. No: reading only.<br>4. No: reading only.<br>5. No: no recomputation, same value.<br>6. No: reading rule.<br>7. No.<br>8. No: scope. | "In E09 'the composite' is the fitness composite C_F, the equal-weight mean of leap_recovery, gap_fill, chord_tone_ratio and accent_alignment; it is not the weight-profile composite used in E [line cut]
   116  | E10 (MG-781) | 1. [KEY] The adherence pass rate uses the key verdict, which passes C major on empty or flat input and skips the tonic for modal targets (REV12C:56, :120-121; FB:576-580).<br>2. [CW-LOOP] The composite is C_W under the song's preset profile; loops and struck chords score high on its metrics (REV12C:33-35, :190-191, :201-202).<br>3. [SYNC0] On progressive_trance songs the profile's syncopation target has zero weight (REV12C:193-194).<br>4. [GAME] accent_alignment enters on rock profiles and leap_recovery on classical (REV12C:60-61).<br>5. [DEF] energy_arc_fit reads 0.5 on flat plans; one track gives role_separation 1.0 (REV12C:350-352, :336-337).<br>6. [MAP] chord_tone_ratio, cadence_strength, final_resolution and energy_arc_fit read the plan, not the notes (REV12C:137, :372-373, :350).<br>7. [R7F] Adherence reads the first tempo and first metre only (REV12C:446).<br>8. [NOPORT] None of the 11 C_W metrics has an independent port (REV12C:42-45).<br>9. [K-SHR] Shares move in steps of 1/3; non-zero differences only (FS:207; REV11:62).<br>10. [DEF] C_W returns 0.0 with coverage 0 when no metric is known, instead of undefined (mg1106-port-rules-goldens.md:539, D4). | 1.  [line cut]
   117  | E11 (MG-782) | 1. [CF] The composite ranker is C_F, the 4-metric fitness mean, not C_W (REV12C:31-32; FB:581-583).<br>2. [GAME] C_F rewards a repeated note over a varied melody on constructed input (REV12C:168-176).<br>3. [KEY] The adherence pass uses the key verdict (REV12C:56; FB:576-580).<br>4. [R7F] Adherence reads the first tempo and first metre only (REV12C:446).<br>5. [K-SHR] Discordant pool count 0 by construction; not read as agreement (V2:50; FS:218).<br>6. [K-INF] Census (REV11:63).<br>7. [EVAL] No control can move a claim (REV10:79). | 1. No: every candidate of a pool shares one pass value (V2:50), so the ranker cannot change the pass rate.<br>2. No: same reason.<br>3. No: it moves all four rankers' rates together.<br>4. No: same reason.<br>5. No: by construction.<br>6. No.<br>7. No: scope. | "In E11 the 'composite' ranker is the fitness composite C_F (four metrics), not the weight-profile composite; on constructed input it ranks a repeated note above a varied melody. Each pool shares one plan-level pass value, so the four rankers cannot differ in pass rate by construction (V2:50). Adherence uses the product key verdict (FB-068), which can raise every ranker's rate eq [line cut]
   118  | E13 (MG-778) | 1. [K-COR] Reads the regenerated corpus, a new sample from a later build and possibly a later model snapshot; never pooled with the 2026-12-04 census (DEV:188-194; X8D:182-197).<br>2. [SEED7] claude-tools covers seed 7 only (DEV:205-206; FS:229).<br>3. [K-EXP] Corpus census known before the analysis (MAT:29).<br>4. [K-TRC] D5: the corpus comparison waited on regeneration (DEV:209).<br>5. [SCOPE] The accidental partial MG-375 run files are kept apart and not used (DEV:204).<br>6. [K-INF] Census (REV11:64). | 1. No: census with no direction; values describe the new sample only.<br>2. No: shares are reported per arm and seed.<br>3. No: nothing was tuned.<br>4. No: comparison item.<br>5. No: not in the corpus.<br>6. No. | "E13 reads the regenerated corpus (X38), a new sample from a later build; it is not the original record and is not pooled with it. The claude-tools arm covers seed 7 only. The census was known before the analysis. Files of the accidental partial MG-375 run are not used (deviation 25)." |
   141  | E56 (MG-811) | 1. [TOOLS] The tools arm label means tools were offered; whether a tool was called is not a registered measure (REV10:136; FB:474-482).<br>2. [KEY] The adherence pass uses the key verdict (REV12C:56; FB:576-580).<br>3. [R7F] Adherence reads the first tempo and first metre only (REV12C:446).<br>4. [SEED7] claude-tools covers seed 7 only, so its prompt mean is over a different seed set (DEV:205-206; X8D:196; REV11:87).<br>5. [K-COR] Regenerated corpus, a new sample, not pooled with X8 (DEV:188-194; X8D:182-197).<br>6. [K-EXP] Pooled statuses and integrity known before the analysis (MAT:52).<br>7. [K-TRC] D20: the corpus comparison waited on regeneration (DEV:209).<br>8. [K-SHR] Uneven Qwen seeds (2026, 7, 99) (MAT:52).<br>9. [K-INF] Reanalysis, descriptive (REV11:87). | 1. No: the sign is computed by offer (ITT); the caveat changes what the sign means.<br>2. Unknown: shared by both arms; a plan realised as thin or chromatic material on a C major prompt passes.<br>3. Unknown: same reason, for later tempo or metre.<br>4. Unknown: arms are averaged over different seeds.<br>5. Unknown: a new sample may differ from the record.<br>6. No.<br>7. No.<br>8. No: shrinks n.<br>9 [line cut]
   142  | E57 (MG-812) | 1. [KEY] Realised-key satisfaction uses the key verdict (REV12C:56; FB:576-580).<br>2. [KEY3] On third-poor material the estimate picks the major mode, which overcounts mode misses (FB:390-399).<br>3. [MODE] A1 and A2 realise P001's D minor plan with a raised third in the plan-to-MGL step (FB:379-388; V2:36).<br>4. [SEED7] claude-tools has no seed-2026 cells; arm denominators differ (FB:484-492; X8D:196).<br>5. [TOOLS] Same tool-use gap as E56 (REV10:137).<br>6. [K-NR] Genre not estimable for LLM arms; tempo and metre by construction (REV10:137).<br>7. [K-COR] Regenerated corpus (DEV:188-194).<br>8. [K-TRC] D21: research declined a pre-freeze comparison on realised files (DEV:209).<br>9. [SCOPE] A0-A3 run under the `round1` grammar, P-text and P-hint under `current` (V2:36).<br>10. [K-INF] Reanalysis (REV11:88). | 1. Unknown: shared by both primary arms.<br>2. Unknown: moves the discordant counts if mode misses differ by arm.<br>3. No: A arms are secondaries; the primary pair is unchanged (V2:36).<br>4. No: claude-tools is not in the primary pair.<br>5. No: not in the primary pair.<br>6. No: scope.<br>7. Unknown: new sample.<br>8. No.<br>9. No: recorded per arm.<br [line cut]
   143  | E58 (MG-813) | 1. [K-COR] n is the accepted plans of the regenerated corpus, not the 183 of X8 (MAT:54; X8D:198).<br>2. [SCOPE] The recorded MIDI hashes come from later builds, so the build distance differs from X8's d1a4b24a-to-f30c9b8d pair (X8D:175-176, :193-195).<br>3. [SEED7] The tools arm covers seed 7 only (DEV:206).<br>4. [K-EXP] Statuses known before the analysis (MAT:52, :54).<br>5. [K-TRC] D22 (DEV:209).<br>6. [SCOPE] Model-sample variance is not estimable apart from seed (REV10:138).<br>7. [K-INF] Reanalysis (REV11:89). | 1. No: n rule.<br>2. Unknown: a shorter build distance can lower the mismatch count; not comparable with X8.<br>3. No: shrinks n.<br>4. No.<br>5. No.<br>6. No: scope.<br>7. No. | "E58 recompiles the accepted plans of the regenerated corpus, not X8's 183. Those plans were made on builds later than X8's, so the build distance differs and the count is not comparable with X8." |
   144> | E59 (MG-815) | 1. [CW-SMF] Every arm is scored after SMF import; C_W renormalises over the metrics that stay known, so songs (with markers) and controls (without) can be scored on different weight sets (REV12C:35-37, :188-189, :195-197; REV12:77-78).<br>2. [CW-LOOP] Struck chords and arpeggio loops score high on the surviving metrics (0.80 and 0.75 on fixtures) (REV12C:201-208).<br>3. [DEF] energy_arc_fit reads a known 0.5 after import when sections exist; one track gives role_separation 1.0 (REV12C:192, :336-337, :350-352, :363-364; FB:345-354).<br>4. [SYNC0] Imported SMF uses the default progressive_trance profile, whose syncopation target has zero weight (REV12C:35-37, :193-194).<br>5. [MAP] Chord-map metrics go unknown after import; scale_alignment reads the declared key, C major when no key signature is written (REV12C:82-84, :297-300).<br>6. [GAME] The headline list includes leap_recovery, gap_fill and accent_alignment (V2:39; REV12C:39-40).<br>7. [CF] Here "composite" is C_W, not E09 and E11's C_F (FB:581-583).<br>8. [NOPORT] None of the 11 C_W metrics has an independent port (REV12C:42-45).<br>9. [K-NR] Metrics unknown after import are not estimable (REV10:127; FS:547).<b [line cut]
   145  | E60 (MG-816) | 1. [K-INF] by_construction; 1.0 is a design property, not a measured false-refusal rate (FS:558; REV10:103).<br>2. [SCOPE] Background: cases are sequential within 8 workspaces, so case-level intervals treat dependent cases as independent (DEV:95-99). | 1. No.<br>2. No: interval width only; report the workspace-level bound. | "E60's refusal rate of 1.0 is a design property, not a measured rate. Cases run in sequence inside 8 workspaces; the workspace-level bound is given beside the case-level one." |
   146  | E63 (MG-817) | 1. [K-HLD] Not run: holdout sealed (MAT:57, :85).<br>2. [K-SHR] Keeps p = 1 in Holm (REV11:458).<br>3. [KEY] Would depend on the key verdict, if ever run (REV12C:56).<br>4. [R7F] Would read the first tempo and metre only (REV12C:71). | 1. No: not run.<br>2. No: rule.<br>3. No: not run in RC1.<br>4. No: not run in RC1. | "E63 was not run (holdout sealed) and keeps p = 1 in the Holm family. A later run would inherit the key-verdict caveat (FB-068)." |
   147  | E64 (MG-818) | 1. [FMT] The first plan-to-SMF crossing is described format loss, set apart from moves; the two lists are kept apart (REV12:431-432; REV10:128).<br>2. [DEF] Planned-energy and planned-tension metrics come back as a known 0.5 after import, not unknown (REV12:66; FB:345-354; REV12C:350-352).<br>3. [FMT] A modal key is approximated by the key signature, which changes scale-based metrics (REV12:64; REV12C:299-300, :308).<br>4. [FMT] Track roles are inferred from program numbers after import, so melody-line metrics can read another line (REV12:69, :75-76).<br>5. [FMT] Same-key overlaps are resolved on export, which changes durations (REV12:62).<br>6. [K-EXP] Null and perturbation details fixed before the run (V2:40; REV11:93).<br>7. [K-INF] Check (REV11:93). | 1. No: registered rule.<br>2. Unknown: a known-to-unknown rule does not catch them; whether they count as moves depends on the frozen format-loss list.<br>3. Unknown: modal songs only.<br>4. Unknown: songs whose roles change only.<br>5. Unknown: songs with overlaps only.<br>6. No.<br>7. No. | "E64 sets the first plan-to-SMF crossing apart as format loss. Some metrics do not become unknown on that crossing: planned [line cut]
   167  | DEF | E09, E10, E44, E59, E64 | 5 | E59 | E10, E44, E59 (D4 line), E64 |
   168  | MAP | E09, E10, E59 | 3 | none | E10, E59 |
   169  | CFIT | E29 | 1 | none | E29 |
   170> | NOPORT | E09, E10, E41, E44, E59 | 5 | none | none |
   171  | ACC-REL | E41 | 1 | none | none |
   172  | REL | E41 | 1 | none | E41 |
   173  | FMT | E07, E64 | 2 | none | E64 |
```

### Candidate items

**A. MG-1106** REV12 Independent port of the baseline composite members

- Scope: an independent recomputation of the 11 weight-profile composite metrics and the 3 fitness-composite metrics that tests/oracles/metric_family lacks: separate author, standard C++ only, under oracle-independence rules R1-R7 (docs/lab/round8/oracle-independence.md). Research supplies the rules, fixtures and golden values (rev12 sections 3.3-3.13); agents copy them and never derive them from a product run. Handle REV12 4 item 4; group G11 (after MG-1105). Start: X06 (after MG-1105 fixes the members it pins). Files: tests/oracles/metric_family/** (new members), tests/oracles/CMakeLists.txt. Shared files: S18. Draft predecessors: MG-1105; research goldens and R7 review. Effort about 6-8 h
- Acceptance: `docs/lab/research-review-audit/rev12-construct-checks.md` (research/paper at 51932a979) section 4 item 4 and the planted cases of sections 3.3-3.13 with research's values; governance.oracle_independence lists the port; the feature's spec names the tests for each

**B. MG-078** Harmony metrics

- Scope: Measure scale/chord alignment, dissonance and cadence according to genre and intent.
- Acceptance: Synthetic consonant and intentionally dissonant fixtures yield interpretable results.

**C. MG-843** Independent oracles in C++, part 1: metric families and the independence rule

- Scope: Port tests/oracles/metric_family_oracle.py (1,517 lines) to a C++ oracle target that does not link mg_core, include its headers or copy its code (the oracle's value is that it shares nothing with the product). Add governance.oracle_independence: it reads each oracle target's link libraries and include directories from a CMake-generated list and fails on any mg_* library or include/midigenesis path. Keep the oracle's CTest names. The Python harnesses under tests/scripts/ that drive the ported checks (the 'via harness' column of docs/lab/process/cleanup-2026-12/scripts-inventory.md) are folded in: a negative case becomes a fixture file plus a `WILL_FAIL` or `PASS_REGULAR_EXPRESSION` test, a multi-step case becomes a `cmake -P` driver; no harness stays in Python. Parity before deletion: before a Python or PowerShell file is deleted, its C++ or CMake replacement is run beside it on the current tree and on every planted negative fixture of its tests, and both verdicts (exit code and the defect lines) are recorded in .autonomy/evidence/<MG>/parity.md; the old file is deleted in the same commit that switches its CTest registration; `ctest --preset windows-msvc-release -N` lists exactly the same test names before and after (the list diff is recorded). Portable rule (owner, docs/lab/process/scripts-consolidation-plan.md): standard C++20 plus CMake and CTest only; no windows.h, COM, .NET, Win32 calls, `cmd` or `powershell` in the new code or its CMake; running programs, timeouts, logs and hashes go through CMake (`execute_process`, `file(SHA256)`, `string(JSON)`) and CTest (`TIMEOUT`, fixtures, `WILL_FAIL`, `PASS_REGULAR_EXPRESSION`, `SKIP_RETURN_CODE`); Qt-free, offline, no download
- Acceptance: the C++ metric-family oracle gives the same values (to the tolerance the Python oracle used) on every case of its tests; a planted mg_core link on an oracle target fails governance.oracle_independence; existing oracle test names pass; tests named here pass; `ctest --preset windows-msvc-release -R "^(governance\.oracle_independence|governance\.r6_oracle_metric_family_parity)"` passes

## M02

### Source passage

`docs/lab/research-review-audit/rev-integration-log-1.md` lines 1-40

```
     1> # Integration log 1: review proposals applied to manuscript.md
     2> 
     3> Date: 2026-12-09 (EST). Target: `docs/lab/paper/manuscript.md` on research/paper (working copy, uncommitted).
     4> Method: each proposal's old text was matched exactly (CRLF normalised to LF for matching, written back as CRLF) and
     5> replaced only when it occurred exactly once. Line numbers in the proposals were not used. Nothing was built, run or
     6> committed.
     7> 
     8> ## Applied
     9> 
    10> | Item | Source | Where | Note |
    11> |---|---|---|---|
    12> | M1 | rev04-manuscript-proposals.md | Section 5.8, Table 7 | Full arm-column version (not the shorter three-column alternative); footnotes (a), (b) added under the table. |
    13> | M2 | rev04-manuscript-proposals.md | Section 5.8, failure sentences | New wording used ("engine, parameter and instrument names"). No committed file names a theme, so the proposal's fallback (keep "theme" with "(by the lost error strings)") was not taken. |
    14> | M3 | rev04-manuscript-proposals.md | Section 7.2, Plan (C01), Observed | Counts now add to 46 (37 + 9). |
    15> | M4 | rev04-manuscript-proposals.md | Section 8.2, Limitations item 17 | Defines "the 125 (48 + 77)" and adds the reasons for the 37. |
    16> | M5 (optional) | rev04-manuscript-proposals.md | Abstract | Applied as instructed: the 58 marked as a lost-record count. |
    17> | P1 | rev09-manuscript-proposals.md | Limitations item 15 | Counting rule, 196 indirect, 240 target / 120-300 bounds, 317 works, 239 capped, 10 unreviewed links. Figure "10" taken as proposed (not re-read from validation-report.md). |
    18> | P2 (optional) | rev09-manuscript-proposals.md | Introduction, after the analogy sentence | Applied with P1, as the proposal requires. |
    19> | Figure 2 | rev16-pipeline-diagram.md section 5 | Section 4.4, after "Technical report Section 5.1 gives the full rules." and before "### 4.5 Deviations" | Inserted as the plain-text block with its bold title and caption paragraph; the `---` delimiters of the proposal were not inserted. No line inside the figure starts with `#`. |
    20> | P019 wording (2 places) | coordinator instruction (rev16 section 4 item 1 not applied) | Section 3.2 ("fail at compile after validation") and Table 2 row 3 | "(diagnostic P019)" changed to "(one X8 cell, prompt P019)" only. The rest of the rev16 P019 proposal (confirm the cell, else drop the parenthesis; engine-failure code) was not applied: it waits until the code is confirmed. |
    21> | W1 | rev17-tonight-recheck.md | Abstract | "test briefs" -> "development briefs". |
    22> | W2 | rev17-tonight-recheck.md | Section 10.3 | Brief authoring now in future tense. The paragraph's previous sentence already ends "the direction of any effect is unknown", so the new sentence repeats the idea ("the direction of that bias is unknown"); applied verbatim, flagged for a later wording pass. |
    23> | W3 | rev17-tonight-recheck.md | Section 10.3 | Overlap check now a pre-freeze step ("Before the freeze the briefs will be checked..."). |
    24> | W4 | rev17-tonight-recheck.md | Section 10.3 | "releases the paid family" -> the sealed rule gives "Release": no paid family runs and its held money is released. |
    25> | W5 | rev17-tonight-recheck.md | Section 10.3 table, CS-1 question | "(H2, primary)" / "(H1, tested secondary)" -> "(H2, the headline estimate)" / "(H1, a secondary estimate)". |
    26> | Item 41 (optional) | rev17-tonight-recheck.md section 2 | Section 4.5, "Summary of items 26-40" | Sentence added after "...reports an RC1 result."; heading changed to "Summary of items 26-41". No other "items 26-40" text remained. |
    27> | P1 | tr-x2-hashscope-proposals.md | Section 5.2, X2 | Registration note sentence appended to the line ending "...LLM-written plans." |
    28> | P2 | tr-x2-hashscope-proposals.md | Reproducibility statement | Pointer to technical report Table T12 and the hash-scope sentence appended. |
    29> 
    30> ## Skipped
    31> 
    32> None. Every old text was found exactly once.
    33> 
    34> ## Not applied (by instruction)
    35> 
    36> - rev16 section 4 item 1: the P019 correction beyond the "(one X8 cell, prompt P019)" wording.
    37> - rev16 section 2 Mermaid diagram and section 3 flow table: audit-file content, not proposed for the manuscript.
    38> 
    39> ## Constraint checks after editing
    40> 
```
[passage cut at 40 lines]

### Candidate items

**A. RP-180** Second review wave and fact audit: citation-health data for every cited work from OpenAlex (retractions, versions of record for preprints, citation counts, newest citing works), an independent fact check of every number, citation-attributed finding and code statement in the manuscript, and five new referee lenses (computational creativity and composition practice, programming languages and DSL design, research software and reproducibility, music copyright and licensing, DAW and music-production practice) with forward-citation chasing seeded by the citation-health data; independent verifiers; answers, integration, regrading and manuscript update

- Scope: Second review wave and fact audit: citation-health data for every cited work from OpenAlex (retractions, versions of record for preprints, citation counts, newest citing works), an independent fact check of every number, citation-attributed finding and code statement in the manuscript, and five new referee lenses (computational creativity and composition practice, programming languages and DSL design, research software and reproducibility, music copyright and licensing, DAW and music-production practice) with forward-citation chasing seeded by the citation-health data; independent verifiers; answers, integration, regrading and manuscript update
- Acceptance: specs/rp-180-review-wave-fact-audit: docs/lab/paper/archive/review-wave2/ with citation-health.json/.md covering every work in sources.json (retracted 0 or flagged, preprints with a found version of record listed), fact-check reports covering every manuscript section with each wrong statement fixed or justified, five referee reports, evidence/literature/review-round16-*.json verifications, every new objection answered with a type, claim-strength.md round-2 grades, manuscript 7.1 updated, metered OpenAlex spend within the pass cap, 0 unticked checklist items

**B. RP-165** Manuscript revision v2 from the 2026-12-03 reviewer audit (scratchpad reeval-paper.md findings 4-23 now; reframing, length cut and X8 integration after RP-164)

- Scope: Manuscript revision v2 from the 2026-12-03 reviewer audit (scratchpad reeval-paper.md findings 4-23 now; reframing, length cut and X8 integration after RP-164)
- Acceptance: Every audit finding answered (fixed, or rebutted with evidence) in specs/rp-165-manuscript-v2/status.md; deviation count and pinned-build scope consistent; no claim verdict or evidence count changed without an integrate.py rerun; nodes <=275 words; T10 scan 0.

**C. MG-1129** Newcombe paired interval: method-8 label and a true method-10 function

- Scope: (1) `paired_risk_difference` (scripts/experiments/stats.py:558-578) and its C++ port (src/analysis/experiment_stats_proportion.cpp:220-242) stay numerically unchanged and are relabelled method 8 (plain phi) in the docstring, the name or alias and the outputs that name the method; (2) a separate method 10 function in Python and C++ with the continuity-corrected phi numerator max(eh - fg - n/2, 0) when eh > fg (and the symmetric case); (3) golden tests in both languages: (20,12,2,16) at 95% gives 0.0562 to 0.3292, goldens for (35,14,0,1), (1,98,0,1) and (27,0,0,27), margin zero for (54,0,0,0) and (0,30,0,0), negative phi for (2,97,1,0); (4) tests/r6/stats/test_effects.py:122-133, which encodes the same plain formula, is fixed so it catches a method 8/10 mix-up; (5) Python/C++ parity of the new function in governance.r6_stats_parity. (6) the Round 8 stats oracle: tests/oracles/stats_methods/proportion.cpp:145-176 `newcombePairedScore` computes plain phi under the method-10 label and its goldens (contract/goldens/newcombe_paired_score.json) are plain-phi values; it computes the continuity-corrected phi for method 10 and its goldens are replaced by research's section 36 set, so the oracle is independent of the product formula; (7) callers that inherit the label, `tost_paired_proportions` (scripts/experiments/stats.py:784-790) and the paired form of `studio stats proportion` (studio_stats.cpp:344), are labelled method 8 or routed to the new method-10 function behind a defaults-identity proof; (8) scripts/experiments/README.md:153 wording fixed. Constraints: no frozen binary, registered script or RC1 result changes; a post-run sweep item. Research's USD 400 study oracle row is blocked until item 6 lands, so this id is in the first batch after research's T6 verdict. Source: research rulings section 36 (research/paper ae0957488 and its update), checked against Newcombe 1998 p. 2639 and Table III. Size M. Group G19 (Wave 4). Start: after the experiments end. Files: scripts/experiments/stats.py, src/analysis/experiment_stats_proportion.cpp and its header, tests/r6/stats/test_effects.py, tests/oracles/stats_methods/proportion.cpp and its goldens, studio_stats.cpp, scripts/experiments/README.md, the parity registration. Shared files: none
- Acceptance: method 8 outputs are unchanged apart from the method label; method 10 matches the goldens above in Python and C++ (0.0562 to 0.3292 for (20,12,2,16) at 95%); the margin-zero and negative-phi cases pass; the fixed test_effects.py fails on a planted method 8/10 swap; the stats oracle's newcombePairedScore reproduces research's section 36 goldens with continuity-corrected phi; tost_paired_proportions and the paired studio stats proportion carry the right method label or route, with defaults identity; README.md:153 corrected; governance.r6_stats_parity covers the new function; no frozen binary, registered script or RC1 result changes; the feature's spec names the tests for each

## M03

### Source passage

`docs/lab/research-review-audit/agents-1210b/b130-draw-fixture/G3/pairs.csv` lines 1-40

```
     1  pair_id,brief_id,seed_label,f_file,f_sha256,f_rc,o_file,o_sha256,o_rc,complete
     2> 1,brief-00,4,C:/synthetic/F/brief-00-s4.mid,8a193bc39703b307a4fe54c2d12e9726d16309eae7d8ef05ec3b963bd7392618,0,C:/synthetic/O/brief-00-s4.mid,7d3e20d2212dd8da4ba5c060e06bdaee0efd48d71f73eba0aac7cf3ff7e102f8,0,yes
     3> 2,brief-00,5,C:/synthetic/F/brief-00-s5.mid,3295ce8058586626e86daf3a83f2b7d74f2e8d410409caaced81272691242443,0,C:/synthetic/O/brief-00-s5.mid,141b01c3a657827a60691fe74c01748a749e5bf457318b2dada8734deda48454,0,yes
     4> 3,brief-01,4,C:/synthetic/F/brief-01-s4.mid,65bcfc435955ab59f93737c25a2bc5efaf570a926b16df16c7600978f6ca4dff,0,C:/synthetic/O/brief-01-s4.mid,0f149a6161adf218dbc8b7caa536c0c95b0737d7bc0c73f049fee42560848715,0,yes
     5> 4,brief-01,5,C:/synthetic/F/brief-01-s5.mid,ada114bb28af8d09fcf43a0c588f7937b8882988b5c0b6050419da0b02de96a2,0,C:/synthetic/O/brief-01-s5.mid,065bb9074d78e08748f609e18efea788ec0cfb5260404e59df055e9a406889b7,0,yes
     6> 5,brief-02,4,C:/synthetic/F/brief-02-s4.mid,1acde88904ecb25104aa0b76e480514940f9f52e4c93c4f39319bde965f85d80,0,C:/synthetic/O/brief-02-s4.mid,8a421431562cdbec9ca04dc57d954afa74da1f70cf2ec6b6737738f27ee4e914,0,yes
     7> 6,brief-02,5,C:/synthetic/F/brief-02-s5.mid,23875abce88d3a485a65a412aecf1439dc6eaa5d7ecb6321288f5ac863f908cb,0,C:/synthetic/O/brief-02-s5.mid,cf7821db7ad5d52ae4ab52f7598f4a45b5a968ea694d9ea336c52106da0866e1,0,yes
     8> 7,brief-03,4,C:/synthetic/F/brief-03-s4.mid,a9d7c81251e47ec42fff4321fe485d483207bafe905a1685f5fd2275fc007d23,0,C:/synthetic/O/brief-03-s4.mid,7ea2703d51be8fdb1fb4ffc98feb9acc724de698c2775ceeac3a7b74cee10d0a,0,yes
     9> 8,brief-03,5,C:/synthetic/F/brief-03-s5.mid,11d861f6717d41232a0808987c8316d71957121e0664061060485c43df7633a2,0,C:/synthetic/O/brief-03-s5.mid,aa41e7431be90a2d4ca314ad09f8acfda613baca1f001bbfbfe909a78d11f383,0,yes
    10> 9,brief-04,4,C:/synthetic/F/brief-04-s4.mid,6020a9d5eb8210be2922dc6a0b69a01cd8e8ba7f4630e37a8ce99d880a22c16d,0,C:/synthetic/O/brief-04-s4.mid,d9a8f40a284e80fb0f1d4d63d9d60bcd037dccb4839e79c740bae075d8765f01,0,yes
    11> 10,brief-04,5,C:/synthetic/F/brief-04-s5.mid,2007b8c2a435497087509a0ad13b10b500de741711da55c4a8a5e31e74084fd4,0,C:/synthetic/O/brief-04-s5.mid,c8d68ca0b56b51d4d50487c62ccab078fb1fdcf7b64659dab6e03625bf2ad404,0,yes
    12> 11,brief-05,4,C:/synthetic/F/brief-05-s4.mid,2b948ed5178da660592428aab71124d2af36bc537e2a6354c6c97765260c0417,0,C:/synthetic/O/brief-05-s4.mid,b68c2fd249da4c5485b49889285538768e232c3333236d99016a17099489e790,0,yes
    13> 12,brief-05,5,C:/synthetic/F/brief-05-s5.mid,2b5f2fd949da482bf2febec21e548c39977faa85cb29035f28f5c8bcc839fbf6,0,C:/synthetic/O/brief-05-s5.mid,7f7f49e80c61e0dfa51ececed420fdcf7257797409ac1965c336bbfe67943d27,0,yes
    14> 13,brief-06,4,C:/synthetic/F/brief-06-s4.mid,72d3b89a8c4745aa973665ce815f50a8a39f8a7de82ddabe80dfd5856d61b5e5,0,C:/synthetic/O/brief-06-s4.mid,4148e0b1c3d8437c31a23d52110595a78e48b69ac3ce8bf864e6ca5b4f76832e,0,yes
    15> 14,brief-06,5,C:/synthetic/F/brief-06-s5.mid,e40f36bacab5e5cad84faf57c78449c964a02382a018263e9b225e5b522d83ad,0,C:/synthetic/O/brief-06-s5.mid,c104dc2c939c83e24f5d8d29f4498d12f27f0fc6a123a42beb0475e914cd768e,0,yes
    16> 15,brief-07,4,C:/synthetic/F/brief-07-s4.mid,add2ada9f7cac136683083ded446c06bf7b9cc94d9f8758100ab76fe2df727ae,0,C:/synthetic/O/brief-07-s4.mid,47e21d540fbeeb419994653a075414966ce122f280cf1d5e1718831c77f5671a,0,yes
    17> 16,brief-07,5,C:/synthetic/F/brief-07-s5.mid,7bb4d34e3df2059fc669ab3e5ee532d068e9de7d5bb317ee309f32908f8b6800,0,C:/synthetic/O/brief-07-s5.mid,0f8e46c150afa53d197940b33098432ff4aae71199d302d17d92cca0c5ac3e9b,0,yes
    18> 17,brief-08,4,C:/synthetic/F/brief-08-s4.mid,7892c5ecb267f335a30443fd50cde7c785a1fe53029a1a16037aa98691d86e2a,0,C:/synthetic/O/brief-08-s4.mid,0900250be45b1f3807d87e447aaafad50b75fbde72c5600264433e7d5aa2fe52,0,yes
    19> 18,brief-08,5,C:/synthetic/F/brief-08-s5.mid,c7a6c9ad78d6361f9495fea408f8966d6cde52d0650b0b52117d180d0cfc2d5e,0,C:/synthetic/O/brief-08-s5.mid,77416b91658e7f46deeeb9df99f054c67d0451534da0c2226cec0716de48b6f6,0,yes
    20> 19,brief-09,4,C:/synthetic/F/brief-09-s4.mid,6440428e5013220d1cf5789f24ad21d2ddecfb0ba1c1b214d626fcbf8586be66,0,C:/synthetic/O/brief-09-s4.mid,fbd30f4798f7eac7fd130b8cac1b35b46e107500828c82f2f69e4d7ded6ba149,0,yes
    21> 20,brief-09,5,C:/synthetic/F/brief-09-s5.mid,16405db479ee812b964385553c54da9c59c7e535b05603a3ecf67f059ea4d782,0,C:/synthetic/O/brief-09-s5.mid,f9b2097208f0edb36d83f05aa1fdbb6dad48f21e4dd3f35a72f25cdf7f0c8423,0,yes
    22> 21,brief-10,4,C:/synthetic/F/brief-10-s4.mid,091da67690e9fe5074e3c28466f4f742e75ca21425ae19e577fc69ef8451df6c,0,C:/synthetic/O/brief-10-s4.mid,9bb5419db5d2ed6f6696bc5dea29fdec6b810f1ec2574adfa666542b9b466afe,0,yes
    23> 22,brief-10,5,C:/synthetic/F/brief-10-s5.mid,a5b6c72091b2629f47cce6e244098f28e1b357b482c0e457185b86ece74c383c,0,C:/synthetic/O/brief-10-s5.mid,32f2642a7150192d2f24997873abf1793acd5b5409dc95f46e4ac050b1ceefe3,0,yes
    24> 23,brief-11,4,C:/synthetic/F/brief-11-s4.mid,3898276b9824c8bab1e1c289ce835adac59a5a526c18f1bec75cb4f4f802e4cb,0,C:/synthetic/O/brief-11-s4.mid,7251da62abbbcfd060b25e88f6389720abda2ef8cd5e8f4830d952aa7a237295,0,yes
    25> 24,brief-11,5,C:/synthetic/F/brief-11-s5.mid,2e4b84802be9db9c69e769113117f2763bc6b8995ec1d6419dea63e35541f2bb,0,C:/synthetic/O/brief-11-s5.mid,8e589b7df3c16b236cab324efa1156257822131bb7c8f1aa01cf19601c90b7a1,0,yes
    26> 25,brief-12,4,C:/synthetic/F/brief-12-s4.mid,beaa19de04df8831c57caad26a32414ab53848f9c43b69eab451f58dc0231724,0,C:/synthetic/O/brief-12-s4.mid,5c42b60289ca9f44cb2e521230cf9261b88212dc017f5efa60fe11603ad52a3d,0,yes
    27> 26,brief-12,5,C:/synthetic/F/brief-12-s5.mid,b757b8e18c942ceba953a8dd1620fd5224ebdb54f2bb32f1f40815d24d8f91fb,0,C:/synthetic/O/brief-12-s5.mid,3c9c66e53d049082d36306ffc5f5e6fa9c0eadcde1f72edb32253c8102934a30,0,yes
    28> 27,brief-13,4,C:/synthetic/F/brief-13-s4.mid,6616a64e54a79cb9f25c9361a98e209ee77a8844016265a0d6fb76dde7dafb69,0,C:/synthetic/O/brief-13-s4.mid,ec392fec7dd99e98801b94f8a8fccfb9ad6a658cbc933e6bbcfb91f98287c08c,0,yes
    29> 28,brief-13,5,C:/synthetic/F/brief-13-s5.mid,624bc0202f352f74156442b8c950dae5aa4fbd31a78ba1032ad12aba3bb3b283,0,C:/synthetic/O/brief-13-s5.mid,d820785660644c69999019773d30c7ee0fa5bdc8bbd192fc716304f1014b0bea,0,yes
    30> 29,brief-14,4,C:/synthetic/F/brief-14-s4.mid,2369872c733b20356748c2766c007856d98000d63fea735ff3cd289a238592a0,0,C:/synthetic/O/brief-14-s4.mid,1cafbd2551dab220e2c4a7aa1ceba0d427dcfcd13c545ea924f82e7bfbf04252,0,yes
    31> 30,brief-14,5,C:/synthetic/F/brief-14-s5.mid,b39a45764d4cfb1863167f3ce9dfe8783e888b61fa563e665a10930ccc42b9d8,3,C:/synthetic/O/brief-14-s5.mid,4d9c9de466689aaf4b39ec35c9b097fd04676d9a590179655b9370ba1f94b620,0,no
    32> 31,brief-15,4,C:/synthetic/F/brief-15-s4.mid,459c0b1f479a574ebf11ac1319fadfddffb21d735f099078f6b5ab6a4f00061c,0,C:/synthetic/O/brief-15-s4.mid,e681a57307af024473e9fd156afa023a32fd410181b5767b264ee28c3c0a398b,0,yes
    33> 32,brief-15,5,C:/synthetic/F/brief-15-s5.mid,1af8760fa85c6224920f8ff4f50f4d0b0c47be685e93a4951d4f07b73661b4ea,3,C:/synthetic/O/brief-15-s5.mid,0b85a951bf902e1550e63e59cad55d534543a624627d22f99bad3f946296fd52,0,no
    34> 33,brief-16,4,C:/synthetic/F/brief-16-s4.mid,6e15dacd08b772cbeebedf0ab864dee98229b1f304eb05d3091ab9f697c398ec,0,C:/synthetic/O/brief-16-s4.mid,e3c072bd41ddf8f58b44c32a4c093cd7a793f94c27a2c6c038f3aa3a0b37254d,0,yes
    35> 34,brief-16,5,C:/synthetic/F/brief-16-s5.mid,ca51543f5c58c58a7bb3392e868313795430608aa1cd3c7fe766454c07f04e51,3,C:/synthetic/O/brief-16-s5.mid,0df50ae8bceda1ed791a527cc99907dcc830b2a8d64f14697f1341d880e5c9d2,0,no
    36> 35,brief-17,4,C:/synthetic/F/brief-17-s4.mid,59a1dbdd04c44e13c96964ef5fef5f27862210191922388f753e5044847998a5,0,C:/synthetic/O/brief-17-s4.mid,2cdc4bcc258635e442570eb983923d100820f3a0a23d302e4050a84bbda350ac,0,yes
    37> 36,brief-17,5,C:/synthetic/F/brief-17-s5.mid,710702c107ca4140bc6c9376d80f249916c7d4d150e041ea6ca9133581f538fc,3,C:/synthetic/O/brief-17-s5.mid,04354d1dc7eb178d68bdeadfdce0024af61f52b8e799499caba4bc05d3146080,0,no
    38> 37,brief-18,4,C:/synthetic/F/brief-18-s4.mid,23156594d0273f35552dc0cae8db24085072b7086dfda31cc0767db492e91f2b,3,C:/synthetic/O/brief-18-s4.mid,b9619e6721aad9215690d2f5f62ae43664f3f78a705b68d5a9fa9681d99e0ffa,0,no
    39> 38,brief-18,5,C:/synthetic/F/brief-18-s5.mid,81bc983389ffc562ffdcd26d0c4ab91e301a3a42a2f246e9a685ae6781a95977,3,C:/synthetic/O/brief-18-s5.mid,9aa0b9dd4d7438b2bb3624b68be4a4dc2aec89969d2322e9df39ea38b23aa39a,0,no
    40> 39,brief-19,4,C:/synthetic/F/brief-19-s4.mid,597c5cf0d02bed8059f172b22e66f020b5959e796437451e014b515056e5dd3d,3,C:/synthetic/O/brief-19-s4.mid,bcf14042943bfde9134805b5a13211a8de1cf079e9e03c7228c0f6884ed1761b,0,no
```
[passage cut at 40 lines]

### Candidate items

**A. RP-133** Argument C16: Explicit rhythmic and expressive parameters can improve control of measurable performance 

- Scope: Argument C16: Explicit rhythmic and expressive parameters can improve control of measurable performance 
- Acceptance: After the C16 evidence tasks: write the claim's argument in argument-map.md - claim as finally worded, warrant (why the four reasons together entail it), scope qualifiers, the strongest counterargument from counterarguments.md with rebuttal or concession, the experiment results (X1-X7) that bear on it, and its links to other claims (which claims it supports or depends on) in the combined thesis. Independent adversarial check of the node; manuscript sentences updated to match. Every finding of the red team RP-153 (evidence/literature/redteam-C16.json) is answered in the node and in evidence/literature/C16.json (rebuttal with evidence, narrowed wording, concession or dropped reason); the node may not close while a finding is unanswered.

**B. RP-239** Role agents versus a budget-matched single agent

- Scope: Research question: Do separate role agents (and fixed per-role budgets, gatekeeping roles, personas) beat one budget-matched agent that follows the same role split? Further analysis: design a matched-budget comparison on recorded or offline material, literature check of contrary sources, and an owner ruling on any paid arm. Findings table: research/paper:docs/lab/paper/findings/RP-239.tsv (38 c-research rows: 35 research, 3 engineering/Codex). Drafted 2026-12-11 under rp-findings-design.md v1 (owner ruling ~18:10 EST relayed by the PM: research and information-only findings go into the research ledger for further analysis), from merged/c-subtypes.tsv (research) and claude-c-subtypes-001.tsv on review/discovery (engineering and Codex). Each source row's crosswalk becomes r:RP-239. Bound 2026-12-11 under the owner's ruling (~18:10 EST via the PM): "research and information only findings needs to go into the research ledger for further anaylsis"; design docs/lab/idea-inventory/rp-findings-design.md (PM accepted; findings tables stay on research/paper and review/discovery).
- Acceptance: Every row of the findings table has a rationale and a reopen_if; the named analysis is done or an owner ruling is recorded; every row ends closed (information only, kept), proposed (new MG ask to engineering, with evidence) or reopened

## M04

### Source passage

`docs/lab/paper/v2/reproduction-rules.md` lines 12-18

```
    12  ## 1. Units of comparison
    13  
    14  | Artifact | Track A (independent Windows host) | Track B (Linux, same commit, no patches) | Track C (pre-freeze equivalence, old vs simplified code, dev inputs only) |
    15> |---|---|---|---|
    16  | Realised notes per song, seed, arm and track (`notes_sha256` / `identity_sha256`) | identical | identical | identical |
    17  | Stored SMF files | byte-identical | reported only; a writer difference is a finding, not a failure, if the note hashes match | byte-identical |
    18  | `raw.json` (E39 sources) | byte-identical | values within the metric tolerances below; units, rows and statuses identical | byte-identical |
```

### Candidate items

**A. RP-222** Reproduction tracks (R19-11)

- Scope: Windows, WSL and macOS legs at one SHA, labelled exact / tolerance / unavailable; a patched build is never "same-commit". Origin/state: new; folds RP-H (REV-13); cites done RP-033 (Replication). bound 2026-12-10 from alloc-research.md (owner 18:05 'Draft and bind tonight'); steer.md 844e3741f.
- Acceptance: Each leg has SHA, label and log; reproduction labels from MG-1162 used (each leg exactly one of exact / tolerance / unavailable, b148 A2-5)

**B. MG-907** `mg_evidence equiv`: the Track C old-vs-new runner and comparator with the reproduction-rules tolerances

- Scope: New `mg_evidence equiv run --entry Exx --old-rev REV --inputs dev|synthetic|planted` (exports the pre-migration scripts/experiments tree at REV to a temporary folder, runs the old and the new analysis on the same build and the same inputs, in separate run folders; the input classes are those of equivalence-checklist.md 1.3: D, S from non-registered seeds, P and I, where class I compares only intermediate artifacts such as realised-note hashes, per-unit metric tables and parse or compile records and the tool computes no statistic, interval, p or outcome on them) and `mg_evidence equiv compare A B` (canonical JSON comparison of result.json, raw.json, songs/index.csv and manifest input hashes; reproduction-rules.md section 1 Track C identity, section 2 tolerances only for float_order with the recomputation proof, closed cause list of section 3, plus library_unspecified for a value that depends on library behaviour, which is reported as not reproduced and never as a pass; run-specific fields excluded by name) and `equiv report` (the per-entry log). It refuses any input path under out/r6-holdout or its backup and any registered evaluation input set. repository tooling under tools/evidence, links mg_core only (JSON, sha256, statistics), never Qt, no network connection; canonical JSON with a schema under docs/cli/schema/; tests on planted fixtures only
- Acceptance: planted pairs: identical runs pass; a changed note, count, category, sign or reason fails with the first differing value; a float difference inside tolerance passes as float_order and outside fails; a registered or holdout input path, a sealed brief or a registered seed list for an S input is refused before anything runs; a class I run that would compute a statistic is refused; estimates of S runs appear only in the tool output, never in the report text; output byte-identical on repeat; tests named here pass; `ctest --preset windows-msvc-release -R "^(evidence\.r7_equiv_compare|evidence\.r7_equiv_refuses_registered)$"` passes

**C. MG-917** `studio smf dump`, `studio smf diff` and `studio smf write`

- Scope: New `studio smf dump --input F.mid [--notes] [--maps]` (tracks, events, notes, tempo and metre maps, ppq) and `studio smf diff --a F --b G [--what events|notes|maps]` (identical, first difference, onset and pitch F1) over src/midi/smf.cpp, replacing smf.py read, notes, maps and first_difference and the e07 diff. Qt-free mg_core, registered in the studio catalog for both hosts with the mg.studio.cli/1 envelope, exit-code table, parameter schema, catalog docs and generated client wrapper; canonical JSON output (sorted keys, LF, shortest round-trip floats), no clock, host or absolute path outside an `environment` block, seeded draws only; tests use hand-built and existing dev fixtures and never read registered evaluation inputs or out/r6-holdout Also (merged MG-917, room for the orchestration and harness groups): New `studio smf write --from notes.json --out F.mid [--like SONG]` replacing smf.write, the e59 private writer and validity.py vlq and smf_bytes. Qt-free mg_core, registered in the studio catalog for both hosts with the mg.studio.cli/1 envelope, exit-code table, parameter schema, catalog docs and generated client wrapper; canonical JSON output (sorted keys, LF, shortest round-trip floats), no clock, host or absolute path outside an `environment` block, seeded draws only; tests use hand-built and existing dev fixtures and never read registered evaluation inputs or out/r6-holdout
- Acceptance: dump and diff equal smf.py on the dev SMF fixtures (every event, every map); F1 equals e07 on planted edits; bytes equal smf.write, e59 write_smf and validity smf_bytes on their dev inputs (pinned hashes); tests named here pass; `ctest --preset windows-msvc-release -R "^(core\.r7_smf_dump|cli\.r7_smf|core\.r7_smf_write|cli\.r7_smf_write)$"` passes

**D. RP-169** Studio CLI scriptability matrix for the Round 6 experiments: for each experiments-r6.md entry, which steps the existing midigenesis/midigenesis_ws CLIs already run (verified by running them), which are missing, and a minimal CLI contract for the gaps

- Scope: Studio CLI scriptability matrix for the Round 6 experiments: for each experiments-r6.md entry, which steps the existing midigenesis/midigenesis_ws CLIs already run (verified by running them), which are missing, and a minimal CLI contract for the gaps
- Acceptance: docs/lab/eng-support/cli-scriptability.md: per-experiment step table (exists/missing, command tried, exit code), a consolidated list of missing commands with proposed syntax, JSON output fields and exit codes, mapped to R6 feature ids

**E. MG-015** MIDI SMF writer

- Scope: Write type 1 conductor track and synchronized instrument tracks, note events and meta.
- Acceptance: Readback with independent parser verifies ticks, channels, tempo, meter and end of track.

## M05

### Source passage

`docs/lab/ep-pilot/REPORT.md` lines 131-137

```
   131  7. **Transforms change how a melody fits the chords:**
   132     - TRANSPOSE is chromatic, so it must map key to key.
   133     - INVERT stays in the key only around the scale's symmetry axis (degree 2 of a major key).
   134>    - AUGMENT moves weak-beat notes onto strong beats. By hand count, TIDE augmented over its original chords would
   135       put 2 of 6 strong-beat onsets on non-chord tones; the outro was re-harmonized with Bm7 and F#7sus4 instead.
   136     - No transform turns a 4/4 motif into 3/4, so the planned 3/4 closer was dropped.
   137  8. **S1 and S2 can't run one after the other.** The signature and the motifs' chord contexts fix the chorus loops,
```

### Candidate items

**A. RP-088** Evidence C13-R3: Because optimizing hard against a proxy can raise the proxy while lowering the target (sho

- Scope: Evidence C13-R3: Because optimizing hard against a proxy can raise the proxy while lowering the target (sho
- Acceptance: Raise C13-R3 from 2 to >=3 verified full-text links (target 3), with >=1 direct link if any exists (currently 1 direct); otherwise record the searches that show none. Add an argument note: how the links jointly entail the reason, and the strongest counterevidence answered or conceded. Each new link: identity checked (Crossref/DataCite/arXiv), lawful open-access full text downloaded and cached under out/paper-cache with sha256 and source URL, locator read, own paraphrase, directness and counterevidence recorded; search log and screening updated; independent re-review passes; tools/integrate.py rerun.

**B. MG-619** MGL plan lint

- Scope: Add `mgl validate --lint` and an MCP lint tool checking role gate ranges and engine register minimums against REGISTERs, one sustained harmony part per band per section, theme length against loop length, bar sums and bar-line crossings, THEME strong beats against the plan's chords, duplicate names and the MIDI channel budget, each finding with a fix hint (research EP-24)
- Acceptance: Each lint rule has a positive and a negative fixture; every pilot P0 round-1 failure (role ranges, the 24-semitone minimum, KEYS-PAD band overlap) and the P1a cases (duplicate names, more than 15 melodic tracks without CHANNEL, melodic tracks without REGISTER as a warning) are flagged before compile; the final P0, songs2 and repaired corpus plans report nothing; lint never changes the plan

**C. MG-160** MGL preview and dry run

- Scope: Produce resource estimate, semantic diff and diagnostics without executing generation.
- Acceptance: No score mutation during preview; bounded compile time.

## M06

### Source passage

`docs/lab/research-review-audit/rev17-doi-check.md` lines 35-47

```
    35  | Year | 2023 | 2023 | match |
    36  | Venue | manuscript: Proceedings of the 4th Conference on AI Music Creativity (AIMC 2023); sources.csv: Zenodo | Zenodo, AIMC community, AIMC ISBN | match (the PDF prints "AIMC 2023"; the edition number is not in the registry record) |
    37  
    38> ## Fix
    39> 
    40> None needed. The fix from rev17-leftovers.md section (c) is already in the manuscript:
    41> 
    42> - docs/lab/paper/manuscript.md:1377 (old 1046, then 1050): "- Okuda and Jo (2023). ... doi:10.5281/zenodo.8329764."
    43>   -> "- Tomoki Okuda and Kazuhiro Jo (2023). ... doi:10.5281/zenodo.8329764 (Zenodo concept DOI; the version read is
    44>   doi:10.5281/zenodo.8329765)."
    45> 
    46> sources.csv:649 keeps the single author as given by OpenAlex and DataCite. That is a registry field, not a citation
    47> error, and the row's used_in name is "Okuda and Jo". The row 48 item in rev17-findings.csv is settled: keep 8329764.
```

### Candidate items

**A. MG-1120** F43-D6 Manuscript readers

- Scope: `tools/evidence/tables.h` (`kManuscriptFile`) and `tests/r6/paper/drift/drift.cpp` (`governance.r6_drift_*`) read `manuscript.md`; its path stays, but appendices A-J move to topic 3, so both readers are re-checked against the rewritten file; the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e), id D6. Group G22 (Wave 5). Start: after the experiments end. Files: tools/evidence/tables.h, tests/r6/paper/drift/drift.cpp. Shared files: none
- Acceptance: `governance.r6_drift_*` and the tables output pass on the rewritten manuscript; no table source left in a moved appendix; the feature's spec names the tests for each

**B. MG-383** Version diff

- Scope: Compare notes, chords, section metadata, plan and constraints by stable identity
- Acceptance: Independent fixtures detect additions/removals/moves and changed locks

## M07

### Source passage

`docs/lab/research-review-audit/agents-1210b/b95/fixtures/t1b/L2-cut/notrun-lock.jsonl` lines 1-10

```
     1> {"arm": "claude-tools", "prompt": "P021", "seed": 4, "reason": "blocked (run lock), retry when free"}
     2> {"arm": "claude-tools", "prompt": "P022", "seed": 4, "reason": "blocked (run lock), retry when free"}
     3> {"arm": "claude-tools", "prompt": "P023", "seed": 4, "reason": "blocked (run lock), retry when free"}
     4> {"arm": "claude-tools", "prompt": "P024", "seed": 4, "reason": "blocked (run lock), retry when free"}
     5> {"arm": "claude-tools", "prompt": "P025", "seed": 4, "reason": "blocked (run lock), retry when free"}
     6> {"arm": "claude-tools", "prompt": "P026", "seed": 4, "reason": "blocked (run lock), retry when free"}
     7> {"arm": "claude-tools", "prompt": "P027", "seed": 4, "reason": "blocked (run lock), retry when free"}
     8> {"arm": "claude-tools", "prompt": "P028", "seed": 4, "reason": "blocked (run lock), retry when free"}
     9> {"arm": "claude-tools", "prompt": "P029", "seed": 4, "reason": "blocked (run lock), retry when free"}
    10> {"arm": "claude-tools", "prompt": "P030", "seed": 4, "reason": "blocked (run lock), retry when free"}
```

### Candidate items

**A. MG-135** Release candidate

- Scope: Create reproducible release notes, versioned binaries if permitted, checksums and known limitations.
- Acceptance: Install on clean native Windows and run smoke; do not tag or publish without authorization.

**B. MG-341** In-flight uncertainty

- Scope: Distinguish never sent, dispatched, response incomplete and committed outcomes
- Acceptance: Restart does not auto-resend unknown billable request; user sees explicit retry choice

**C. MG-853** Checks batch: docs check, MGL grammar, release docs and online-offer docs

- Scope: Port these checks to `mg_repo_check` subcommands (one subcommand per script, same options where the tests pass them, same defect wording where a test or a guide matches it) and switch their CTest registrations to the subcommand under the same test names: docs_check.py (the program runs it verifies are executed by a `cmake -P` driver with execute_process; mg_repo_check compares the captured outputs), check_mgl_grammar_doc.py, release_docs_check.py, online_offer_docs_check.py. docs_check's sample regeneration keeps the sample files byte-identical. The Python harnesses under tests/scripts/ that drive the ported checks (the 'via harness' column of docs/lab/process/cleanup-2026-12/scripts-inventory.md) are folded in: a negative case becomes a fixture file plus a `WILL_FAIL` or `PASS_REGULAR_EXPRESSION` test, a multi-step case becomes a `cmake -P` driver; no harness stays in Python. Parity before deletion: before a Python or PowerShell file is deleted, its C++ or CMake replacement is run beside it on the current tree and on every planted negative fixture of its tests, and both verdicts (exit code and the defect lines) are recorded in .autonomy/evidence/<MG>/parity.md; the old file is deleted in the same commit that switches its CTest registration; `ctest --preset windows-msvc-release -N` lists exactly the same test names before and after (the list diff is recorded). Portable rule (owner, docs/lab/process/scripts-consolidation-plan.md): standard C++20 plus CMake and CTest only; no windows.h, COM, .NET, Win32 calls, `cmd` or `powershell` in the new code or its CMake; running programs, timeouts, logs and hashes go through CMake (`execute_process`, `file(SHA256)`, `string(JSON)`) and CTest (`TIMEOUT`, fixtures, `WILL_FAIL`, `PASS_REGULAR_EXPRESSION`, `SKIP_RETURN_CODE`); Qt-free, offline, no download
- Acceptance: every listed CTest name still exists and passes on main, each negative test still fails on its planted defect, the parity record shows identical verdicts for all 4 ported scripts, `git ls-files` no longer lists them or their harnesses, and governance.r6_repo_check_batch_parity passes; tests named here pass; `ctest --preset windows-msvc-release -R "^(docs\.check|docs\.mgl_grammar_complete|docs\.mgl_grammar_complete_negative|governance\.release_docs|governance\.release_docs_negative|docs\.online_offer_policy|governance\.r6_repo_check_batch_parity)"` passes

## M08

### Source passage

`docs/lab/research-review-audit/rc1-disclosure-register.md` lines 764-770

```
   764      - **What happened:** E32-r2 ended run_failed, result not_run, reason `analysis_error: RuntimeError`, with no message
   765        or input line. Engineering's diagnosis (f1f4240ab on round8/e32-nonfinite) found that fold A's cross-fit
   766        threshold was k = +inf, a registered candidate meaning "flag nothing" (e32.cpp:506-521 at 3190b5597). The analysis
   767>       wrote it raw to /result/primary/thresholds/A, and the canonical writer refuses a non-finite number. A backlog fix
   768        (round8/e32-nonfinite c268946b9) writes non-finite values as null with `k_status` "infinite" or "not_a_number"
   769        and changes nothing else. Byte-identity against a frozen-equivalent build was shown on five finite planted cases
   770        (report.json bfaf89b7…55cf). The analysis step alone was re-run on E32-r2's recorded results, hash-checked, with
```

### Candidate items

**A. MG-952** `mg_evidence run` rendering: result.md, the wording guard, the deviation report and the manifest

- Scope: Moves result.md rendering, the null-result wording guard, deviations.md and manifest writing from run_experiment.py into `mg_evidence run`. Equivalence-checklist.md section 5 row(s) O2 (run manifests) and O5 (wording lint). Repository tooling in mg_evidence (tools/evidence; links mg_core only, never Qt, no network connection, git through the existing process helper), canonical JSON with schemas under docs/cli/schema/. The Python it replaces stays as the oracle until the removal group R makes it a thin wrapper
- Acceptance: result.md and deviations.md are byte-identical to run_experiment.py on mock runs and manifests differ only in the 5.3 fields; the wording guard flags the same planted null-result sentences (one per banned wording); rows O2 (run manifests) and O5 (wording lint) with their planted cases; acceptance is research's equivalence-checklist.md section 5: old vs new only on mock or dry-run runs on dev and synthetic data and on dev operator transcripts with planted copies (5.1), never registered mode, the holdout, its backup or the sealed briefs, and the slot agent never runs a registered entry on registered inputs; compared mechanically by `mg_evidence equiv`; rule 5.3: only the manifest and journal fields listed in the path map before merge as code identity may differ, and any other difference returns the group; the row's planted cases give the same verdict and record old and new; path-map rows (old path, new command, commit, test names) and the orchestration section of the equivalence report are delivered and research checks them at merge; tests named here pass; `ctest --preset windows-msvc-release -R "^(evidence\.r7_run_rendering)$"` passes

**B. MG-1118** F43-D4 X1 census input

- Scope: `tests/cmake/x1_census.cmake` (`regression.x1_census`) reads `exp/briefs.json` (sha256-pinned) and cites `exp/x12_run.py`; move the input to `tests/fixtures/` unchanged or read it by pinned commit; the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e), id D4. Group G22 (Wave 5). Start: after the experiments end. Files: tests/cmake/x1_census.cmake, the input. Shared files: none
- Acceptance: census identical; `briefs.json` sha256 equals the `artifact-manifest.json` pin; the feature's spec names the tests for each

**C. MG-521** MIDI input

- Scope: Optional approved native Windows MIDI input adapter, device selection and disconnect handling
- Acceptance: Mock and actual device evidence separate; no automatic recording

**D. MG-1111** E32 album route: auto album records an mg.album/1 revision

- Scope: auto album stores an mg.album/1 album revision from its track branches, so `album duplicates` and the other album commands see the album it made (owner decision, lead session 2026-12-10, verbatim: "Auto album saves an album"). Today the auto album route (src/composer/autonomous_album.cpp, src/cli/studio_auto.cpp) leaves track branches but no album revision, so the E32 album route has no album for the MG-746 near-duplicate guard to read. The E32 step list (tools/evidence/entries/e32.cpp) gains the album step, and a test runs the real studio, not the simulated one. The MG-746 guard and its exemption are unchanged. Handle E32 album route; group G17 (Wave 3). Start: X06. Files: src/composer/autonomous_album.cpp, src/cli/studio_auto.cpp, src/workspace/album_store.cpp (album revision write only), tools/evidence/entries/e32.cpp, their tests. Shared files: none. Draft predecessors: MG-746. Effort about 4 h
- Acceptance: after `studio auto album` on a development brief, the workspace holds an mg.album/1 revision naming every track branch the run made, and `album duplicates` and the other album commands read it; the E32 step list includes the album step; a test against the real studio binary (not the simulated studio) proves both; no provider call; the feature's spec names the tests for each

**E. MG-951** `mg_evidence run --entry`: the run_experiment.py Context, run folder, checks and song keeping

- Scope: Moves the run_experiment.py Context where it does more than call the CLI into C++: the run folder, the seven pre-analysis checks through `mg_evidence preflight`, workspace import, the MCP and legacy routes, song keeping with songs/index.csv, the endpoint poller hook and result validation; the analysis step stays the entry's short Python script, given a thin context object (the studio client and `write`) that forwards to these commands. Equivalence-checklist.md section 5 row(s) O3 and O10. Repository tooling in mg_evidence (tools/evidence; links mg_core only, never Qt, no network connection, git through the existing process helper), canonical JSON with schemas under docs/cli/schema/. The Python it replaces stays as the oracle until the removal group R makes it a thin wrapper
- Acceptance: run folders, songs/index.csv and manifests equal run_experiment.py on mock runs of the wave 1 entries; one planted fault per preflight check (7 cases) and the 3 planted result faults (adjusted p in the raw field, unknown registry key, cluster count below the minimum) stop at the same check with the same problem code; rows O3 and O10 with their planted cases; acceptance is research's equivalence-checklist.md section 5: old vs new only on mock or dry-run runs on dev and synthetic data and on dev operator transcripts with planted copies (5.1), never registered mode, the holdout, its backup or the sealed briefs, and the slot agent never runs a registered entry on registered inputs; compared mechanically by `mg_evidence equiv`; rule 5.3: only the manifest and journal fields listed in the path map before merge as code identity may differ, and any other difference returns the group; the row's planted cases give the same verdict and record old and new; path-map rows (old path, new command, commit, test names) and the orchestration section of the equivalence report are delivered and research checks them at merge; tests named here pass; `ctest --preset windows-msvc-release -R "^(evidence\.r7_run_entry|research\.r7_runner_context)$"` passes

## M09

### Source passage

`docs/lab/research-review-audit/agents-1210b/h1-staging/wall_ms-trace.md` lines 1-40

```
     1> # wall_ms trace at 3190b5597 (research §143)
     2> 
     3> Verdict: MAPPABLE, with one caveat. Each wire `result` row's wall_ms is one HTTP POST, timed from just before the
     4> adapter call to the complete (non-streamed) body, with no retries, waits, rollover or failover inside it. It also
     5> includes a small amount of per-request client work: DNS, a new TCP+TLS connection, a credential read, and building and parsing the JSON body.
     6> 
     7> 1. Chain position. tests/tools/real_validation.cpp:1343 sets `o.innerGuard` to WireGuard. src/qt/provider_factory.cpp:262-265
     8>    wraps the raw adapter first (`inner{"adapter"}`, :255-258). Only after that come key_ring (:267), consent_gate (:268),
     9>    persistent_budget (:270-278), failover_policy (:279-292), budget (:293-309), privacy (:313), persistent_audit, audit
    10>    and validation (:314-334). So `inner_` is the bare ClaudeMessagesProvider (provider_factory.cpp:49-50). Every wrapper
    11>    listed in the question sits OUTSIDE wall_ms.
    12> 2. Outer layers re-enter WireGuard once per attempt. KeyRolloverProvider::send makes "exactly one call; never repeated
    13>    here" (src/ai/key_ring.cpp:616,627). The BudgetedProvider pacing sleep (src/ai/budget.cpp:455) and retry wait (:537)
    14>    happen around `inner_.send` (:523), so outside the timer. Retries are off in any case: maxRateLimitRetries = 0
    15>    (real_validation.cpp:1336; provider_factory.cpp:197-203). A rollover resend or a tool-loop turn therefore gets its own
    16>    dispatch/result pair with its own wall_ms. It is never added into an earlier row.
    17> 3. Timer. t0 is taken just before `inner_.send(req)` and ms just after (real_validation.cpp:472-474). The value is written
    18>    as `o["wall_ms"]` (:517). The `s_->wallMs += ms` total (:493) is a run sum, so do not use it as latency.
    19> 4. Adapter, one request. ClaudeMessagesProvider::send (src/qt/claude.cpp:189-310) runs local checks, reads the credential
    20>    (Credential Manager through src/qt/key_ring_vault.cpp:60-66), builds the body (:227) and makes ONE call,
    21>    `guardedPostJson` (:269). It does not loop, retry or run tools. Tool calls are returned to the caller.
    22> 5. HTTP, waits for the last byte, no streaming. real_validation.cpp:1296 sets `cc.stream = false`, so there is no onChunk.
    23>    guardedPostJson (src/qt/llm.cpp:276-389) resolves DNS (:290-294) and creates a fresh QNetworkAccessManager, so each
    24>    request opens a new connection. Redirects are never followed (:303). The body is a one-shot upload that is never
    25>    resent (:325). The code waits in `loop.exec()` until `finished` (:369) and then calls `readAll()` (:374).
    26>    So the timer stops after the last response byte.
    27> 6. Rows to exclude. Pre-send refusals (consent, missing credential, policy) also write a result row with a near-zero
    28>    wall_ms; they are marked `failed_before_sending` (:524). Timeouts and cancellations end at the abort, not the last
    29>    byte. Keep only ok rows, or HTTP-status rows that are not failed_before_sending.
    30> 
    31> Caveat for the write-up: wall_ms is client-side end-to-end time for one request. It includes connection setup and
    32> light local serialisation (milliseconds), not server time alone and not time to first token.
    33> Other fields named wall_ms (real_validation.cpp:2102, :2579, :2943, :4493) are song-, window- or run-level summaries
    34> that cover many requests and local work. They are NOT mappable to latency. Use only wire.jsonl `event:"result"` rows.
    35> 
    36> ## 8555d5e46 (reserve lane: --session-output-tokens)
    37> 
    38> Verdict: MAPPABLE, same definition as 3190b5597. The diff touches only tests/tools/real_validation.cpp (+139/-15).
    39> provider_factory.cpp, key_ring.cpp, budget.cpp, keyfile.cpp, claude.cpp and llm.cpp are unchanged.
    40> - Writer: tests/tools/real_validation.cpp:533. Timer: :488-490, around `inner_.send(req)`. The WireGuard block (:456-546)
```
[passage cut at 40 lines]

### Candidate items

**A. MG-493** Provider failover policy

- Scope: Honor existing authentication handling; no switching accounts to evade limits, no automatic remote fallback
- Acceptance: Rate-limit/spend errors pause with manual authorized choice and accounting

**B. MG-485** Provider budget ledger

- Scope: Persist session and per-role reservations, attempts, actual/estimated usage and failure states
- Acceptance: Concurrent calls cannot overspend configured reservation; restart retains usage

## M10

### Source passage

`docs/lab/paper/v2/reproduction-rules.md` lines 71-80

```
    71  
    72  - Freeze commit: `3190b5597e03c27e7654af6060f7b9c455e4675c`. Freeze record commit: `3b30d4a9b`. Bin-root:
    73    `out/r6-evidence/3190b5597e03c27e7654af6060f7b9c455e4675c/`.
    74> - Release-folder identity: the sha256 and size manifest of all 46 files in `<bin-root>/release` at commit `cddd8b152`
    75>   (`docs/lab/engineering/rounds/round6/bin-root-release-manifest.txt`, blob sha256 f3557d99...). The build is not
    76>   byte-reproducible: the T017 rebuild matched every version field, but 7 of 8 binary hashes differed. These bytes are
    77>   therefore the only exact identity of what ran.
    78  - Environment: `freeze-env.json` (sha256 0e65b221...) and the Qt listing `qt-listing.txt` (sha256 3aa654f4...), as
    79    recorded at the freeze.
    80  - The RC1 runs are exploratory (owner, 2026-12-09). The labels above are unchanged. A same-host recomputation is not
```

### Candidate items

**A. MG-1188** Rename round test sub-folders

- Scope: tests/governance/r6, r7, r8, tests/ledger_cpp/r8, tests/journeys/r6 (128 files) by purpose. Research B25: tests/r6 and tests/r7 (3,301 files) lose their round names through MG-1033's capability moves; this row checks none remain
- Acceptance: must match `governance.no_round_wording` = 0 in its area and `ctest -N` test count old = new 0 tests/r[5-8] or tests/round* folders remain after MG-1033

**B. MG-1012** F27-B Byte-equal release-folder manifest

- Scope: byte-equal release-folder manifest ("sha256 size path") from two build folders, checked in CI. /Brepro is already on; the work adds path embedding (/d1trimfile, /PDBALTPATH, -ffile-prefix-map) and timestamps. Handle F27-B; group G3 (Wave 1). Start: PRE (implementation); WIN (localisation on new dev rebuilds, never out/r6-evidence); X06 (fixed build root, post-X06 study build only). Files: cmake/MidiGenesisCompilerFlags.cmake (repro block), cmake/repro_manifest.cmake (new), CI job. Shared files: S3, S5. Draft predecessors: MG-1011
- Acceptance: R8F27 repro item (F27 note §5; master plan AC to be added in the amendment window) (round8-master-plan.md section 6); the feature's spec names the tests for each

**C. MG-1013** F27-C Tools, tests and research-tools build option split

- Scope: tools/tests/research-tools option split (MIDIGENESIS_BUILD_RESEARCH_TOOLS), core-only build, oracle warning level, incremental rebuild, FP flags. The paid program split is MG-1081. Handle F27-C; group G3 (Wave 1). Start: PRE. Files: root CMakeLists.txt options, tools/CMakeLists.txt, cmake/MidiGenesisCompilerCache.cmake. Shared files: S5, S6. Draft predecessors: MG-1006 (link graph)
- Acceptance: R8F27-AC01, AC02, AC03, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each

## M11

### Source passage

`docs/lab/process/documentation-modernization.md` lines 13-19

```
    13  | DOCMOD-03 | 3B | Deterministic Spec Kit extraction and traceability |
    14  | DOCMOD-04 | 4A | Exact frozen paths and bytes; read-only views |
    15  | DOCMOD-05 | 5B | C++ extraction and validation; Sphinx rendering |
    16> | DOCMOD-06 | 6B | Annotated archive tag, original history, migration catalog |
    17  | DOCMOD-07 | 7B | arc42, ADRs and Diátaxis |
    18  | DOCMOD-08 | 8B | Consolidated active steering register and canonical role prompts |
    19  | DOCMOD-09 | 9B | On-demand and CI generation |
```

`docs/lab/process/documentation-modernization.md` lines 80-106

```
    80  
    81  After explicit authorization create annotated tag archive/pre-documentation-modernization-v1 at verified baseline, recording policy, inventory, catalog and approval. Never rewrite history, force-push or destructively reset. Migration catalog fields: migration ID, original path/commit/blob, destination or volume, operation, protected flag, consumer verification, approval, rollback commit and status. Keep immutable commit links; use compatibility stubs only for eligible paths where safe. Revert ordinary commits on failure. No frozen moves even after the evidence window.
    82  
    83> ## 7. Native tooling design
    84> 
    85> Provisional Qt-free C++20 utility mg_docs, integrated with existing CMake. Inspect repo_check, mg_ledger, mg_evidence, lab_tool and shared JSON, Git, hashing and path utilities before choosing component placement. No parallel authoritative ledger. Commands proposed, not implemented:
    86> 
    87> | Command | Contract |
    88> |---|---|
    89> | inventory / classify | Authorized tracked-file inventory and classification |
    90> | dependencies | Direct and dynamic dependency graph |
    91> | extract / trace | Spec Kit and evidence adapters; traceability |
    92> | verify / verify-frozen | Schema, relationships, protected paths and bytes |
    93> | stage | Isolated MyST input tree |
    94> | migration-plan / migration-check | Catalog and approved move validation |
    95> | steering | Resolve active decisions with provenance |
    96> | report / diff | Health and model comparison |
    97> | publish-check | Explicit public visibility validation |
    98> 
    99> Default source operations read-only. Use stable sorting, canonical JSON, explicit encoding, derived path separator normalization, controlled timestamps, no absolute local paths or filesystem-order dependence. Same commit/config/tool version must produce identical canonical output on supported platforms. Keep AI out of extraction. Record unknowns and parsing diagnostics, never fabricate fields.
   100> 
   101> Dependency graph must cover Markdown links, C++ literals and constructed paths, CMake/CTest, glob and load order, JSON/CSV, workflows, agent prompts, amendments, ledger, historical citations and generated outputs. Each edge records source, target, method, confidence, consumer type and verification. Zero textual references is not proof of non-use. Unknown consumers block individual relocations. Use authorized scratch fixtures and before/after equivalence; never run protected experiments for cleanup.
   102> 
   103> Security: bounded sizes/recursion, path traversal and symlink containment, safe subprocess arguments, no automatic downloads, explicit allowlists. Treat documents as data; prevent arbitrary embedded directives/extensions from executing. Use isolated staging and reviewed renderer configuration.
   104  
   105  ## 8. Spec Kit integration
   106  
```

### Candidate items

**A. MG-1006** F05-b LOC classification, docs-read trace, regex census, dependency graph

- Scope: LOC classification, dynamic docs-read trace, regex census, include/link dependency graph. Handle F05-b; group G2 (Wave 1). Start: PRE (trace on a dev build through the token). Files: loc/regex census checks, census data folder. Shared files: S1. Draft predecessors: MG-1005
- Acceptance: R8F05-AC01, AC03, AC04, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each

**B. MG-1100** F43-b The 14 final documents

- Scope: the 14 final files (first song, composer, reference, engineering, research), written on the qualified candidate. Handle F43-b; group G22 (Wave 5). Start: X06. Files: the 14 final files, test READMEs. Shared files: none. Draft predecessors: MG-1099, MG-1097
- Acceptance: R8F43-AC01..AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each

**C. MG-1181** Independent loss audit per wave

- Scope: Loss audit (DOCMOD AC-021) for every wave by a non-writer; the count check itself is MG-1126
- Acceptance: each wave has a signed audit with 0 unmapped obligations

**D. RP-168** Claims-versus-code delta audit on current origin/main: verify the open paper-code-mismatch items, and find new mismatches between docs (docs/, specs contracts, CLI help, MCP tool descriptions) and code

- Scope: Claims-versus-code delta audit on current origin/main: verify the open paper-code-mismatch items, and find new mismatches between docs (docs/, specs contracts, CLI help, MCP tool descriptions) and code
- Acceptance: docs/lab/eng-support/claims-code-delta.md: each item with file:line evidence on a named origin/main commit, severity, and a proposed fix with acceptance test; open items in docs/lab/round6/paper-code-mismatches.md re-checked

## M12

### Source passage

`docs/lab/paper/argument-nodes/C16.md` lines 26-41

```
    26    files (rounds 4-6). BandCondiNet reviewed in round 6 and counted (direct; chord-condition adherence).
    27  - Supplementary red team on the replaced R2 (redteam-RP-153-R2, narrow) answered; 5 contrary entries merged and reviewed
    28    in round 7 (Salem et al. 2025, COCOLA, Jacoby-Polak-London 2021, APA, Kader-Karmaker).
    29> - Tempo ranges in the pinned build f30c9b8d (unchanged at main 7d54b2d0): soft in generation (`composeSong`,
    30>   src/generators/song.cpp, a report note) and in the AI constraint parser (`compilePrompt`, src/ai/ai.cpp, a note only
    31>   beyond +-10%); a hard met/missed check with 0.01 BPM tolerance in the genre specialist (`coreTargets`,
    32>   src/orchestration/genre_specialist.cpp) and a staged clamping proposal (`proposeGenre`, not applied), except that a
    33>   hard user tempo or a stated exception is honoured as 'excepted' (`intentExceptions`). The claim describes that build.
    34> - Tempo ranges now (2026-12-03, 4f7b94c6, merged 872a6615): soft everywhere through the shared `gen::rangeDeviation`
    35>   and `gen::softRangePenalty` (include/midigenesis/generators/song.h): penalty min(1, deviation / 0.25), a miss up to
    36>   10% outside the range is an info finding and beyond that a warning, partial credit in the profile score; harmonic
    37>   rhythm likewise; the clamp stays an approval-gated proposal. The MG-215 spec still says hard ranges (engineering
    38>   follow-up). No result in the paper depends on the check.
    39  - Red team RP-153 answered; 11 contrary entries merged and reviewed in round 5 (R1 Fradet, Jazz Transformer, Pop Music
    40    Transformer Baseline 3, Oore grid; R2 MuseGAN shuffle, MMT; R3 Cancino-Chacón velocity proxy, Pop Music Transformer
    41    fine grid; R4 Sturm, MMT, Loughran and O'Neill), corrected per review rounds 4-5. Three paywalled items not read.
```

### Candidate items

**A. MG-661** Human-referenced bands and style-band diagnosis

- Scope: Store human-reference statistics as bands for matching metrics only, from a fixed, pre-listed reference set: the links already verified in docs/lab/paper/lit/C13.json, C15.json and C16.json whose numbers are already quoted there (copied into docs/lab/engineering/rounds/round6/style-bands-sources.json in the feature's first commit with the link key, quote and page or table); no new literature search, download or reading. A band is created only where the source's measure name maps to a registry metric through a fixed mapping table frozen in the same file; every other source is listed as `literature-only, not transcribed`. Diagnose a song against bands; treat genre ranges as soft everywhere (genre specialist included); label loop-vs-form discrimination as unvalidated
- Acceptance: Every band cites a pre-listed source and its measure; a band from a source outside the frozen list or with an unmapped measure is refused; genre specialist no longer treats ranges as hard; `ctest --preset windows-msvc-release -R "^(core\.r6_style_bands|core\.r6_genre_soft_ranges|governance\.r6_style_band_sources)"` passes

**B. MG-650** Claims-code alignment: README, guides and spec text

- Scope: Align four user-facing statements with the code, each with a check: (1) README.md:48-52 and :63 still describe Round 4 as pending with 610 records; update the status paragraph and add governance.r6_readme_status, which compares the README round name and record count with .autonomy/ledger.json (RP-168 N6); (2) README.md:13-14 says networking is off until a mode is chosen, while src/qt/local_detect.cpp:33 allows a loopback probe when AI settings open; the README states 'no outbound connection; opening AI settings checks only this computer' and the check reads probeAllowed's allowed triggers (RP-168 N8); (3) docs/guides/engines.md:74-77 calls the randomness 'platform-independent' and the MIDI byte-identical, but the generators call std::sin/exp/pow/log; the guide scopes the claim to the same build (compiler, flags) and points to the E01 census and mismatch item 16 for cross-compiler results (RP-168 N5); (4) specs/215-mg-215-genre-specialist/spec.md:17 still defines tempo as met or missed by the hard range while the code is soft (872a6615); an amendment note in that spec states the soft ranges with the commit (RP-168 item 5)
- Acceptance: governance.r6_readme_status fails on a planted README with a stale round or count and passes on the updated one; the README loopback sentence names only the triggers probeAllowed allows; engines.md no longer says platform-independent without the same-build scope; spec 215 carries the soft-range amendment with commit 872a6615; tests named here pass; `ctest --preset windows-msvc-release -R "^(governance\.r6_readme_status|docs\.r6_readme_loopback_wording|docs\.r6_engines_determinism_scope|docs\.r6_spec215_soft_tempo)"` passes

**C. MG-1003** F02-a Reachable spec history read API

- Scope: reachable spec history read API (`spec_record`), citation mapping, squash negative control, shallow clone, missing metadata; spec reader census check. Handle F02-a; group G1 (Wave 1). Start: PRE. Files: tools/ledger/spec_history.* (new), tools/repo_check/checks/spec_readers.cpp (new), tests/ledger_cpp/spec_history/*. Shared files: S2. Draft predecessors: chore, MG-1001; MG-1006 (soft: dynamic read trace before the reader list is declared complete). Later-id ordering (kept out of the Dependency line): MG-1006
- Acceptance: R8F02-AC01, AC02, AC03, AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each

**D. MG-215** Genre specialist

- Scope: Select and adapt genre profiles without artist imitation.
- Acceptance: Explicit style targets and transparent exceptions.

**E. MG-326** Read models

- Scope: Publish immutable revision-tagged read models for UI and agents
- Acceptance: Older snapshots remain immutable after a later commit; stale render discarded

## M13

### Source passage

`docs/lab/paper/v2/rc1-limitations-draft.md` lines 1-37

```
     1> # RC1 exploratory runs: Limitations and threats to validity (draft, written before any result was read)
     2> 
     3> **Label: exploratory, not evidence.** This section belongs with `docs/lab/paper/v2/rc1-methods-draft.md`. It lists what
     4> could make the RC1 numbers misleading, before any of those numbers has been read. It holds no result, no count of rows
     5> run and no money spent. Every sentence about what the reports might show is conditional ("if the closeouts show ...").
     6> 
     7> Status: draft, research, 2026-12-11 EST, written on research/paper. Doc-only: nothing was built, run or sent; no token;
     8> 0 USD.
     9> 
    10> How to read the citations: each item ends with the committed files it rests on, as paths from the repository root.
    11> "Section" means a heading inside that file. Terms such as lane, line, segment, cell, record attempt, room, ITT,
    12> per-protocol, censored, operational pause and "cancelled (host reboot)" are defined once, in the glossary (section 8)
    13> of `docs/lab/paper/v2/how-to-read-the-rc1-reports.md`. The operational rules (pauses, reboot-cancelled cells, spend
    14> refusals, never-sent cells, the record attempt, segments and the ITT line) are stated only in
    15> `docs/lab/paper/v2/rc1-operational-rules.md`; the items below cite it by section.
    16> 
    17> ## 0. Exposure statement
    18> 
    19> - Not opened by the writer: `rulings-2026-12-10.md`, anything under `docs/lab/research-review-audit/steer13/`, any
    20>   cells file, MidiGenesis-out, any lane log, room.log, `t1-report.md`, any run folder or output, any git log subject, and
    21>   any held-out path (every search pruned it).
    22> - Seen while reading the cited protocols, and not used here: the RR protocol quotes figures from earlier lines as
    23>   design background (the T1 estimate and its interval in section 1, measured costs in section 3), and item 3 of
    24>   section 9 of the RP-031 report shell states one stage 1 process fact about arm B. None is stated, used or summarised below.
    25> 
    26> ## 1. How each item is set out
    27> 
    28> Each item gives: the source; what the limitation **can** affect; what it **cannot** affect; how to read it once the
    29> reports are filled; and how a later confirmatory study would deal with it. As planned today the 400 USD study is
    30> itself exploratory, on development briefs; a confirmatory study needs a new owner decision and a protocol frozen by
    31> fingerprint before the first paid call (`docs/lab/paper/v2/how-to-read-the-rc1-reports.md`, section 7;
    32> `docs/lab/paper/candidate-studies.md`, "About RC1" and the owner decision entry). "A confirmatory study" below means
    33> such a study, if the owner ever orders one.
    34> 
    35  ## 2. Limitations and threats
    36  
    37  ### L1. Exploratory status and multiplicity
```

`docs/lab/paper/v2/rc1-limitations-draft.md` lines 285-287

```
   285    briefs, protocol and analysis code with hashes, and, where possible, have a team outside the project rerun the
   286    offline parts from the recorded plans.
   287  
```
[passage cut at 40 lines]

### Candidate items

**A. RP-188** RC1 internal first draft and review (manuscript + technical report)

- Scope: Finish the internal draft now (steer §5 item 5): REV-16 split, line reviews b115/b118/b139, fix logs b123/b142. No RC1 outcome text before T6. Origin/state: new (audit RP-188); folds RP-C (R19-10, 25-27); in progress: b142 log and ms/TR edits uncommitted. bound 2026-12-10 from alloc-research.md (owner 18:05 'Draft and bind tonight'); steer.md 844e3741f.
- Acceptance: Every b139 finding (0 blocker, 5 major, 12 minor) and b133 consistency item dispositioned with commit; a non-writer re-check, committed with file:line citations, finds 0 unsupported and 0 contradicted claims; 0 outcome sentences; RC1 slots are placeholders

**B. MG-047** Section grammar

- Scope: Plan intro, verse, chorus, bridge, build, breakdown, climax, outro and custom forms.
- Acceptance: Exact section lengths, labels and user locks respected.

**C. MG-1066** F17-a Eight-bar source to song

- Scope: 8-bar source to song (one composer: role runner + harmony step extracted from song.cpp keeping F18's branch), role dropout, transitions, baseline arm. Handle F17-a; group G15 (Wave 3). Start: PRE. Files: include/.../arrange/song_from_source.h, src/arrange/song_from_source.cpp, check test. Shared files: S13b. Draft predecessors: MG-1063, MG-1054, MG-1068, MG-1044. Later-id ordering (kept out of the Dependency line): MG-1068
- Acceptance: R8F17-AC01, AC03, AC04, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each

## M14

### Source passage

`docs/lab/process/scripts-consolidation-plan.md` lines 66-72

```
    66  | Timing, perf gate, campaign, repro, preflight | `.ps1` | CTest tests with `TIMEOUT` and `cmake -P` drivers; wall-clock timing from CTest and `std::chrono`; host CPU-load sampling is dropped from the build tools (an owner tool may keep it behind a platform guard) |
    67  | DAW import runners | `.ps1` driving REAPER and Ableton windows | owner tools outside the build. REAPER: `reaper -nosplash -new <script>` with the Lua script quitting REAPER itself when done, so no window handling is needed (REAPER also runs on Linux). Ableton: the Remote Script stays Python because Live runs it; Live has no Linux version |
    68  | MusicXML XSD validation | `validate_musicxml.ps1` (MSXML/.NET) | C++ against libxml2 (MIT), found with `find_package(LibXml2)` and never downloaded; when it is not installed the test is skipped with a stated reason (`SKIP_RETURN_CODE`). The license and provenance go into docs/licenses. No MSXML or .NET |
    69> | Clean-VM check | `owner/hyperv-clean-vm.ps1` (Hyper-V module, PowerShell Direct) | stays PowerShell: the Hyper-V management API is a PowerShell module, and a C++ port would only call PowerShell. Owner-only, never in CTest. The GPU-console and remote-desktop owner check is likewise Windows-specific: keep it as an owner tool behind a platform guard or drop it |
    70  | Round 3-5 migration audits and R1/R2 frozen-history checks (about 5,300 lines) | Python CTest bodies | retired with their tests, last results kept as evidence (owner, 2026-12-04: "Yes, retire them"); not ported |
    71  | One-off measurements with no callers | `register_layout_measure.py`, `source_register_replay.py` | move to `docs/lab/eng-support/tools/` (experiments may stay Python) |
    72  
```

### Candidate items

**A. RP-185** Research scripts keep every song as .mid (owner keep-every-MIDI rule)

- Scope: Owner rule 2026-12-05 (relayed by engineering): every experiment keeps every song as .mid for DAW import. Engineering listed research-owned scripts that lose MIDI. Delete: docs/lab/cookbook/sweep.py (31-56), cookbook/listening_pairs.py (34), eng-support/tools/rp169_probe.py (rmtree line 52). Overwrite on rerun: paper/exp/x3_run.py, x8_run.py (also clears jsonl, line 70), x12_run.py, x567_run.py, posthoc_x3_levels.py, params/sweep.py, songs/build.py, songs2/build.py, ep-pilot/build.py, mg621-sentence/sentence_lab.py, reference_recurrence.py. Switch each to out/experiments/<id>/<run-utc>/songs/<arm>/<unit>_s<seed>.mid with sources and songs/index.csv (arm, unit, seed, model, sha256); never overwrite or delete; commit only paths and hashes. Starts after the 2026-12-05 history rewrite.
- Acceptance: Every listed script writes each song to out/experiments/<id>/<run-utc>/songs/<arm>/<unit>_s<seed>.mid (sources kept) with songs/index.csv (arm, unit, seed, model, sha256); two reruns leave both runs intact; no script deletes .mid/.mgproj/.mgl or clears logs; nothing under out/ committed; checklists 0 unticked.

**B. MG-865** DAW import runners and owner device checks as CMake scripts

- Scope: Owner tools, outside the build and CTest runs: (1) REAPER: the Lua script quits REAPER itself when done, and cmake/owner/reaper_import.cmake starts `reaper -nosplash -new <script>` with execute_process TIMEOUT (no window handling); (2) Ableton: the Remote Script writes a done file and cmake/owner/ableton_import.cmake stages it and waits for that file with a timeout (no process polling); the Remote Script stays Python because Live runs it; (3) gpu-console and midi-device checks become cmake -P scripts (the remote-session check reads $ENV{SESSIONNAME}; the MIDI check runs midi_roundtrip_probe.exe); owner-common.ps1 is deleted; (4) owner_scripts_check.py is rewritten as a mg_repo_check subcommand that checks the CMake owner scripts and hyperv-clean-vm.ps1 (the one PowerShell exception, owner-only). Update the two guides and their docs checks. Parity before deletion: before a Python or PowerShell file is deleted, its C++ or CMake replacement is run beside it on the current tree and on every planted negative fixture of its tests, and both verdicts (exit code and the defect lines) are recorded in .autonomy/evidence/<MG>/parity.md; the old file is deleted in the same commit that switches its CTest registration; `ctest --preset windows-msvc-release -N` lists exactly the same test names before and after (the list diff is recorded). Portable rule (owner, docs/lab/process/scripts-consolidation-plan.md): standard C++20 plus CMake and CTest only; no windows.h, COM, .NET, Win32 calls, `cmd` or `powershell` in the new code or its CMake; running programs, timeouts, logs and hashes go through CMake (`execute_process`, `file(SHA256)`, `string(JSON)`) and CTest (`TIMEOUT`, fixtures, `WILL_FAIL`, `PASS_REGULAR_EXPRESSION`, `SKIP_RETURN_CODE`); Qt-free, offline, no download
- Acceptance: the owner scripts parse and their dry-run mode prints the planned steps without starting REAPER, Live or the studio; scripts/owner and scripts/daw hold no .ps1 except hyperv-clean-vm.ps1; the guides name the new commands; tests named here pass; `ctest --preset windows-msvc-release -R "^(governance\.owner_scripts|governance\.owner_scripts_selftest|governance\.r6_owner_tools_cmake)"` passes

**C. MG-174** Strict tool use

- Scope: Implement Claude client tool definitions/results, correlation IDs, bounded loop and stop reasons.
- Acceptance: Mock multi-turn tool sequence and unknown tool refusal.

**D. MG-1113** F43-B Reader migration and resource moves

- Scope: 1,350 non-prose resources and the 170 code-read prose files: readers repointed, machine-read files moved to resource paths, human prose queued for the manual; likely split by area (public `docs/cli`, `docs/mgl`, `docs/mcp`; `docs/lab/reference` and catalogs; engineering register and rounds data) under cycle-time rule 7; the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e), id B. Group G22 (Wave 5). Start: after the experiments end. Files: the moved resources and their readers. Shared files: none
- Acceptance: `git grep` finds no reader of any moved path; the recount shows the rows gone from `docs/`; targeted tests and the batch gate green; Windows outputs byte-identical; the feature's spec names the tests for each

## M15

### Source passage

`docs/lab/research-review-audit/lp1-copy-out-inputs.md` lines 12-21

```
    12  | SoundFont | FluidR3_GM.sf2 (3.1-5.3), sha256 74594e8f4250680adf590507a306655a299935343583256f3b722c48a1bc1cb0 (approved entry, MIT, owner 2026-11-30) |
    13  | MG-294 approval manifest | %LOCALAPPDATA%/MidiGenesis/third_party/soundfonts.json, sha256 c483b7ba394db35ed225a924f29c66aec4643b35930a19e8cbe087f43406efc5 |
    14  
    15> ## Next (research, in a quiet stretch; the paid lanes keep priority)
    16> 
    17> 1. Re-check the manifest sha256 and `repro_manifest` MODE=check before the first run.
    18> 2. Write lp-config.json with `renderer` = `fluidsynth_library` (the path above) and the three hashes.
    19> 3. Run `listen packet` from `<BIN>`, with the key under MidiGenesis-out/listening/LP1/.
    20> 4. Run `mg_evidence listening-check`. It must exit 0, and provenance.json must name `<B>`, `<C>`, the manifest sha256 and the label "exploratory listening; round8 build, not main".
    21> 5. Commit only the hashes.
```

### Candidate items

**A. MG-954** `mg_evidence reproduce`: re-run everything on a build and compare

- Scope: Ports evidence.py reproduce with the reproduction-rules.md comparison (Track A, B and C columns, closed cause list, library_unspecified never a pass); outputs go to a separate folder, never over a run of record. Equivalence-checklist.md section 5 row(s) O7. Repository tooling in mg_evidence (tools/evidence; links mg_core only, never Qt, no network connection, git through the existing process helper), canonical JSON with schemas under docs/cli/schema/. The Python it replaces stays as the oracle until the removal group R makes it a thin wrapper
- Acceptance: `reproduce` on a mock run on the same build gives identical; per-entry labels equal evidence.py on mock runs; a planted float_order difference within tolerance passes with its note and an unexplained one fails; rows O7 with their planted cases; acceptance is research's equivalence-checklist.md section 5: old vs new only on mock or dry-run runs on dev and synthetic data and on dev operator transcripts with planted copies (5.1), never registered mode, the holdout, its backup or the sealed briefs, and the slot agent never runs a registered entry on registered inputs; compared mechanically by `mg_evidence equiv`; rule 5.3: only the manifest and journal fields listed in the path map before merge as code identity may differ, and any other difference returns the group; the row's planted cases give the same verdict and record old and new; path-map rows (old path, new command, commit, test names) and the orchestration section of the equivalence report are delivered and research checks them at merge; tests named here pass; `ctest --preset windows-msvc-release -R "^(evidence\.r7_reproduce|governance\.r6_reproduce_wrong_build|governance\.r6_reproduce_timing_tolerated)$"` passes

**B. MG-1140** Listening packet per b5 Rev 3

- Scope: `studio listen packet` and `studio listen unblind`; `mg_evidence listening-check`; ITU-R BS.1770-5 integrated loudness through libebur128 (MIT); the O8 details: 15 ms fade-in, LUFS per excerpt, the section at the 30% start, a time stamp per trial, a pause between A and B; the draw details: the partial Fisher-Yates variant, the list and call order, and a redraw on a code collision, with `mapping_sha256` printed; built on MG-1045's packet and the existing render path (MG-294 FluidSynth, MG-284 oscillator), with no second renderer; MG-1102 is the lock and edit-cost oracle, not the renderer (research ruling section 67 correction). Source: research rulings sections 66 and 67, agents-1210b/b64 runbook section 6, b5 Rev 3 (research/paper). Research accepts a hash-pinned round8 build labelled "exploratory listening; round8 build, not main". Group G10 (Wave 2). Start: after research's T6 verdict. Files: the studio listen commands, mg_evidence listening-check, the loudness wrapper, their tests. Shared files: none
- Acceptance: draw_codes.py reproduces the key and `mapping_sha256` on planted pairs; BS.1770 integrated loudness is within 0.1 LU of the reference values; the packet uses the single render path (no second renderer); the O8 details are checked by `mg_evidence listening-check`; the feature's spec names the tests for each

**C. MG-769** Evidence build freeze

- Scope: The phase boundary between building and running: after every pre-freeze feature that changes a build has merged (the generated predecessor list), build ONCE from a detached worktree at the freeze commit (never from a feature slot) into {main}/out/r6-evidence/<commit>/{release,core-release,fp-fast-probe}, one directory per named configuration (release: windows-msvc-release (configure `cmake --preset windows-msvc -B <tree>`, build `cmake --build <tree> --config Release`; midigenesis_ws, midigenesis, midigenesis_ws_mcp); core-release: windows-msvc-core-release (configure `cmake --preset windows-msvc-core -B <tree>`, build `cmake --build <tree> --config Release`; Qt-free core tree; studio commands through midigenesis_studio_core); fp-fast-probe: windows-msvc-release with /fp:fast (configure `cmake --preset windows-msvc -B <tree>` in a fresh directory with the environment variable CXXFLAGS=/fp:fast, which CMake appends to the default flags at the first configure; build as release; the build presets cannot be used because release and fp-fast-probe share the configure preset's binaryDir; the E01 ablation tree; never used by any other arm)), and record docs/lab/engineering/rounds/round6/evidence-build.json: freeze commit, per configuration the preset, extra flags, compiler full version and flags and engine version string as reported by the tree's `midigenesis --version --json` (R6-003), the bin-root path, the fixture-set hash (R6-004 manifest), the sealed holdout hash file of R6-245, the input decisions for the prompt-parser branches (two prompt-parser branches are explicit pre-freeze inputs: fix/r5-prompt-key-parser (commit 4effd7d0: 30/30 tuning prompts parse a key instead of 18/30, a bare tonic is major unless m or min follows, an unstated key prints the notice 'key not stated; using <key> (default of preset X)'; the MG-286 benchmark stays pinned to PromptKeyGrammar::Round1) is merged into main before the freeze by R6-246, and fix/r5-prompt-tempo-parser (tempo parsing with an announced default) is either merged into main or excluded; evidence-build.json records `prompt_key_parser_fix: merged` with its merge commit and `prompt_tempo_parser_fix: merged` or `excluded` with the commit checked (copied from docs/lab/engineering/rounds/round6/parser-inputs.json of R6-246), and the freeze refuses while either branch is neither merged nor excluded), and the binary sha256 values (informational only: MSVC binaries embed paths and link timestamps). Every experiment feature runs its registered run only on these binaries: the R6-002 runner takes `--bin-root {main}/out/r6-evidence/<commit>`, checks each tree's `midigenesis --version --json` against the record and refuses another commit, configuration or compiler version as `not_run: wrong_build`; each entry declares the configuration of each arm. The freeze commit is the main commit merged at Step 0 once every generated predecessor has merged (this feature's own commits change no build input). Mock and dry runs before the freeze are allowed and are not of record. Reuse checks (R6-090) match on entry sha256, evidence source commit, preset, compiler full version, seeds, fixture-set hash, the commit of the driving tree, the sha256 of scripts/experiments/** and the runner version (never on binary sha256: MSVC binaries embed paths and link timestamps). A build-changing feature after the freeze needs a new freeze and a rerun of every registered entry, recorded as a deviation
- Acceptance: evidence-build.json lists every field for the three named configurations; the freeze commit descends from the merge commit of every predecessor of this feature in the ledger, all of them checked (governance.r6_evidence_build_after_products reads the full generated list, not a sample); the binaries were built from a detached worktree at the freeze commit, never in a slot; `prompt_key_parser_fix` is `merged` or `excluded`; a planted manifest from another commit is refused by the runner as `not_run: wrong_build`; a rebuild of the recorded commit and configuration with the same compiler version is accepted although its binary sha256 differs; the fp-fast-probe tree reports /fp:fast in its compile flags and the other two do not; governance.r6_evidence_build_record fails when a commit after the freeze commit changes a build input (src/, include/, cmake/, any CMakeLists.txt outside tests/, CMakePresets.json) and no newer record exists; `ctest --preset windows-msvc-release -R "^(governance\.r6_evidence_build_record|governance\.r6_evidence_build_after_products|governance\.r6_evidence_build_configurations)"` passes

## M16

### Source passage

`docs/lab/paper/counterarguments.md` lines 402-408

```
   402  - C12-R3 contrary: Fault tolerance via idempotence (Sec 1-3): Idempotent retries tolerate process failures without coordination. Bearing: If providers offered idempotency keys, automatic resend could be safe; no-resend trades availability for spend safety.
   403  - C12-R3 contrary: Checking Retry Transparency in Agent Tools (Sec 5.6, Table 5 (pp. 9-10)): Waiting on the uncertain original attempt instead of resending completed none of nine workflows. Bearing: No-resend trades availability for safety; it is justified for billable LLM calls only because a manual resend remains possible.
   404  - C12-R3 contrary: Where Does Exactly-Once Live? Model, Harness, and Tool-Contract Effects on Duplicate Side Effects in LLM Agents (Abstract; Sec 1 (third finding)): Offering an idempotency key on every write cut the duplicate rate from 28% to 4% (keys attached in 98% of episodes), and keys with a guard reached 99% exactly-once success; waiting for an in-flight request works only when its bound is short and known, and with heavy-tailed delays even an hour of waiting fell short of keys. Bearing: Exactly-once belongs in the callee contract: where keys are offered, a keyed automatic resend is safe and beats refusal; where the provider offers no key, no client policy is exactly-once, so the application records the request and leaves resend to the user.
   405> - C12-R3 contrary: Verified Tool Calls Improve LLM Agent Reliability Under Non-Atomic Failures (Sec 6.3, Fig. 3): In the Sec 6.3 ablation (activate_customer, medium faults, separate run), verify-only, which never retries, reached about 80% task success and 20% duplicates against about 72% and 28% for verify-before-retry and 58% and 42% for the retry-only baseline. Bearing: Checking state after an uncertain call, not resending, drove the gains, and a resend after a negative check added duplicates in this run; this favours refusing automatic resend after a state check (one model, one task).
   406  - C12-R3 contrary: An Empirical Study of Production Incidents in Generative AI Cloud Services (Sec VI-G (p. 8)): In Microsoft generative-AI cloud incidents, 19.7% were mitigated by self-recovery, for example through back-off retry. Bearing: Retries inside the provider help transient failures recover; the argument against automatic resend concerns client resend of possibly executed billable calls, not provider-internal retry.
   407  - C12-R3 contrary: An Empirical Characterization of Outages and Incidents in Public Services for Large Language Models (Sec 4, Observations #5-#7, Fig. 5a-5b; Table 6 (per-service means) (arXiv v2)): Across 8 public LLM services (incident reports up to 2024-08-31), most incidents resolved in 0.5-3 hours: median time to recovery was 1.23 h for the OpenAI API, 0.77 h for the Anthropic API and 0.93 h for Claude; median time between failures was 1.99 days (OpenAI API), 2.09 days (Anthropic API) and 1.74 days (Claude). Per-service mean MTBF is 4.01-39.93 days (Table 6; Anthropic API mean MTBF 5.22 days, mean MTTR 2.81 h), which is the paper's 4-40 day range. The authors conclude users can rely on low-overhead fault tolerance such as infrequent checkpointing. Bearing: contrary (cost of refusing resend); supports the premise that failures are real.
   408  - C12-R3 contrary: Resilient Microservices: A Systematic Review of Recovery Patterns, Strategies, and Evaluation Frameworks (Abstract and Sec II (412 records, 26 studies); Sec IV theme T4 "Idempotency and Outbox"; Sec V "Constraint-Aware Pattern Selection (Condensed)"): A PRISMA-aligned review of 26 studies (412 records, 2014-2025) synthesizes nine resilience themes. Its pattern-selection list prescribes, for high duplication risk, idempotency keys, an outbox and dead-letter queues while avoiding non-idempotent retries, and, for an unreliable external provider, jittered retries, caching and dead-letter queues; T4 treats exactly-once delivery as unrealistic and outbox plus deduplication as the practical solution. Bearing: mixed (kept under contrary): supports not retrying non-idempotent calls, opposes refusing all retry of an unreliable provider.
```

`docs/lab/paper/counterarguments.md` lines 406-412

```
   406  - C12-R3 contrary: An Empirical Study of Production Incidents in Generative AI Cloud Services (Sec VI-G (p. 8)): In Microsoft generative-AI cloud incidents, 19.7% were mitigated by self-recovery, for example through back-off retry. Bearing: Retries inside the provider help transient failures recover; the argument against automatic resend concerns client resend of possibly executed billable calls, not provider-internal retry.
   407  - C12-R3 contrary: An Empirical Characterization of Outages and Incidents in Public Services for Large Language Models (Sec 4, Observations #5-#7, Fig. 5a-5b; Table 6 (per-service means) (arXiv v2)): Across 8 public LLM services (incident reports up to 2024-08-31), most incidents resolved in 0.5-3 hours: median time to recovery was 1.23 h for the OpenAI API, 0.77 h for the Anthropic API and 0.93 h for Claude; median time between failures was 1.99 days (OpenAI API), 2.09 days (Anthropic API) and 1.74 days (Claude). Per-service mean MTBF is 4.01-39.93 days (Table 6; Anthropic API mean MTBF 5.22 days, mean MTTR 2.81 h), which is the paper's 4-40 day range. The authors conclude users can rely on low-overhead fault tolerance such as infrequent checkpointing. Bearing: contrary (cost of refusing resend); supports the premise that failures are real.
   408  - C12-R3 contrary: Resilient Microservices: A Systematic Review of Recovery Patterns, Strategies, and Evaluation Frameworks (Abstract and Sec II (412 records, 26 studies); Sec IV theme T4 "Idempotency and Outbox"; Sec V "Constraint-Aware Pattern Selection (Condensed)"): A PRISMA-aligned review of 26 studies (412 records, 2014-2025) synthesizes nine resilience themes. Its pattern-selection list prescribes, for high duplication risk, idempotency keys, an outbox and dead-letter queues while avoiding non-idempotent retries, and, for an unreliable external provider, jittered retries, caching and dead-letter queues; T4 treats exactly-once delivery as unrealistic and outbox plus deduplication as the practical solution. Bearing: mixed (kept under contrary): supports not retrying non-idempotent calls, opposes refusing all retry of an unreliable provider.
   409> - C12-R3 contrary: Idempotency Is Not Recovery: A Fault-Injection Study of Language-Model Agent Tool Actions (Song Xu; arXiv preprint 2026) (Abstract; Sec I contributions; Sec IV trial counts): 7,513 trials per platform over 96 captured model responses: the full configuration recorded 0/200 repeated effects versus 117/200 for simpler baselines; a ledger ablation left 170/170 orphaned effects; disabling reconciliation left 100/100 post-effect crash outcomes ambiguous; about one seventh of fail-open throughput. Bearing: A ledger without reconciliation suppresses duplicates but leaves uncertain outcomes ambiguous, the cost R3 now states; the provider offers MidiGenesis no reconciliation surface, so adding it is not available on the provider side.
   410  - C12-R3 contrary: Retry Is Not Replay: Exactly-Once Recovery for Streaming LLM Inference (Rajshekar Medipally; Zenodo preprint 2026) (Abstract; Sec 1): After SIGKILL of unmodified vLLM and SGLang servers (Llama 3.1 8B), naive retry contradicted text already shown in 25 of 30 vLLM and 24 of 30 SGLang trials at temperature 0; deterministic modes made recovery exact at 0.46-0.57x throughput. Bearing: Supports the no-resend choice in part: a resend of an LLM request is a new execution, not a replay; it does not bear on spend or on network-layer resend.
   411  - C12-R3 contrary: It's All About Speed: AI's Impact on Workflow in Music Production (Sec 3 (five participants); Sec 3.3 (tools); Sec 4.1 'Speed Versus Control'): Ethnography of five professional engineers and producers (three observed, two interviewed): all named time pressure; participants were receptive to time-saving automation even at some cost in control; tools discussed are mixing and mastering plugins plus one sample organiser. Bearing: Context: latency is a cost producers weigh, so the waiting cost of reservation, refusal without resend and per-role caps belongs among the costs; it does not contradict the no-resend mechanism (lit/review-round16-daw.json: partial).
   412  - C12-R4 contrary: Using anytime algorithms in intelligent systems (Desired properties: contract algorithms): Non-interruptible contract algorithms with a fixed allocation are also useful. Bearing: Fixing the budget in advance (contract) can matter more than reporting stop reasons.
```

`docs/lab/paper/counterarguments.md` lines 400-406

```
   400  - C12-R2 contrary: Token Latency Fairness: Performance Isolation for Multi-Tenant LLM Serving (Sec 1; Table 1 (p. 1); Sec 7.1, Tables 2-4 (static-partition baseline)): Throughput-fair per-client shares (VTC, DLPM) still let one heavy client raise well-behaved clients' time-to-first-token 28-32x relative to FairInference; per-token deadlines isolated them without the high-demand throughput loss of a static KV-cache partition (Sec 7.1, Tables 2-4). Bearing: Shares insulate only on the dimension they enforce: a long-run share of tokens or spend need not protect latency, so a per-role budget share does not by itself isolate roles in time.
   401  - C12-R2 contrary: Not All Turns Are Equally Hard: Adaptive Thinking Budgets For Efficient Multi-Turn Reasoning in Agents (Abstract (p. 1); Sec 1 contributions; Sec 5 baselines (Static, LLM-Judge Individual, LLM-Judge Multi-Turn) and agentic results (BFCL, Tau-Bench, Terminal-Bench)): Casting multi-turn reasoning as sequential allocation within a global per-problem token budget, a GRPO-trained Turn-Adaptive Budgets policy saved up to 35% tokens and 30% latency on hierarchical math and up to 20% tokens and 15% latency on agentic workflows, against static and off-the-shelf LLM-judge per-turn budget baselines together, at maintained accuracy. Against the best static allocation: BFCL 28.8% at 3.4k tokens vs 27.4% at 4.3k; Tau-Bench 29.2% at 11.3k vs 28.0% at 13.8k; Terminal-Bench 38.8% at 9.5k vs 38.9% at 11.7k. On Terminal-Bench TAB is 0.1 pp below the best static split, so "maintained accuracy" means about equal. Bearing: contrary to fixed per-step (per-role) shares as an allocation; not to capping.
   402  - C12-R3 contrary: Fault tolerance via idempotence (Sec 1-3): Idempotent retries tolerate process failures without coordination. Bearing: If providers offered idempotency keys, automatic resend could be safe; no-resend trades availability for spend safety.
   403> - C12-R3 contrary: Checking Retry Transparency in Agent Tools (Sec 5.6, Table 5 (pp. 9-10)): Waiting on the uncertain original attempt instead of resending completed none of nine workflows. Bearing: No-resend trades availability for safety; it is justified for billable LLM calls only because a manual resend remains possible.
   404  - C12-R3 contrary: Where Does Exactly-Once Live? Model, Harness, and Tool-Contract Effects on Duplicate Side Effects in LLM Agents (Abstract; Sec 1 (third finding)): Offering an idempotency key on every write cut the duplicate rate from 28% to 4% (keys attached in 98% of episodes), and keys with a guard reached 99% exactly-once success; waiting for an in-flight request works only when its bound is short and known, and with heavy-tailed delays even an hour of waiting fell short of keys. Bearing: Exactly-once belongs in the callee contract: where keys are offered, a keyed automatic resend is safe and beats refusal; where the provider offers no key, no client policy is exactly-once, so the application records the request and leaves resend to the user.
   405  - C12-R3 contrary: Verified Tool Calls Improve LLM Agent Reliability Under Non-Atomic Failures (Sec 6.3, Fig. 3): In the Sec 6.3 ablation (activate_customer, medium faults, separate run), verify-only, which never retries, reached about 80% task success and 20% duplicates against about 72% and 28% for verify-before-retry and 58% and 42% for the retry-only baseline. Bearing: Checking state after an uncertain call, not resending, drove the gains, and a resend after a negative check added duplicates in this run; this favours refusing automatic resend after a state check (one model, one task).
   406  - C12-R3 contrary: An Empirical Study of Production Incidents in Generative AI Cloud Services (Sec VI-G (p. 8)): In Microsoft generative-AI cloud incidents, 19.7% were mitigated by self-recovery, for example through back-off retry. Bearing: Retries inside the provider help transient failures recover; the argument against automatic resend concerns client resend of possibly executed billable calls, not provider-internal retry.
```

### Candidate items

**A. RP-084** Evidence C12-R3: Because after an uncertain failure the caller cannot know whether a remote call executed, 

- Scope: Evidence C12-R3: Because after an uncertain failure the caller cannot know whether a remote call executed, 
- Acceptance: Raise C12-R3 from 3 to >=3 verified full-text links (target 3), with >=1 direct link if any exists (currently 0 direct); otherwise record the searches that show none. Add an argument note: how the links jointly entail the reason, and the strongest counterevidence answered or conceded. Each new link: identity checked (Crossref/DataCite/arXiv), lawful open-access full text downloaded and cached under out/paper-cache with sha256 and source URL, locator read, own paraphrase, directness and counterevidence recorded; search log and screening updated; independent re-review passes; tools/integrate.py rerun.

**B. MG-202** Composition state

- Scope: Shared immutable plan, motif library, timeline, constraints and revision history.
- Acceptance: Every agent sees same snapshot and no stale overwrite.

## M17

### Source passage

`docs/lab/ep-pilot/BIBLE.md` lines 61-77

```
    61  | AUGMENT 2 | always | **weak-beat tones move onto strong beats**: re-harmonize under the augmented motif (done in "Long Watch") |
    62  | change of meter | not supported by a transform | a 4/4 motif in 3/4 needs AUGMENT 3/4 and gives dotted-sixteenth rhythms |
    63  
    64> ## 6. Track list and arc slots (strategy 4.2 arc template)
    65> 
    66> | # | title | arc slot | key | tempo | plan energy (bar-weighted) | form |
    67> |---|---|---|---|---|---|---|
    68> | 1 | Ignition | opener: most energy and brightness | D major | 116 | 0.82 | intro 4, verse 16, chorus 16, verse 16, chorus 16, bridge 8, chorus 16, outro 4 (96 bars) |
    69> | 2 | Long Watch | down: calm | B minor | 92 | 0.47 | intro 4, A 16, B 8, A 16, B 16, outro 8 (68 bars) |
    70> | 3 | Squall Line | up: tempo peak | E minor | 124 | 0.78 | intro 8, verse 16, build 8, chorus 16, verse 16, build 8, chorus 16, outro 8 (96 bars) |
    71> | 4 | First Light | closer: calmer but strong | G major | 84 | 0.52 | intro 4, verse 16, chorus 8, verse 8, chorus 16, outro 8 (60 bars) |
    72> 
    73> Energy alternates high-low-high-low; tempo peaks at track 3; the closer is calmer than the opener but ends on a broad
    74> anthem chorus.
    75  
    76  ## 7. S0 song specs
    77  
```

### Candidate items

**A. MG-695** Album checks: palette, signature, arc baseline and order profiles

- Scope: Check the declared album palette and harmonic signature on realised tracks (today album.cpp:266-284 only validates and stores them and album_metrics.cpp never reads them; claims-code item 1, RP-168); arc check reports a shuffled-order baseline distribution; more than one arc template (album.cpp:254 accepts only `classic-v1`) and order profiles selectable (not one hard-coded arc); cross-track duplication screen with a stated threshold
- Acceptance: Palette violations flagged; arc report shows observed vs shuffle percentile; duplication threshold reported; `ctest --preset windows-msvc-release -R "^(core\.r6_album_palette|core\.r6_album_arc_shuffle|core\.r6_album_dup_screen)"` passes

**B. MG-629** Album layer

- Scope: Add an album object with a bible (motifs, harmonic signature, palette, tempo band, key set) and a track list with arc slots, sequencing by an arc template with key flow as a soft tie-break, stored in the durable workspace and exported as a folder of .mid/.mgl files with a manifest (research EP-8)
- Acceptance: A 4-track fixture album round-trips, sequences deterministically by the arc template, the arc check reports the template match with energy defined as bar-weighted plan ENERGY plus notes per second and mean velocity with a margin, and it exports a manifest; every edit goes through the workspace service

**C. RP-067** Evidence C08-R2: Because MIDI's required tempo and tick timing make onset order and beat positions computab

- Scope: Evidence C08-R2: Because MIDI's required tempo and tick timing make onset order and beat positions computab
- Acceptance: Raise C08-R2 from 3 to >=3 verified full-text links (target 3), with >=1 direct link if any exists (currently 1 direct); otherwise record the searches that show none. Add an argument note: how the links jointly entail the reason, and the strongest counterevidence answered or conceded. Each new link: identity checked (Crossref/DataCite/arXiv), lawful open-access full text downloaded and cached under out/paper-cache with sha256 and source URL, locator read, own paraphrase, directness and counterevidence recorded; search log and screening updated; independent re-review passes; tools/integrate.py rerun.

**D. RP-188** RC1 internal first draft and review (manuscript + technical report)

- Scope: Finish the internal draft now (steer §5 item 5): REV-16 split, line reviews b115/b118/b139, fix logs b123/b142. No RC1 outcome text before T6. Origin/state: new (audit RP-188); folds RP-C (R19-10, 25-27); in progress: b142 log and ms/TR edits uncommitted. bound 2026-12-10 from alloc-research.md (owner 18:05 'Draft and bind tonight'); steer.md 844e3741f.
- Acceptance: Every b139 finding (0 blocker, 5 major, 12 minor) and b133 consistency item dispositioned with commit; a non-writer re-check, committed with file:line citations, finds 0 unsupported and 0 contradicted claims; 0 outcome sentences; RC1 slots are placeholders

**E. MG-702** Album arc check command and order-profile catalogue

- Scope: Build part of the former E12 feature (E12 is removed; E31 owns the shared-bible vs independent-songs contrast): ship `midigenesis_ws studio album arc --album <id> --order-profile <name> --json` (R6-061 conventions, handler collected by the studio_*.cpp glob) that scores a chosen track order under a named order profile and reports its percentile among all orders of the same tracks (exhaustive up to 8 tracks, 720 orders for six; a seeded sample of 10,000 orders above 8), using the R6-056 arc check and profiles; and freeze the order-profile catalogue (`classic-v1` and any other profile with its scoring rule) in docs/lab/engineering/rounds/round6/contracts/order-profiles.md before any album experiment runs. No experiment is analysed here
- Acceptance: The command reports observed score, percentile and the number of orders compared for fixture albums with known best and worst orders; without `--order-profile` it reports `no profile chosen` with exit 0 and runs no arc test; the catalogue hash is recorded and a governance check fails if it changes after a registered run; output is byte-identical on rerun; `ctest --preset windows-msvc-release -R "^(cli\.r6_studio_album_arc|governance\.r6_order_profiles_frozen)"` passes

## M18

### Source passage

`docs/lab/research-review-audit/doc-cut-decision-packet.md` lines 54-93

```
    54  | Group | Paths |
    55  |---|---|
    56  | Fixed (6) | `scripts/experiments/frozen.json`, `scripts/experiments/multiplicity_registry.json`, `docs/lab/round6/experiments-r6.md`, `docs/lab/engineering/rounds/round6/claim-table-rules.md`, `docs/lab/paper/v2/deviation-log.md`, `docs/lab/paper/deviations.md` |
    57> | Tracked `*frozen.json` (8 more) | `docs/lab/engineering/rounds/round6/contracts/order-profiles.frozen.json`, `.../seam-metrics.frozen.json`, `tests/evidence/freeze/fixture/scripts/experiments/frozen.json`, `tests/evidence/runner/plant/repo/scripts/experiments/frozen.json`, `tests/r6/metamorphic/levels/frozen.json`, `tests/r6/metamorphic/levels-v2/frozen.json`, `tests/r6/stats/r7/data/multiverse-robust-decl-frozen.json`, `tests/r7/validity_sets/fixtures/mg929/levels/frozen.json` |
    58> | Named by a frozen file (11) | `docs/lab/engineering/rounds/round6/contracts/order-profiles.md`, `.../seam-metrics.md`, `include/midigenesis/analysis/key_estimate.h`, `include/midigenesis/analysis/seam_metrics.h`, `include/midigenesis/theory/checkers_harmony.h`, `src/analysis/key_estimate.cpp`, `src/analysis/metric_families.h`, `src/analysis/metric_interval.cpp`, `src/analysis/metric_pitch.cpp`, `src/analysis/metric_seam.cpp`, `src/theory/checkers_harmony.cpp` |
    59> 
    60> `repath.cpp` also refuses any path whose name contains `frozen.json`, `deviation-log`, `deviations.md`,
    61> `experiments-r6.md`, `multiplicity_registry` or `claim-table-rules` (`kRegistrationWords`). No ledger repin can move
    62> these files. A move needs a code change to `repath.cpp` and the owner's words.
    63> 
    64> Three owner-list files are not in the `repath.cpp` list: `v2/decision-rules.md`, `v2/rp031-protocol.md` and
    65> `v2/paid-supplement-draft.md`. The owner rule and sha256 citations protect them. No code reads them.
    66> 
    67> The two extra read-only files in the paper README are on neither list. No code reads them. They are cited inside the
    68> research set only (`v2/deviation-log.md` names the row draft; `v2/rp031-report.md` and `findings-backlog.md` name the
    69> commands file). The addendum treats `rp031-stage1-commands.md` as an RC1 run record that resolves by commit SHA after
    70> a delete; the final README keeps it. Decision 3 settles which one holds.
    71> 
    72> ---
    73> 
    74> ## 1. Status of the seven decisions
    75> 
    76> | # | Decision | Status | Source |
    77> |---|---|---|---|
    78> | — | How documents are counted | **Settled by the owner** | PM relay, verbatim: "Also count tool READMEs" (option 2, [doc-count-40.md](doc-count-40.md) last section) |
    79> | 1 | E17 variants leave `docs/` | Open. Option B no longer fits the cap. | cap 39; union counts every file under `docs/` |
    80> | 2 | `experiments-r6.md` stays | Open (a confirmation) | — |
    81> | 3 | Registered and read-only `v2/` files | Open. New sub-question: 4 or 6 kept. | final paper README |
    82> | 4 | Research files under the cap | **Settled by the facts, not by an owner answer** | owner counting rule; final paper README |
    83> | 5 | Stale paths in frozen records | Open. Option B no longer fits the cap in the README case. | cap 39; final paper README |
    84> | 6 | 400 USD study protocol | Open | — |
    85> | 7 | Recorded help text for `p1/RESULTS.md` | Open | — |
    86> 
    87> ## 2. Recount under the cap-39 rule
    88> 
    89> **Counting rule (owner).** Count every tracked file under `docs/` of any type, root governance and legal files, the
    90> constitution, and test, script and example READMEs. Exclude `specs/`, test fixtures and tool config. Hard cap 39.
    91> 
    92> **Today, by the same rule** (`git ls-files`):
    93> 
```
[passage cut at 40 lines]

### Candidate items

**A. RP-172** Slow Python check root causes: profile the slowest governance/docs/policy checks (threat_model, owner_scripts, *_negative and the top 15 over 60 s) and name the hot spots with concrete fixes

- Scope: Slow Python check root causes: profile the slowest governance/docs/policy checks (threat_model, owner_scripts, *_negative and the top 15 over 60 s) and name the hot spots with concrete fixes
- Acceptance: docs/lab/eng-support/python-check-profile.md: per-check wall time measured in this worktree (cProfile top functions, file or subprocess counts), root cause per check, a fix with expected saving and an acceptance test; the governance.owner_scripts CI failure cause identified from logs

**B. MG-1099** F43-a Documentation consolidation below 40 docs

- Scope: count and plan only, zero deletion: count record 1, the disposition lists, the owner answers, the projection, the protected steps, the amendment text and the split of the deletions into MG-1112..MG-1126 (the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e)); zero files changed outside its folder, so it can pass on a later gate. The deletions themselves are MG-1112..MG-1126. Handle F43-a; group G22 (Wave 5). Start: PRE (no deletion). Files: its spec folder only. Shared files: none. Draft predecessors: none (narrowed 2026-12-10; the deletions keep MG-1018, MG-1053, MG-1086, MG-1087 as predecessors)
- Acceptance: R8F43-AC06 (round8-master-plan.md section 6; the map is the evidence); SC-001..SC-007 of its spec; the branch diff outside the feature folder is empty; the feature's spec names the tests for each

**C. RP-168** Claims-versus-code delta audit on current origin/main: verify the open paper-code-mismatch items, and find new mismatches between docs (docs/, specs contracts, CLI help, MCP tool descriptions) and code

- Scope: Claims-versus-code delta audit on current origin/main: verify the open paper-code-mismatch items, and find new mismatches between docs (docs/, specs contracts, CLI help, MCP tool descriptions) and code
- Acceptance: docs/lab/eng-support/claims-code-delta.md: each item with file:line evidence on a named origin/main commit, severity, and a proposed fix with acceptance test; open items in docs/lab/round6/paper-code-mismatches.md re-checked

**D. MG-1053** F44 Documentation count and link checks

- Scope: documentation count (39 passes, 40 fails, no docs-tree/root loophole), moved prose, config exception, links offline, spec absence, native independence. Handle F44; group G12 (Wave 2). Start: PRE (the real count applies after F43). Files: count/link checker (repo_check) on planted roots. Shared files: S1. Draft predecessors: MG-1006
- Acceptance: R8F44-AC01..AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each

## M19

### Source passage

`docs/lab/paper/manuscript.md` lines 1603-1610

```
  1603  a product feature: direct-notation LLM writing against MGL plus engines and against engines only, roles against a
  1604  budget-matched single agent, tool-grounded diagnosis, a matched Claude-Qwen comparison with pinned model versions, and
  1605  an album-level plan (the pinned build had no album layer; the album claim C18 is a design proposal, and RC1 entry E31
  1606> could not estimate its registered contrasts on the frozen build). Three are deferred: persistence under crash injection, a
  1607> traffic-capture test of the network boundary and reference-overlap screening error rates. X8 covers a sliver of the first
  1608  arm at no cost, recorded plans against the offline parser on declared attributes; the direct-notes arm remains
  1609  blocked.
  1610  
```

`docs/lab/paper/manuscript.md` lines 1617-1623

```
  1617     and to a random floor as outside reference groups.
  1618  3. Score realised (not declared) attributes and the sections and chords a brief requests.
  1619  4. Add an in-process metric harness for all metrics in the current registry (124 in `docs/metrics/metric-registry.json` on main, 2026-12-10, a count unchanged since fc78084ba of 2026-12-06; 110 at the pin f30c9b8d and in the unpinned inventory), and repeat X1 and X8 across machines and compilers.
  1620> 5. Run the deferred tests (crash injection, traffic capture, reference-overlap screening; for traffic, an
  1621     operating-system egress capture of one offline and one declined-consent run is the cheapest test), and check SeraEdit and M6(GPT)3
  1622     against their versions of record.
  1623  6. Backlog, under separate approval: run E26 as a post-release reproduction run (rulings §98); profile E44's analysis
```

`docs/lab/paper/manuscript.md` lines 1678-1684

```
  1678  | CS-7 Roles vs single agent | Do coordinated role agents reduce cross-track constraint errors compared with one agent following the same role partition at the same token budget? | Precision study only; rejected as confirmatory (over the cap) |
  1679  | CS-8 Metric validity | Which metrics respond to their stated construct, stay invariant where declared, and agree with an independent checker on material the system did not write? | Candidate; 0 USD; must finish before any paid study scores outcomes |
  1680  | CS-9 MIDI interoperability | Do exports read back identically through independent parsers and named applications, and which events are lost? | Candidate; 0 USD |
  1681> | CS-10 Workspace integrity | Under crashes, stale revisions and concurrent edits, does the workspace refuse what it should, accept legal edits and recover every committed revision? | Candidate; 0 USD |
  1682  | CS-11 Basic vs contextual regeneration | With identical locks and the same generator, does contextual regeneration do the requested edit better than basic lock-and-replace? | Family F1 (0 USD), exploratory, endpoint chosen after A5; paid arm D held until A5 and added last, by fixed rules |
  1683  
  1684  **Rejected designs.** The register rejects pooling RC1 with the new study or using RC1 effects as confirmatory evidence;
```

### Candidate items

**A. MG-1059** F14-a Scoped regeneration: locks, crossing notes, stale revision, determinism

- Scope: lock outside scope, crossing note, stale revision refusal, determinism; fixes the edit.cpp:144 hidden replacement through `resolveStoredStrategy`. Handle F14-a; group G14 (Wave 3). Start: PRE. Files: src/generators/edit.cpp, edit.h, tests/core_standalone/regen_scope_check.cpp. Shared files: S13, S14, S19. Draft predecessors: MG-1010, MG-1030, MG-1038, MG-1054, MG-1068. Later-id ordering (kept out of the Dependency line): MG-1068
- Acceptance: R8F14-AC01, AC02, AC03, AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each

**B. MG-773** E08 kill-and-recover over real histories

- Scope: Run E08: kill the workspace process at random points during scripted histories and recover
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e08)"` passes; done when the registered analysis of E08 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**C. MG-691** Album, export, analyze and metrics commands on workspace revisions

- Scope: `studio album create|add-track|order|check|export`, `studio export --format mid|musicxml|mgproj|archive|package --revision <token> --out <dir>`, `studio analyze [--all] --revision <token>` and `studio metrics --revision <token>` (also `--seeds <list>` for analysis over several realisations): the one `analyze --all` implementation of Round 6 (review finding 2: no second one on `midigenesis`), using the same album store, exporters and metric registry the studio uses, applied to a named revision; exports write a manifest with revision token, content hash and engine version; metric output labels unknown values and states `diagnostic, not quality`
- Acceptance: Exports of a fixture revision are byte-identical to the studio export of the same revision; `analyze --all` lists every registered metric; unknown values are never printed as 0; album check reports palette and order results; tests named here pass; `ctest --preset windows-msvc-release -R "^(core\.r6_studio_album|core\.r6_studio_export_manifest|cli\.r6_studio_analyze)"` passes

## M20

### Source passage

`docs/lab/research-review-audit/rc1-corpus-entries-ruling-draft.md` lines 160-199

```
   160  - If regenerated data were junctioned into rc1-exec, arm A would read it and the clean room would not. E26 would then
   161    report content differences caused by the operator, not by the build.
   162  
   163> ## 5. Options
   164> 
   165> ### (a) Run as frozen; the corpus parts end not_estimable (recommended)
   166> 
   167> - What: run the eleven entries unchanged from rc1-exec. E13, E56, E57 and E58 end `not_estimable` ("recorded sources
   168>   absent"). E02 (S1/S2), E04 (source c), E07, E29, E44 and E59 report their non-corpus primaries, with the corpus
   169>   stratum not_estimable. E48 reports stage 1, with the stored arm "not run".
   170> - Pros: no frozen file, class path or root content changes. The outcome is exactly what the frozen code does.
   171>   Honest and auditable. E26 stays symmetric. No spend. RC1 is exploratory (owner 2026-12-09), so the loss is in
   172>   exploratory evidence only.
   173> - Cons: no RC1 result on the regenerated corpus. The X38 spend (about 58.73 USD) buys nothing in RC1 entries.
   174> - Registered row: item 23's "Effect on entries" and the 2026-12-07 deviation-log row are not met for these entries.
   175> - Deviation: needs a new owner-approved deviations.md item and deviation-log row. Proposed text: the frozen build has
   176>   no route to a non-default source list on the run-of-record path (MG-769 amendment 001 item 4; MG-947 amendment 001),
   177>   so these entries ran with the committed list, whose sources are lost; their corpus parts are not_estimable. E48's
   178>   stored arm also did not run, for two reasons that hold even with the original corpus: a stale import path, and a
   179>   manifest pinned to the original MG-642 bytes and never rebuilt. No question, unit, measure, threshold, test, family
   180>   or decision rule changes.
   181> 
   182> ### (b) Put the X38 data at the original paths in rc1-exec (junction or copy)
   183> 
   184> - Pros: frozen code unchanged; the clean-tree check passes (1.4); ten entries would read X38 data.
   185> - Cons: breaks item 23's own rule, "Old names and hashes are never reused for new bytes". Records get the original
   186>   dates and providers from the list. The shapes do not map (two mg286_run folders vs four runs by seed; report and
   187>   run-meta files that do not exist would have to be made). E48 still refuses. E26 becomes asymmetric.
   188> - Registered row: would claim the regenerated corpus while presenting it as the original sources.
   189> - Deviation: a new deviation that contradicts item 23. Not recommended; research would not certify it.
   190> 
   191> ### (c) Commit a regenerated source list, or a `--sources` pass-through, after the freeze
   192> 
   193> - What: a new corpus_sources.json (or a second list plus code that passes it) under scripts/ or tools/.
   194> - Pros: the route item 23 intended. New names stay new. E13/E56..E58 become estimable.
   195> - Cons: changes a class path (scripts/) or build input (tools/). The frozen runner refuses it (dirty_tree, and the
   196>   class-hash and reuse-key checks). It means a new evidence build and freeze. Not possible in RC1 without an owner
   197>   amendment. The E48 manifest rebuild and the import fix would also be needed.
   198> - Registered row: met only on a new build, which is a different evidence build from RC1.
   199> - Deviation: an owner-approved amendment and a new freeze. Fits Round 8 or the 400 USD study.
```
[passage cut at 40 lines]

### Candidate items

**A. MG-664** Recorded-plan corpus loader and source census

- Scope: One stdlib Python loader (`python -I`) that is the only reader of recorded LLM data in Round 6: it yields one deduplicated record per recorded call or cell with source, provider, recorded model id and date, arm, prompt, seed, status, mgl_sha256, midi_sha256, requests, repairs, tokens, millis and stop reasons, from the sources listed in sources.json: .autonomy/evidence/MG-286/real-claude-20261201T2103Z/ and .autonomy/evidence/MG-286/real-qwen-ctx66048-20261202T0220Z/ (cells.jsonl, mgl/, wire.jsonl, result.json), .autonomy/evidence/MG-286/real-comparative-report-20261202.json and real-run-meta.json, the MG-642 real-song stages and wire logs (.autonomy/evidence/MG-642/real-song/), the MG-375 real-* runs and the MG-201 real-client session. It verifies every plan file against its cell's mgl_sha256, grades each record bindable or unbindable (with the reason), and writes the source census (records per source, provider, arm, prompt and seed; accepted plans per arm; files whose hash differs) to corpus-census.json. The census also counts, per provider, calls whose stop reason is the output cap and the share of recorded output lengths the shipped default caps would truncate (red-team case RT-C12-1, upheld above 20%). It freezes scripts/experiments/prompt_attributes.json: for each of the 30 tuning prompts in docs/lab/engineering/protocol/prompts/tuning.json the stated attributes (tempo hint, key tonic, mode where stated, metre where stated, genre hint), each marked with its source (`text` when the prompt text states it, `hint` when only a hint gives it), written by rule from the prompt text and hints before any Round 6 scoring and pinned by sha256; and, by the same rule, scripts/experiments/holdout_attributes.json for the 10 held-out prompts P031..P040 of docs/lab/engineering/protocol/prompts/holdout.json (committed prompts, not sealed files; their file hash is checked against holdout_sha256 in docs/lab/engineering/protocol/preregistration-v1.json)
- Acceptance: The census equals the X8 counts (183 accepted plans: 54, 55, 46 and 28 per LLM arm; 0 hash mismatches); every record is yielded once; a planted duplicate, a planted hash mismatch and a planted unknown source are handled as specified; the attribute sidecar states key for 30 prompts and metre for 2 (P021 6/8, P028 7/8); the holdout sidecar states key for 10 prompts; the holdout file hash equals the preregistered holdout_sha256; no MG-286 cell uses P031..P040; `ctest --preset windows-msvc-release -R "^(governance\.r6_corpus_loader|governance\.r6_corpus_census)"` passes

**B. MG-165** MGL corpus

- Scope: Create original short exercises and five-minute song plans across genre families.
- Acceptance: All compile, validate and reproduce; no copyrighted fixtures.

**C. MG-1046** F46 KIT-06 Versioned dev corpus and promotion record

- Scope: versioned dev corpus (synthetic public briefs), planted regression, promotion record `mg.kit.promotion/1`, corpus drift as a separate version; consumes F19 lifecycle. Handle F46 KIT-06; group G10 (Wave 2). Start: PRE. Files: tools/evidence/kit/promote, dev corpus under resources. Shared files: S9. Draft predecessors: MG-1045, MG-1069. Later-id ordering (kept out of the Dependency line): MG-1069
- Acceptance: R8F37-AC01, AC02, AC04, AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each

## M21

### Source passage

`docs/lab/paper/v2/reproduction-rules.md` lines 53-59

```
    53  Each mismatch is reported with the first differing event or value and exactly one cause:
    54  
    55  1. `float_order`: shown by recomputing the value from the stored inputs in higher precision. If that cannot be shown, the cause is `unexplained`.
    56> 2. `library_unspecified`: the difference traces to behaviour the C++ standard leaves unspecified, which the two standard libraries implement differently. Examples are the order of equal keys after `std::sort` and the iteration order of unordered containers. The report names the call and shows, on a scratch copy, that a total-order comparator or an ordered container removes the difference. The entry is reported as "not reproduced (library_unspecified)": a portability finding, kept apart from `unexplained`, never a pass.
    57  3. `toolchain_version`: Track A used a near-match toolchain that the record does not name.
    58  4. `input_drift`: an input hash differs, so the run did not use the frozen inputs. That run is invalid and is re-run once on the correct inputs.
    59  5. `unexplained`.
```

### Candidate items

**A. MG-983** Linux configure, build and test presets (GCC and Clang, Ninja, Qt 6 for Linux)

- Scope: Adds linux-gcc and linux-clang configure, build and test presets (Ninja, Release and Debug, Qt 6 prefix from an environment variable, no download), portable compiler flags in cmake/ (-ffp-contract=off for GCC and Clang; no -ffast-math, no -march=native, checked by a governance test), and the mg_core Qt-free link check on Linux. No MinGW. Ready: research's reproduction-rules.md amendment is on main (c2de2b229), so Linux builds may run. Determinism criteria (lead decision 2026-12-06, reversible): -ffp-contract=off, no -ffast-math and no -march=native; every JSON float is written by the one fixed formatter (std::to_chars); a tie that changes an output is fixed in the comparator (full-key ordering or stable_sort) in its own scoped feature with Windows dev outputs byte-identical; a result that depends on library behaviour is reported library_unspecified (not reproduced), never as a pass. Platform seams leave Windows dev outputs byte-identical; Linux CI and tests use dev fixtures only; the run of record stays on Windows
- Acceptance: the Windows presets and their outputs are unchanged (preset JSON diff limited to added entries); on Linux `cmake --preset linux-gcc` configures and builds mg_core; `governance.qt_free_core` passes on both; `governance.r7_fp_flags` fails on a planted -ffast-math, -march=native or missing -ffp-contract=off; tests named here pass; `ctest --preset windows-msvc-release -R "^(governance\.r7_linux_presets|governance\.qt_free_core|governance\.r7_fp_flags)$"` passes

**B. RP-222** Reproduction tracks (R19-11)

- Scope: Windows, WSL and macOS legs at one SHA, labelled exact / tolerance / unavailable; a patched build is never "same-commit". Origin/state: new; folds RP-H (REV-13); cites done RP-033 (Replication). bound 2026-12-10 from alloc-research.md (owner 18:05 'Draft and bind tonight'); steer.md 844e3741f.
- Acceptance: Each leg has SHA, label and log; reproduction labels from MG-1162 used (each leg exactly one of exact / tolerance / unavailable, b148 A2-5)

**C. MG-985** mg_core builds warning-clean with GCC and Clang (generators, analysis, evolution, composer) and cross-platform note identity

- Scope: Portable fixes in src/generators, src/analysis, src/evolution and src/composer; scheduled after G4, G5b and G7b merge. Ready: research's reproduction-rules.md amendment is on main (c2de2b229), so Linux builds may run. Determinism criteria (lead decision 2026-12-06, reversible): -ffp-contract=off, no -ffast-math and no -march=native; every JSON float is written by the one fixed formatter (std::to_chars); a tie that changes an output is fixed in the comparator (full-key ordering or stable_sort) in its own scoped feature with Windows dev outputs byte-identical; a result that depends on library behaviour is reported library_unspecified (not reproduced), never as a pass. Platform seams leave Windows dev outputs byte-identical; Linux CI and tests use dev fixtures only; the run of record stays on Windows. Also (merged MG-985, room for the orchestration and harness groups): A CTest pins notes_sha256 and identity_sha256 of the dev fixture songs, seeds and arms, so the Windows and the Linux build must give the same realised notes (reproduction-rules.md: no tolerance for notes). Ready: research's reproduction-rules.md amendment is on main (c2de2b229), so Linux builds may run. Determinism criteria (lead decision 2026-12-06, reversible): -ffp-contract=off, no -ffast-math and no -march=native; every JSON float is written by the one fixed formatter (std::to_chars); a tie that changes an output is fixed in the comparator (full-key ordering or stable_sort) in its own scoped feature with Windows dev outputs byte-identical; a result that depends on library behaviour is reported library_unspecified (not reproduced), never as a pass. Platform seams leave Windows dev outputs byte-identical; Linux CI and tests use dev fixtures only; the run of record stays on Windows
- Acceptance: Windows Release outputs byte-identical on the dev fixtures (pinned note and SMF hashes); Linux build warning-clean; the pinned hashes pass on Windows and on Linux, and the Linux CI job (MG-993) runs this comparison so std::sort tie cases show up early; a mismatch caused by a tie is reported with the comparator site and fixed in its own scoped feature (MG-994..MG-999 reserved), never by changing the pinned Windows hashes; a planted change fails; tests named here pass; `ctest --preset windows-msvc-release -R "^(core\.r7_linux_build_part2|core\.r7_note_identity)$"` passes

**D. MG-1015** F31-A 42-entry crosswalk

- Scope: 42-entry crosswalk (defaults: kit-op 6, invariant-only 18, retire 15, research decides 3); call provenance; E41 split with F13. Handle F31-A; group G4 (Wave 1). Start: PRE (data only; no entry code changes). Files: entry catalog rows (data). Shared files: S8. Draft predecessors: chore; research disposition
- Acceptance: R8F31-AC01, AC03 (round8-master-plan.md section 6); the feature's spec names the tests for each

**E. MG-989** Credential store and transcript cipher on Linux, replacing DPAPI there

- Scope: A credential store seam: Windows keeps DPAPI and the Windows credential store; Linux uses the Secret Service over QtDBus and refuses to store a secret when none is available (never plaintext). The transcript cipher and audit store use the seam. Offline default and consent rules unchanged. Ready: research's reproduction-rules.md amendment is on main (c2de2b229), so Linux builds may run. Determinism criteria (lead decision 2026-12-06, reversible): -ffp-contract=off, no -ffast-math and no -march=native; every JSON float is written by the one fixed formatter (std::to_chars); a tie that changes an output is fixed in the comparator (full-key ordering or stable_sort) in its own scoped feature with Windows dev outputs byte-identical; a result that depends on library behaviour is reported library_unspecified (not reproduced), never as a pass. Platform seams leave Windows dev outputs byte-identical; Linux CI and tests use dev fixtures only; the run of record stays on Windows
- Acceptance: Windows credential and transcript tests unchanged; on Linux a missing Secret Service refuses with a clear message; no secret is written to disk in plain text (test); tests named here pass; `ctest --preset windows-msvc-release -R "^(qt\.r7_credential_store|qt\.r7_transcript_cipher_linux)$"` passes

**F. MG-991** Studio hosts, CLI entry points and the studio window (offscreen) on Linux

- Scope: src/cli, src/cli_ws and src/mcp entry points (main, studio host, MCP main, bench, script) on the seam, with SetErrorMode kept on Windows. Ready: research's reproduction-rules.md amendment is on main (c2de2b229), so Linux builds may run. Determinism criteria (lead decision 2026-12-06, reversible): -ffp-contract=off, no -ffast-math and no -march=native; every JSON float is written by the one fixed formatter (std::to_chars); a tie that changes an output is fixed in the comparator (full-key ordering or stable_sort) in its own scoped feature with Windows dev outputs byte-identical; a result that depends on library behaviour is reported library_unspecified (not reproduced), never as a pass. Platform seams leave Windows dev outputs byte-identical; Linux CI and tests use dev fixtures only; the run of record stays on Windows. Also (merged MG-991, room for the orchestration and harness groups): src/gui (main window, piano roll acceleration, system prefs) on the seam; Linux runs with QT_QPA_PLATFORM=offscreen in tests. Ready: research's reproduction-rules.md amendment is on main (c2de2b229), so Linux builds may run. Determinism criteria (lead decision 2026-12-06, reversible): -ffp-contract=off, no -ffast-math and no -march=native; every JSON float is written by the one fixed formatter (std::to_chars); a tie that changes an output is fixed in the comparator (full-key ordering or stable_sort) in its own scoped feature with Windows dev outputs byte-identical; a result that depends on library behaviour is reported library_unspecified (not reproduced), never as a pass. Platform seams leave Windows dev outputs byte-identical; Linux CI and tests use dev fixtures only; the run of record stays on Windows
- Acceptance: Windows CLI outputs byte-identical on the CLI test fixtures; `midigenesis_studio_core studio --help --json` equals on both platforms; Windows GUI tests unchanged; the offscreen smoke test passes on Linux; tests named here pass; `ctest --preset windows-msvc-release -R "^(cli\.r7_linux_hosts|gui\.r7_linux_offscreen)$"` passes

## M22

### Source passage

`docs/lab/paper/argument-nodes/C08.md` lines 1-7

```
     1  ### C08 (RP-125) - Editable symbolic outputs and cross-tool inspection
     2  - **Claim (final):** Editable MIDI and MusicXML outputs use formats named tools read; roundtrip differences are enumerable after normalisation for a named tool and metric; deterministic or lossless roundtrip not claimed.
     3  - **Warrant:** Toolkits read MIDI note, timing and tempo events; MusPy writes them (R1: Raffel-Ellis; MusPy, Partitura design statements). Ticks make onsets computable; a MusicXML-to-MIDI path: 3-5% missing or extra notes, 13.63% duration errors (R2: Beyer-Dai). MusicXML encodes structure MIDI lacks (R3: same study, fewer duration/staff errors; MusPy, Partitura, music21). Canonical forms give diff tools fixed units (R4: Foscarin et al.; Hajič jr. et al.; Mayer et al.; Nápoles et al. 2018). Jointly, R1-R3 show what named tools read per format; R4 makes roundtrip differences enumerable.
     4> - **Qualifiers:** R1 and R3 have one direct link each; their other links are toolkit design statements (background). Meta-events defaulted; exports can be malformed; readers differ (MusPy skips most expression text); MusicXML duration fields conflicted in 28% of 235 ASAP scores (Géré et al. 2025); diff-tool counts differ 2.1-4.4x on 6/7 pairs, metrics up to 2.3x; human-severity agreement moderate. Our MusicXML silently drops tempo/key changes, doubled pitches, unequal chord durations.
     5  - **Strongest counterargument:** Red team RP-145: cross-tool inspection measures the tools, not the music; no MIDI or MusicXML roundtrip ran. **Response:** conceded (Claim narrowed); for MidiGenesis exports, a proposal, not a result.
     6  - **Experiments:** X5 (limit): MGL compile-decompile-compile identical in 21/44 (MGL 19/20; `generate` 2/24); 2,521 same-pitch overlaps dropped, none added; one comparison (canonical note events). X1 (for, limit): 72/72 and 60/60 byte-identical; one machine, fixed build, seed. X8 (for, limit): 181/183 recorded LLM plans roundtrip identical; 8 same-pitch overlaps dropped, none added.
     7  - **Edges:** depends on C01 (exports compiled output); qualified by C13 (loss counts: diagnostics); relates to C20 (X1). No C05 edge (its tools read the internal score).
```

### Candidate items

**A. MG-102** MusicXML export

- Scope: Implement notation-oriented MusicXML for supported notes, meter, key and parts; report unsupported expression.
- Acceptance: Validate XML schema and known score fixtures.

**B. MG-648** Package export fidelity report

- Scope: Every export lists what it dropped (tempo changes, key changes, within-chord duration differences, duplicate pitches, same-pitch overlaps) in a sidecar report and the UI; structure check runs on bundles
- Acceptance: Planted drop cases each appear in the report; no export silently drops; `ctest --preset windows-msvc-release -R "^(core\.r6_export_drop_report|cli\.r6_export_report)"` passes

**C. MG-830** MIDI fidelity: markers, key changes and one export report for every MIDI path

- Scope: Close RP-178 F3-01, F3-02 and F3-04 (docs/lab/eng-support/bug-audit/area-3-midi-render.md). (1) Import reads FF 06 markers into song sections (or reports each one it cannot use) instead of skipping them (smf.cpp:429). (2) Import keeps key changes and key signatures on any track as song key changes; a file with conflicting keys reports the choice; no key is invented (the chore that stops invented key and tempo, chore/rp178-smf-export, lands first). (3) Every MIDI export path (ws export, generate --out, midi-export, mgl compile, album export, MCP export tools) returns the same export report the legacy bundle prints (same-pitch overlap rewrites, key approximations), on stderr for the CLIs and as result fields for MCP. Item 3 extends passed MG-648 under a new id; it does not reopen it
- Acceptance: a composed song exported to .mid and imported again keeps its section names and bars; a file with a key change at bar 5 and a key on track 2 imports both; each of the six export paths prints or returns the same rewrite and approximation lines for the RP-178 overlap fixture; tests named here pass; `ctest --preset windows-msvc-release -R "^(core\.r6_smf_import_markers|core\.r6_smf_import_key_changes|cli\.r6_export_report_every_path|unit\.r6_mcp_export_report)"` passes

**D. MG-774** E07 MIDI roundtrip with two comparison methods

- Scope: Run E07 through the studio CLI (R6-061): export, re-import (SMF only: main has no MusicXML reader, so the MusicXML note F1 secondary was dropped before the freeze; record that pre-freeze deviation in docs/lab/engineering/rounds/round6/results/E-07/deviations.md citing RP-169 U1; no reader is added in Round 6), compare notes, tempo and metre maps with two in-house comparison methods; as secondary checks (the former E66), compile, decompile, compile (R6-009) and export with re-import of the accepted recorded plans read through the R6-220 loader, on the evidence build that includes the lossless decompile fix R6-224. A third-party reader arm is an optional extension (not part of pass; needs a separate owner decision for the download)
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e07)"` passes; done when the registered analysis of E07 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

## M23

### Source passage

`docs/lab/paper/argument-nodes/C11.md` lines 11-17

```
    11  - **Qualifiers:** the contract interacts with each model; format failures partly capability; checks reduce,
    12    not prevent, unsupported requests; latency depends on runtime, weight format (Rajesh, preprint) and cache
    13    state (Gu et al.), staying descriptive; budget-control differences documented, unmeasured; token counts tokenizer-dependent;
    14>   recorded, not pinned, versions; the tested build's audit lacked latency (recorded since 791e516d).
    15  - **Strongest counterargument:** the arms differ below the layer (model, precision, runtime, hardware, serving
    16    stack); the same weights diverge across stacks (Gao; Cai, preprint), mostly in surface form (Reddy, preprint). **Response:** conceded: results compare configurations,
    17    not locality, which needs the same open weights run locally and hosted; remote identity is auditable only
```

### Candidate items

**A. RP-180** Second review wave and fact audit: citation-health data for every cited work from OpenAlex (retractions, versions of record for preprints, citation counts, newest citing works), an independent fact check of every number, citation-attributed finding and code statement in the manuscript, and five new referee lenses (computational creativity and composition practice, programming languages and DSL design, research software and reproducibility, music copyright and licensing, DAW and music-production practice) with forward-citation chasing seeded by the citation-health data; independent verifiers; answers, integration, regrading and manuscript update

- Scope: Second review wave and fact audit: citation-health data for every cited work from OpenAlex (retractions, versions of record for preprints, citation counts, newest citing works), an independent fact check of every number, citation-attributed finding and code statement in the manuscript, and five new referee lenses (computational creativity and composition practice, programming languages and DSL design, research software and reproducibility, music copyright and licensing, DAW and music-production practice) with forward-citation chasing seeded by the citation-health data; independent verifiers; answers, integration, regrading and manuscript update
- Acceptance: specs/rp-180-review-wave-fact-audit: docs/lab/paper/archive/review-wave2/ with citation-health.json/.md covering every work in sources.json (retracted 0 or flagged, preprints with a found version of record listed), fact-check reports covering every manuscript section with each wrong statement fixed or justified, five referee reports, evidence/literature/review-round16-*.json verifications, every new objection answered with a type, claim-strength.md round-2 grades, manuscript 7.1 updated, metered OpenAlex spend within the pass cap, 0 unticked checklist items

**B. MG-677** Audit telemetry fields and audit export

- Scope: Main already records per-call latency and the raw stop reason (audit format v2, merge 791e516d) and cache creation and read tokens (src/ai/audit.cpp); this feature adds only what is still missing: runtime, weight format and quantisation for local models, and an export of the audit as redacted JSON lines with a per-configuration summary table, reachable as `studio audit export --out F` (RP-169 U7; result {calls[{provider,class,stop_reason,tokens,usd,millis}]}, content-free and sorted; JSON output (R6-061 envelope) and exit codes from the one R6-061 table (0 ok, 2 usage, 3 io; verdicts in result.outcome))
- Acceptance: New fields present for mock calls; export contains no prompt text or credentials; `studio audit export` gives byte-identical output twice and exits 3 on an unwritable path; `ctest --preset windows-msvc-release -R "^(core\.r6_audit_fields|cli\.r6_audit_export)"` passes

**C. MG-1163** Every-test audit record (OD-R8-15) (from the Round 8 plan, OD-R8-15; not in steer)

- Scope: One row per registered test and configuration (name, registration, properties, wall/CPU, assertions, consumers, mutation group, disposition, sign-off), generated from the MG-1005 census; MG-1014 already refuses tier entries without an audit row id, but no id produces the rows
- Acceptance: `governance.test_audit_complete`: every census test x config has exactly one signed row with all required columns; planted missing/duplicate row fails

## M24

### Source passage

`docs/lab/research-review-audit/rev01-archive-reconciliation.md` lines 15-54

```
    15  | MidiGenesis research/paper (evidence register, sources) | 6fb973372c8661b817f7990bc1ce408868511913 |
    16  | MG-doc (private source archive) | 78819abaa293f4807db526fa6268f1850f7fb7b9, the snapshot the review used |
    17  
    18> Section 10A of the review joined the register to `index.csv`, which compares one recorded hash with another. This check hashed the actual bytes of every archive file. The archive's PDFs are not redistributed here. This note and the ledger hold only file names, hashes and locators.
    19> 
    20> ## 1. The archive itself
    21> 
    22> - **868 PDFs in `pdf/`, 868 rows in `index.csv`.** Every file's sha256 and size match its index row, with none missing on either side.
    23> - **807 distinct contents:** 58 groups of byte-identical files (119 files) carry different names, for example an `arxiv-` and a `figaro-` name for the same FIGARO v4 PDF. These are duplicates, not different editions, so counts must use distinct hashes, not file names.
    24> - **One empty file:** `neto2026.pdf` is 0 bytes (the sha256 of empty input). No tracked file names it. It should be removed from MG-doc or replaced with the real PDF. That needs the owner, because MG-doc is their private repository.
    25> - **The local cache `docs/lab/pdf` holds the same 868 PDFs.** Every one of them is in the archive. The cache also holds 25 non-PDF files (XML, HTML, Markdown, DOCX, text), which the archive does not back up.
    26> 
    27> ## 2. The 392 counted links
    28> 
    29> | Where the link's source is | Links | How it was matched |
    30> |---|---:|---|
    31> | MG-doc archive, recorded hash = archive bytes | 363 | exact |
    32> | MG-doc archive, no recorded hash, the only local edition is the archive file | 3 | edition reconciled, see section 3 |
    33> | `docs/lab/pdf`, non-PDF full text (JATS XML, HTML, Markdown, DOCX), recorded hash = cached bytes | 10 | exact |
    34> | Gitignored working folders of earlier audits (`out/rp179`, `out/rp180`, `out/paper-cache`), recorded hash = file bytes | 8 | exact |
    35> | Gitignored working folders, no recorded hash, a single local edition | 8 | edition reconciled, see section 3 |
    36> | **Total** | **392** | **0 unavailable** |
    37> 
    38> The review counted 363 exact, 5 candidate-only and 24 unmatched links. The 363 hold on the actual bytes. The other 29 all resolve:
    39> - **18 have a recorded hash that matches a local file exactly.** Their bytes are a non-PDF full text or a copy kept in an earlier audit's working folder. The index-only join could not see either.
    40> - **11 have no recorded hash.** For each, exactly one edition exists locally, and section 3 checks it against the link.
    41> 
    42> None of the 20 work keys the review listed as unmatched is a missing work. Each one's file exists on this machine.
    43> 
    44> The whole register gives the same picture: 460 of 493 links (counted or not) are in the archive, 12 in `docs/lab/pdf`, 8 in working folders, and 13 record no hash. Across `sources.json`, 591 of 697 works have a recorded hash present in the archive. Another 11 match non-PDF files and 28 match working-folder copies. 67 record no hash, and no recorded hash lacks a local file.
    45  
    46  ## 3. Links with no recorded hash: edition check
    47  
    48> For each of the 11 links, every local copy was hashed and its text extracted with `pdftotext -layout`, into a gitignored folder. The check looked at two things:
    49> - which edition the copy is (the arXiv stamp);
    50> - whether the numbers the link quotes in its finding occur in that edition's text.
    51> 
    52> | Reason | Work | Local edition | Check |
    53> |---|---|---|---|
    54> | C01-R2 | arXiv 2305.13971 (grammar-constrained decoding) | v6, `arxiv-2305.13971.pdf` in MG-doc | the finding quotes no numbers; its phrases (input-dependent grammars, cIE, ED, CP) occur in the text |
```
[passage cut at 40 lines]

### Candidate items

**A. RP-107** Evidence C18-R2: Because transformed motif recurrence across separate pieces is a recognised musical link (

- Scope: Evidence C18-R2: Because transformed motif recurrence across separate pieces is a recognised musical link (
- Acceptance: Raise C18-R2 from 3 to >=3 verified full-text links (target 3), with >=1 direct link if any exists (currently 1 direct); otherwise record the searches that show none. Add an argument note: how the links jointly entail the reason, and the strongest counterevidence answered or conceded. Each new link: identity checked (Crossref/DataCite/arXiv), lawful open-access full text downloaded and cached under out/paper-cache with sha256 and source URL, locator read, own paraphrase, directness and counterevidence recorded; search log and screening updated; independent re-review passes; tools/integrate.py rerun.

**B. MG-089** Musical mutation

- Scope: Implement phrase, rhythm, chord, octave, arrangement and instrumentation mutation operators.
- Acceptance: Each mutation respects locks and constraints or rejects candidate.

## M25

### Source passage

`docs/lab/paper/experiments.md` lines 215-254

```
   215  - Median Kendall tau 0.42 against 200 random weightings. H.
   216  - Post hoc null: 0.70 expected; permutation 95% 0.663-0.737; P = 0.15; floor 0.59 (item 16). S.
   217  
   218> **X8 Recorded LLM plans on the pinned build** (row numbers from REV-04 section 2)
   219> 
   220> | Number | Class |
   221> |---|---|
   222> | 229 recorded cells; 56 / 55 / 59 / 59 by arm | C |
   223> | 183 accepted; 54 / 55 / 46 / 28 | C |
   224> | 46 failed (2 Claude, 44 Qwen); 37 without diagnostics, 9 with (4 syntax, 3 unknown names, 2 other) | C, D |
   225> | The 37 "on the output budget or the tool protocol" (reason words) | R, lost record |
   226> | 48 / 77 / 58 accepted after 0 / 1 / 2 repair turns; arm split 0/12/42, 14/41/0, 6/24/16, 28/0/0 | R, lost record |
   227> | Tool-call counts (all 28 Qwen-tools plans; 6 of 14 Claude-tools zero-repair plans) | R, lost record |
   228> | 125 of 183 accepted within one repair turn | R (derived from R), lost record |
   229> | Harness allowed two repair turns; product allows one | G (code); run-meta value R |
   230> | 183 of 183 plan files match their recorded hash | C |
   231> | 176 scored in measure 5 (seeds 2026 and 7); 7 seed-99 plans in measures 1-4 and 6 only | C, D |
   232> | 1,036 commands, 0 non-zero exits, 0 provider calls, 187 inputs hashed | C |
   233> | Valid and compile 183; byte-identical rerun 183; roundtrip identical 181 (minimum 0.989) | C |
   234> | 8 note events lost in 2 overlap plans, 0 added | C |
   235> | 79 plans with unrealised constructs (38 / 23 / 5 / 13) | C |
   236> | Measure 5 tables (ITT and PP; key b = 10, 10, 7, 4 and c = 0 at seed 2026 PP) | C |
   237> | P-text key 20/30; parser reads the stated key in 18 of 30 prompts | C, P |
   238> | Declared-scale share; construct counts (measure 6) | C |
   239> | Code distance d1a4b24a to f30c9b8d | G |
   240> | Generation timestamps | R, lost record |
   241> | Same-team repetition reproduced both result files byte for byte | Recorded outcome only; no committed log |
   242> 
   243> Committed X8 artifacts (sha256 of the files in this worktree):
   244> - `exp/x8-results.json` 187e59fdacd5c819f786f6bb2e8103f4e2bccd76ae3c9c0d89f9c256f0b1cce9
   245> - `exp/x8-results.md` 5ef47d21b08930b5896135147cea7781740260f9d6a423cfecd66259b37d39ab
   246> - `exp/x8-plan.md` f52ae393ead60c6afdb5feeacb75cf9cdc5f8bc818bf827fdf77609bbc8133cf
   247> 
   248> The same-team repetition above is repetition, not reproduction. The planned RC1 reproduction order is in section 5.4.
   249> 
   250> ### 4.5 X8 denominator flow
   251> 
   252> From REV-04 section 3. The repair-turn split is from the lost record and cannot be re-checked.
   253> 
   254> | Step | Count | By arm (Claude direct / Claude tools / Qwen direct / Qwen tools) | Class |
```
[passage cut at 40 lines]

### Candidate items

**A. MG-953** `mg_evidence cleanroom`: rebuild a commit in a detached worktree and compare

- Scope: Ports the evidence.py clean-room driver: a detached worktree of a named commit, the record's configurations, no shared build outputs, then `bundle compare`. Equivalence-checklist.md section 5 row(s) O7. Repository tooling in mg_evidence (tools/evidence; links mg_core only, never Qt, no network connection, git through the existing process helper), canonical JSON with schemas under docs/cli/schema/. The Python it replaces stays as the oracle until the removal group R makes it a thin wrapper
- Acceptance: the verdict per bundle pair equals evidence.py (identical, or different with the same first differing offset per file, environment fields apart) on an identical pair, a one-content-byte pair and a volatile-only pair; the worktree is removed afterwards; rows O7 with their planted cases; acceptance is research's equivalence-checklist.md section 5: old vs new only on mock or dry-run runs on dev and synthetic data and on dev operator transcripts with planted copies (5.1), never registered mode, the holdout, its backup or the sealed briefs, and the slot agent never runs a registered entry on registered inputs; compared mechanically by `mg_evidence equiv`; rule 5.3: only the manifest and journal fields listed in the path map before merge as code identity may differ, and any other difference returns the group; the row's planted cases give the same verdict and record old and new; path-map rows (old path, new command, commit, test names) and the orchestration section of the equivalence report are delivered and research checks them at merge; tests named here pass; `ctest --preset windows-msvc-release -R "^(evidence\.r7_cleanroom|governance\.r6_cleanroom_compare|governance\.r6_cleanroom_planted_diff)$"` passes

**B. MG-625** Prompt kit in the product

- Scope: Upgrade the plan, melody and critic prompts to the lab prompt kit: require harmony, a bass track and REGISTERs, loop-length and register-layout rules, 8-16-bar sections, the full error and lint messages in the repair turn, chord tones per beat for the melody role, the avoid list, critic output as MGL diffs citing tool facts, album bible, track list and pairwise judge prompts, and a reasoning budget or no-think plan mode for local Qwen (research EP-23, pilot P1a F-P1-3)
- Acceptance: Prompt text is versioned and tested; mocked runs show the lint report in the repair turn; the 6-brief plan-quality A/B is defined before any benefit is claimed

**C. MG-673** TENSION and CADENCE realisation

- Scope: Realise the TENSION curve (density, register, dynamics) and CADENCE targets at phrase and section ends, or flag the field as declared-not-realised; engines receive position-in-form cues
- Acceptance: Realised tension curve correlates with the declared curve above the frozen threshold on fixtures; cadence targets are met at declared ends; unrealised fields are flagged; `ctest --preset windows-msvc-release -R "^(core\.r6_tension_realised|core\.r6_cadence_realised)"` passes

**D. MG-637** Plan directive realization

- Scope: Realize ENERGY TO, VARIATION, DEVELOPMENT, VOICING and CADENCE, or mark each in the plan editor and validator as having no effect (research EP-16)
- Acceptance: Each directive either changes the output in a test or produces a visible no-effect warning

**E. MG-813** E58 recorded-plan re-analysis: recompile drift by cause, constructs, repair funnel and seed variance

- Scope: Run E58 (weight reanalysis) on all accepted recorded plans on the evidence build: recompile each and compare with the recorded midi_sha256, classifying every mismatch by the cause list frozen in E58 before the run (R6-013 CADENCE realisation, R6-015 energy and density fix, export version-1 re-encoding as found by X8, any other engine-version change recorded by R6-003); count the MGL constructs each arm uses against the productions of the R6-166 grammar export; tabulate the repair funnel per arm (requests, repair turns, final status) from the cells; and re-realise each plan with five extra engine seeds to split metric and adherence variance into prompt and engine-seed parts
- Acceptance: Registered descriptive analysis ran; counts and the mismatch-by-cause table recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e58)"` passes; done when the registered analysis of E58 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**F. RP-177** New engineering directions from the evidence corpus: survey the counted works plus contrary and red-team evidence against the current product and the frozen Round 6 plan, and propose novel, evidence-backed, agent-completable engineering directions not already in Round 6, with acceptance tests

- Scope: New engineering directions from the evidence corpus: survey the counted works plus contrary and red-team evidence against the current product and the frozen Round 6 plan, and propose novel, evidence-backed, agent-completable engineering directions not already in Round 6, with acceptance tests
- Acceptance: specs/rp-177-engineering-opportunities: docs/lab/eng-support/opportunities.md with >=12 directions, each citing >=2 read sources (work_key + locator), the gap in current code (file:line), a falsifiable acceptance test, a size estimate and a dedup check against docs/lab/round6/ledger-proposal.json; top items handed to engineering as Round 7 backlog proposals; 0 unticked checklist items

**G. MG-1111** E32 album route: auto album records an mg.album/1 revision

- Scope: auto album stores an mg.album/1 album revision from its track branches, so `album duplicates` and the other album commands see the album it made (owner decision, lead session 2026-12-10, verbatim: "Auto album saves an album"). Today the auto album route (src/composer/autonomous_album.cpp, src/cli/studio_auto.cpp) leaves track branches but no album revision, so the E32 album route has no album for the MG-746 near-duplicate guard to read. The E32 step list (tools/evidence/entries/e32.cpp) gains the album step, and a test runs the real studio, not the simulated one. The MG-746 guard and its exemption are unchanged. Handle E32 album route; group G17 (Wave 3). Start: X06. Files: src/composer/autonomous_album.cpp, src/cli/studio_auto.cpp, src/workspace/album_store.cpp (album revision write only), tools/evidence/entries/e32.cpp, their tests. Shared files: none. Draft predecessors: MG-746. Effort about 4 h
- Acceptance: after `studio auto album` on a development brief, the workspace holds an mg.album/1 revision naming every track branch the run made, and `album duplicates` and the other album commands read it; the E32 step list includes the album step; a test against the real studio binary (not the simulated studio) proves both; no provider call; the feature's spec names the tests for each

## M26

### Source passage

`docs/lab/research-review-audit/agents-1210b/b105/part-1-v6.2-dispositions.md` lines 9-44

```
     9  ## New findings (b114 §A)
    10  | N | Sev | Disposition | Where in v6.2 | Note |
    11  |---|---|---|---|---|
    12> | 1 | major | resolved | §23a (H1/H2), §3.1, §6, §10, §21 item 6, §23, §25 Guards/Writer | Two hashes: H1 (every cell literal: numbers, rules, formulas F1-F7, owner values) before the writer's first input; H2 (F0b values, each with formula id and input receipt hashes) before seal and pilot. N and the Q11 variant rule moved into H1 as literals; N = 4 now only before H1 (narrows V4-2). §25 counts non-literal cells per hash |
    13> | 2 | major | resolved (data F0b-4-owed) | §21 item 1, §16 L-profile, §23a G1 row, §25 Timing | Hashed manifest with past T_cut; all requests of the model id, pooled, no status/lane/arm/brief/outcome filter; only output_tokens and latency_ms; script hash in H1; EL extracts (not a design author), publishes n and p50/p90/p99 only; cap at 3000 = truncated answer; fallback only at n = 0; RT check replaced by script/field/manifest/extractor checks; task-shape mismatch disclosed as L-profile |
    14> | 3 | major | resolved | §9 rows 9-10, 12; §10; §11; §14.1; §23a F1-F4; §25 Guards | F1 deadline = 16 x 3N x (2 x L99 + 5,000) ms; F2 per-request threshold 2 x L99; F3 T_b 24 h; F4 token caps = sums at maximum size (backstops, trip = driver fault, so the ceiling is C only). Computed and logged before the first G1 receipt; never changed after a G1 or pilot result; change = new design. F1-F3 constants are I (research proposal) |
    15> | 4 | major | resolved | §1, §16, §23 V3-3, §25 Guards | t_a on the analysed pairs' cells (all-initiated shares printed alongside); bound stated as realized and conditional on prefix equivalence and D1-D2; one-sided 95% Clopper-Pearson limits printed as information; G3 stays a point rule |
    16> | 5 | major | resolved | §13 (ii), §11 table, §20, §21 item 3, §25 Money | ST-3 wording adopted: no dispatch while any billed check is open; no block start before the previous end check closes PASS; open past T_b = block-level administrative halt; three fixtures |
    17> | 6 | major | resolved | §25, §24, §26 | Every RT, N and ST id in exactly one group (RT-4, 11 into Guards; RT-14 only in Timing; RT-20 in Notes with a one-group-per-id count). Added literal checks: G3 and flag string-equal to H1; F5 recomputation selects the same C_k; truncation, N-exhaustion, backstop, F4, D1 and D2 fixture ids PASS; §13 per-name definition count = 1; Notes term list with counts |
    18> | 7 | minor | resolved | §10, §16 per-arm list and L-N, §25 Arm fairness | N-exhausted attempts and assigned-policy-failure songs per arm; limitation L-N |
    19> | 8 | minor | resolved | §21 item 2, §23a dev row, §25 Arm fairness | K reached without both passes = F0b-2/3 FAIL (no-go); per-arm arm-only vs shared fix counts logged and reported |
    20  | 9 | minor | resolved | §12 | G2/G3 mismatch stated; GO packet prints per-arm pilot terminal-stop shares (custodian, not Q); no rule change |
    21  | 10 | minor | resolved | §14.1 | Band-edge and monotonicity side effects stated; optional slack block declined (logged in H1) |
    22  | 11 | minor | resolved | §21 item 1 | Path rule worded for both arms |
    25  ## Partial dispositions of v6.1 (b114 §B)
    26  | RT | Residue (b114) | v6.2 disposition |
    27  |---|---|---|
    28> | 3 | T_b wording left a 40U window | resolved by N5/ST-3 |
    29> | 7 | sample share read as population bound; prefix-equivalence condition dropped | resolved by N4/ST-1/ST-2 |
    30> | 8 | deadline value had no rule and could move after G1 | resolved by N3 (F1, fixed before the first G1 receipt) |
    31> | 11 | hash rule contradicted later-fixed rows; no §25 packet | resolved by N1 (H1/H2) and N6 (Guards); OWED owner cells remain owner-owed and block H1 |
    32> | 13 | selection, filters, fallback, fit, max_tokens open; RT check tautological | resolved by N2; data stay F0b-4-owed |
    33> | 20 | unassigned rows, missing and non-literal checks | resolved by N6 |
    34> 
    35> ## ST text corrections (b113)
    36> | ST | Item | Disposition | Where |
    37> |---|---|---|---|
    38> | 1 | G3 deadline extension needs D1 (no remaining time or allowance in any request or harness rule) and D2 (in-flight-at-deadline booked as deadline) | resolved: b113 corrected §1 text adopted; D3 noted as met by §11; §9 row 3 and §11 deadline row; D1 grep and D2 fixtures in §21 item 3 and §25 Guards | §1, §9, §11, §16, §20, §21, §25 |
    39> | 2 | bound is on realized shares | resolved: "realized" in §1 and §16, CP limits as information | §1, §16 |
    40> | 3 | billed-check gating, else g_max = 2 | resolved (= N5); optional sharpening (class spend <= 20U) adopted | §13, §11, §21 |
    41> | 4 | wording notes: "both arms at p", one-arm 0.325, G1-alone 60%, band 0.47-0.50, floor U = (360,000,000 - X)/200, C grid illustration | all applied | §12, §14, §14.1 |
    42  
    43  ## Counts
    44  New findings 12: resolved 11 (one with data F0b-4-owed), owner-owed 1 (N12), rejected 0. Partials 6: all resolved in
```

### Candidate items

**A. MG-1128** Plan stage output limit, bounded continuation and single stop code

- Scope: the aisong plan call gets its own output-token limit, separate from the role limits; one bounded continuation turn when the plan stops at the limit, with its worst-case cost reserved before the send and no resend of an uncertain request; one failure code per stop reason (today one max-token stop is logged as both provider.max_tokens and response.truncated); tests: mock A1-A4, live L1-L2 under a cap. Source: research b6 (research/paper 7c01540bd): 32 of 136 M-batch stops were single plan calls at exactly 8192 output tokens with no repair; steering 13.R2 G3. Observability (research request, rulings section 35, research/paper 336942f6a): from Round 8 aisong's result.json records the turns used and the outcome of every role loop (success included), the role on each `wire.results[]` send, a budget.tokens refusal counter, the granted max_tokens of every call, and `--plan-max-tokens`. Size M+; the observability part may be split into its own id at the specify step if the feature grows past about 3 h (cycle-time rule 7). Group G18 (Wave 4). Start: after the experiments end; never on the frozen build. Files: the aisong plan stage, its provider stop mapping and result writer, their tests. Shared files: none
- Acceptance: mock A1-A4: the plan limit is applied apart from the role limits; a plan stopped at the limit gets exactly one continuation turn whose worst-case cost is reserved before the send, a reserve shortfall refuses it before any send, and an uncertain continuation is never resent; each stop reason gives exactly one failure code; result.json carries the per-role-loop turns and outcome, the role of each wire.results[] send, the budget.tokens refusal count, each call's granted max_tokens and --plan-max-tokens; live L1-L2 run only under an owner-approved cap; the feature's spec names the tests for each

**B. RP-196** 50 red-team lines: v6 text plus non-writer PASS (CR-17)

- Scope: 48 scored rows (32 b101 + 16 inherited b82/b89) and 2 notes; each needs v6 text and a non-writer PASS with citation. Includes b140's 13 majors on v6.4. Origin/state: new; folds R19-29 (b84 M9: independent design red team); b103 part 1 §3 list; b110/b114/b140 reviews done, PASS column open. bound 2026-12-10 from alloc-research.md (owner 18:05 'Draft and bind tonight'); steer.md 844e3741f.
- Acceptance: 50/50 lines have a v6.x section cite and a PASS by a reviewer who wrote none of v6-v6.5; 0 open blocker/major; table committed with counts

**C. MG-1141** Truncated role answers: no silent offline fallback

- Scope: today src/ai/role.cpp:422 refuses a max_tokens reply and specialist_util.cpp:161-163 falls back to offline silently, so the song still ends rc 0. Scope: a per-role truncated-fallback count and reason in result.json and in the song record; a song-level `all_roles_model_written` flag; the fallback is announced, never silent (CLAUDE.md offline rules); the USD 400 study's qualification refuses songs with a fallback part. Not MG-1128 (plan stage only). Placed before the fullsong study ids (MG-1133, MG-1134). Source: research rulings section 70, crosswalk T02; acceptance file docs/lab/research-review-audit/agents-1210b/b81-mg1141-1142-acceptance.md (research/paper). Group G18 (Wave 4). Start: after research's T6 verdict. Files: src/ai/role.cpp, the specialist fallback path, the result and song-record writers, their tests. Shared files: none
- Acceptance: planted max_tokens role replies give the right per-role count, reason and `all_roles_model_written` = false, and the fallback is announced; the study qualification refuses a song with a fallback part; a clean run is byte-identical apart from the new fields; the feature's spec names the tests for each

**D. MG-089** Musical mutation

- Scope: Implement phrase, rhythm, chord, octave, arrangement and instrumentation mutation operators.
- Acceptance: Each mutation respects locks and constraints or rejects candidate.

**E. RP-201** B1 study-method closure (CR-15)

- Scope: Close B1 on all five items of steer §8: lead's both-arm F0b-4 receipt (G1 ≤ 4/40 per arm, RT-reviewed), ST re-run of d*, same-ceiling mock, decision-table hash, owner floor record. Origin/state: new; d* code b103 (dstar_r12.py), b113 lemma. bound 2026-12-10 from alloc-research.md (owner 18:05 'Draft and bind tonight'); steer.md 844e3741f.
- Acceptance: 5/5 items each with a receipt hash; ST's independent d* re-run reproduces d* − d ≤ larger cap-stop share (≤ 0.046 where G1 holds); denominator and domain fixed before pricing; ST and RT reviewers are non-writers of MG-1079 003 and MG-1152

**F. MG-1152** F0b-4 both-arm synthetic ceiling receipt

- Scope: 0 USD mock receipt at one ceiling for both arms; denominator and domain committed before pricing; G1 rule (<= 4 of 40 paths stop on the ceiling in each arm). Feeds B1 item 1 (RT-reviewed). Guard: execution (not specify) pauses in quiet windows (E06/E13/E29/E41/E46/E49) and never touches the frozen bin-root
- Acceptance: `mg_evidence f0b4-receipt --mock` exits 0 with spy = 0; receipt JSON has per-arm cap-stop counts and the pre-pricing domain hash; planted 5/40 arm reports G1 fail

**G. MG-012** Note and track model

- Scope: Typed note, chord, track, clip, instrument, articulation, velocity, channel and stable IDs.
- Acceptance: Validate illegal pitch/velocity/duration, overlap policies and percussion channel mapping.

## M27

### Source passage

`docs/lab/research-review-audit/doc-cut-decision-packet.md` lines 296-313

```
   296  
   297  **Earliest.** At that study's registration.
   298  
   299> ### Decision 7. Recorded help text that names `docs/lab/p1/RESULTS.md`
   300> 
   301> **In plain words.** When `p1/RESULTS.md` is merged and deleted, is the `studio corpus` default and its recorded help
   302> text updated, or left pointing at a missing file?
   303> 
   304> **Status.** Open. Readers rechecked at b2b39e3dc; unchanged.
   305> 
   306> **Options.**
   307> 
   308> | Option | Deletes | Keeps | Count effect |
   309> |---|---|---|---|
   310> | **A. Repoint the default and re-record `help.json` in Round 8, in one change (Recommended)** | `p1/RESULTS.md` after the move | nothing extra | 0 |
   311  | B. Keep the old default as a dead string | `p1/RESULTS.md` | old help text | 0 |
   312  | C. Keep `p1/RESULTS.md` in place | nothing | +1 file | +1: total 35 |
   313  
```

### Candidate items

**A. MG-538** Shortcut help

- Scope: Searchable keyboard reference and context hints
- Acceptance: Actions match actual mappings and locale

**B. MG-1099** F43-a Documentation consolidation below 40 docs

- Scope: count and plan only, zero deletion: count record 1, the disposition lists, the owner answers, the projection, the protected steps, the amendment text and the split of the deletions into MG-1112..MG-1126 (the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e)); zero files changed outside its folder, so it can pass on a later gate. The deletions themselves are MG-1112..MG-1126. Handle F43-a; group G22 (Wave 5). Start: PRE (no deletion). Files: its spec folder only. Shared files: none. Draft predecessors: none (narrowed 2026-12-10; the deletions keep MG-1018, MG-1053, MG-1086, MG-1087 as predecessors)
- Acceptance: R8F43-AC06 (round8-master-plan.md section 6; the map is the evidence); SC-001..SC-007 of its spec; the branch diff outside the feature folder is empty; the feature's spec names the tests for each

**C. MG-421** Move and resize

- Scope: Drag preview with constrained pitch/time, edge handles and commit on release
- Acceptance: Cancellation restores original; lock/negative duration refused

**D. RP-189** docs/lab inventory and merge plan (toward < 40 docs)

- Scope: Inventory every git-tracked docs/lab file outside docs/lab/engineering (687 .md today, holdout pruned): owner, readers, frozen/registered or living. Map each living doc to one of the 19 research targets; the plan moves and deletes nothing. Aligns with eng MG-1099, 1121, 1122, 1125, 1126 and the spec-file one-home rule (specs/NNN-… only, never copied). Origin/state: new (audit RP-189, subject changed: see §0). bound 2026-12-10 from alloc-research.md (owner 18:05 'Draft and bind tonight'); steer.md 844e3741f.
- Acceptance: Inventory lists every file with its class and readers; map gives keep / merge target / retire-after-X06 per living doc; honest counts (pages, files, protected) reported (11.10 Q7); research target = 19, total < 40; 0 frozen or repath.cpp registration paths in any merge list; parked docs-system records (11.10, documentation-modernization.md, DV/DM lists) marked keep (the only records protected from "delete, not archive", owner 18:19); 0 spec files copied or mirrored; reviews.md open items 21-22 closed or carried. One file walk may also serve RP-233 (b146 D4)

**E. MG-1113** F43-B Reader migration and resource moves

- Scope: 1,350 non-prose resources and the 170 code-read prose files: readers repointed, machine-read files moved to resource paths, human prose queued for the manual; likely split by area (public `docs/cli`, `docs/mgl`, `docs/mcp`; `docs/lab/reference` and catalogs; engineering register and rounds data) under cycle-time rule 7; the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e), id B. Group G22 (Wave 5). Start: after the experiments end. Files: the moved resources and their readers. Shared files: none
- Acceptance: `git grep` finds no reader of any moved path; the recount shows the rows gone from `docs/`; targeted tests and the batch gate green; Windows outputs byte-identical; the feature's spec names the tests for each

## M28

### Source passage

`docs/lab/paper/v2/rc1-introduction-draft.md` lines 12-51

```
    12  
    13  ## What MidiGenesis is
    14  
    15> MidiGenesis is an open-source (MIT), local-first program that composes original, editable multitrack MIDI. It has a
    16> Qt-free C++20 core, a command-line tool, a Qt 6 studio and a local MCP server. The built-in engines compose offline and
    17> deterministically: the same request and seed give the same MIDI on the same build. A language model is optional. When
    18> one is used (Claude over the official API, or a local model), it writes a plan in MGL, the project's checked plan
    19> language, and the engines turn that plan into notes. The model can also call a set of read-only musical tools, within
    20> consent, budget and audit limits. (`README.md`, opening paragraphs and "What it does")
    21  
    22  ## The question the RC1 runs ask
    23  
    24  The runs ask how the in-app Claude API makes MIDI songs with MidiGenesis's own tools and settings, on the
    25  release-candidate build (RC1) and on two unfrozen builds. Each lane asks a narrower version of that question:
    26  
    27> - whether the product's plan-first song route follows a brief's stated attributes differently from simpler ways of
    28>   asking the same model (RP-031 stage 2, the registered run of the paid evidence supplement);
    29> - how tool-iteration limits, role answer length and role turns relate to accepted output and failures (T1, T1b, T2);
    30> - how far RP-031's samples and T1's contrast hold up on new seeds (RR-1..RR-5, P3);
    31> - how the optimised build, with and without role tools, behaves on the same briefs, and what a song costs (lanes O,
    32>   P2 and P5);
    33> - and, outside any study, complete songs for the owner's own use (P1, cited only as a labelled scale reference).
    34> 
    35> (`docs/lab/paper/v2/rc1-methods-draft.md`, sections 1-4)
    36> 
    37> Related work has studied general language models writing symbolic music directly, and harnesses that plan, check and
    38> repair (`docs/lab/paper/v2/rc1-related-work-draft.md`, sections (a) and (b)). The project's first claim, C01, is that
    39> an explicit checked plan realised by a deterministic program could meet stated musical constraints better than direct
    40> note writing; its outline records the limits of that claim (`docs/lab/paper/assertionoutline.md`, C01). The RC1 runs
    41> are not a test of C01. If they show anything, it is how this one product's route behaved in one window.
    42  
    43  ## Why the runs are exploratory
    44  
    45> On 2026-12-09 the owner ruled the RC1 freeze runs (RP-031 and its supplement) exploratory; every other paid line of
    46> the window carries the same label under its own protocol. Three reasons stand behind the label: the 30 briefs used by
    47> most lanes are the development briefs that tuned the prompt kit; every paid line was designed to run on one Windows
    48> host, one key ring and one stretch of provider time, with arms in fixed orders, so drift and arm cannot be separated;
    49> and several lines were added after their parent line or the registered study started, and the key rule changed during
    50> the window. So no claim grade moves, no RC1 row counts in any later study's
    51> sample, and RC1 is never pooled with the next study. Its role is to give design inputs (whether the machinery works,
```
[passage cut at 40 lines]

### Candidate items

**A. MG-1101** F39-E Final turn without tools at the tool-loop limit

- Scope: final turn without tools at the tool-loop limit. Today `runToolLoop` (src/ai/toolloop.cpp:66 clamps maxIterations to 1..32; :190 returns `tool.loop_limit`) ends the cell with no final answer. New behaviour: when the limit is hit, send exactly one request with tools withheld. Its worst-case cost (max output tokens at the provider price) is reserved before the request. Its outcome is a valid answer or an invalid outcome with a reason, and it is journaled so a resume never sends it again (never a resend). Tests on a mock provider and transport spy: (1) the limit is hit; (2) exactly one tools-withheld request follows (the spy counts 1, the request has no tool list); (3a) a valid final answer is accepted; (3b) a tool call or malformed reply in the final turn gives an invalid outcome with no further request; (4) a reserve shortfall refuses the final turn before any send; (5) resume after a crash between the final send and its result records uncertain and does not resend. `studio_toolsafety_limits.cpp` scripts never_ends/repeat_call get the new expected sequence. Handle F39-E; group G18 (Wave 4). Start: X06; backlog only, never on the frozen build. Files: src/ai/toolloop.cpp, include/midigenesis/ai/toolloop.h (an option such as finalTurnWithoutTools, default on only for the post-X06 build), src/mcp/studio/studio_toolsafety_limits.cpp, src/cli/studio_toolsafety_inject.cpp (code mapping), toolloop journal hooks. Shared files: none (toolloop.cpp has no other Round 8 writer). Draft predecessors: MG-1079 (reserve), MG-1078 (transport spy)
- Acceptance: R8F39-AC02, AC03 (spec item from the RP-031 A+B research finding; appended id so no row is renumbered) (round8-master-plan.md section 6); the feature's spec names the tests for each

**B. RP-190** 400 USD study design v6.5 to an H1-lockable text

- Scope: Close v6.5 from the existing dispositions (b140 F1-F20, b141 gaps 1-5, owner literals b136 incl. L2/L3/L6 of 18:19); recompute ρ, W, U, n_G and fixture domain at N = 3 (144 dispatches) and state N = 4 (192) in Appendix Z. Fix pilot rules G2 and estimand rules G3 in the text. Place the 6 findings-backlog entries that block the study pilot. Origin/state: new (audit RP-190, superseded by RP-D; reuses the number); folds RP-D (R19-07 rubric text, 16, 28, 32; R19-21 deferred per b103) and R19-15, 19 (b84 B2); folds the audit's old RP-195 subject (6 pilot-blocking findings-backlog entries); v6.5 and its dispositions file exist (f8ed5578f); cites done RP-175 (power recheck). bound 2026-12-10 from alloc-research.md (owner 18:05 'Draft and bind tonight'); steer.md 844e3741f.
- Acceptance: Dispositions file `A/b105/part-1-v6.5-dispositions.md` (f8ed5578f) lists every b140 F-id and b141 gap with a section; independent arithmetic re-run matches (n_G ≥ 100 at the stated U edge, g_max); each steer §8 value (≥ 2 of 8; 2..14 of 16; 16U ≤ 40,000,000; 20%; 10 points; 0.10/0.90) appears in v6.5 with the same value and condition, ticked by ST in a value-by-value table; L2, L3, L6 appear verbatim from b136 (18:19 EST), 0 blank owner cells; the 6 findings-backlog entries that block the study pilot (audit RP-195 / b73 §4) are placed, each with a commit; H1 byte range rule (§23a) passes a dry hash; ST PASS

**C. MG-1128** Plan stage output limit, bounded continuation and single stop code

- Scope: the aisong plan call gets its own output-token limit, separate from the role limits; one bounded continuation turn when the plan stops at the limit, with its worst-case cost reserved before the send and no resend of an uncertain request; one failure code per stop reason (today one max-token stop is logged as both provider.max_tokens and response.truncated); tests: mock A1-A4, live L1-L2 under a cap. Source: research b6 (research/paper 7c01540bd): 32 of 136 M-batch stops were single plan calls at exactly 8192 output tokens with no repair; steering 13.R2 G3. Observability (research request, rulings section 35, research/paper 336942f6a): from Round 8 aisong's result.json records the turns used and the outcome of every role loop (success included), the role on each `wire.results[]` send, a budget.tokens refusal counter, the granted max_tokens of every call, and `--plan-max-tokens`. Size M+; the observability part may be split into its own id at the specify step if the feature grows past about 3 h (cycle-time rule 7). Group G18 (Wave 4). Start: after the experiments end; never on the frozen build. Files: the aisong plan stage, its provider stop mapping and result writer, their tests. Shared files: none
- Acceptance: mock A1-A4: the plan limit is applied apart from the role limits; a plan stopped at the limit gets exactly one continuation turn whose worst-case cost is reserved before the send, a reserve shortfall refuses it before any send, and an uncertain continuation is never resent; each stop reason gives exactly one failure code; result.json carries the per-role-loop turns and outcome, the role of each wire.results[] send, the budget.tokens refusal count, each call's granted max_tokens and --plan-max-tokens; live L1-L2 run only under an owner-approved cap; the feature's spec names the tests for each

**D. MG-200** Tool count target

- Scope: Deliver at least 100 meaningful callable operations or independently parameterized registered strategies with discoverability.
- Acceptance: Count distinct tool contracts separately from strategy count; no aliases or schema inflation.

**E. RP-031** Provider experiments

- Scope: Provider experiments
- Acceptance: Only with separate owner cap and availability; otherwise analyze existing logs and mark blocked. | Added 2026-12-10 (rescope, stage 2 registered analysis and report; nothing above overwritten): rp031-report.md has no empty slot; every number traced to a released file + sha256; method-8 bytes hash unchanged; non-writer PASS

**F. MG-611** Role tool sets and tool-use prompting

- Scope: Group the 20 role profiles by kind and give each provider role the tools it needs (generation roles: propose-form generation tools; analysis roles: evaluation tools; every provider role: a draft check), run role tasks of tool-capable providers through the durable tool loop with tools on by default and switchable in the Roles panel, and rewrite role prompts so models inspect the song, propose through tools and check their draft
- Acceptance: Every provider role has an admissible set of at most 20 strict tools matching its kind; tool-capable providers run role tasks through the tool loop with per-turn budget, consent and audit; proposals stay approvable candidates; mock-only tests, no paid requests

## M29

### Source passage

`docs/lab/research-review-audit/r05-design-memo.md` lines 68-80

```
    68  durable reserve, X06 sign-off (J01) before both. It also needs a W template and an S-nolock route that sends the S
    69  request without applying locks. No r8plan row names that route; it must be checked at P03.
    70  
    71> **Option M adds** MG-1060 (reject and undo), MG-1061 (read-only RegionContext: the C arm) and MG-1062 (fair two-arm
    72> comparison registered as kit operations), all wave 3, G14. Three gaps have no row:
    73> - an independent boundary or continuity oracle for primary candidate (2). The closed scope-check list (key, range,
    74>   density, program, bar count) does not measure continuity, which is what C is meant to improve;
    75> - a fidelity field for the context given to an arm (for example a context-payload hash: empty for B, declared for C).
    76>   Without it B and C are indistinguishable to the checker;
    77> - an arm-D planner path. MG-1078 and MG-1079 are needed only if D is paid.
    78  
    79  ## 4. Pilots: paid pilot against the free A5 pilot
    80  
```

### Candidate items

**A. MG-361** Role context

- Scope: Build bounded context from durable snapshot, relevant motifs, selected bars and locks; include a curated per-role set of read, analyze and propose MCP musical tools (at most 20 strict tools) offered to Claude and local Qwen through the provider factory tool loop
- Acceptance: Exact scope, minimized payload and stable references; per-role tool set recorded and bounded; no write-to-main, shell, network, file or code tools

**B. RP-190** 400 USD study design v6.5 to an H1-lockable text

- Scope: Close v6.5 from the existing dispositions (b140 F1-F20, b141 gaps 1-5, owner literals b136 incl. L2/L3/L6 of 18:19); recompute ρ, W, U, n_G and fixture domain at N = 3 (144 dispatches) and state N = 4 (192) in Appendix Z. Fix pilot rules G2 and estimand rules G3 in the text. Place the 6 findings-backlog entries that block the study pilot. Origin/state: new (audit RP-190, superseded by RP-D; reuses the number); folds RP-D (R19-07 rubric text, 16, 28, 32; R19-21 deferred per b103) and R19-15, 19 (b84 B2); folds the audit's old RP-195 subject (6 pilot-blocking findings-backlog entries); v6.5 and its dispositions file exist (f8ed5578f); cites done RP-175 (power recheck). bound 2026-12-10 from alloc-research.md (owner 18:05 'Draft and bind tonight'); steer.md 844e3741f.
- Acceptance: Dispositions file `A/b105/part-1-v6.5-dispositions.md` (f8ed5578f) lists every b140 F-id and b141 gap with a section; independent arithmetic re-run matches (n_G ≥ 100 at the stated U edge, g_max); each steer §8 value (≥ 2 of 8; 2..14 of 16; 16U ≤ 40,000,000; 20%; 10 points; 0.10/0.90) appears in v6.5 with the same value and condition, ticked by ST in a value-by-value table; L2, L3, L6 appear verbatim from b136 (18:19 EST), 0 blank owner cells; the 6 findings-backlog entries that block the study pilot (audit RP-195 / b73 §4) are placed, each with a commit; H1 byte range rule (§23a) passes a dry hash; ST PASS

**C. MG-220** Context compression

- Scope: Summarize long compositions by motif, bar features and section anchors with exact-note retrieval.
- Acceptance: No loss of lock/reference IDs; bounded context.

**D. MG-1044** F46 KIT-03 Attempt lineage, artifact integrity and replay

- Scope: attempt lineage, artifact integrity, sanitized view, atomicity, curated collection, replay with no model call; reuses manifest/journal/index.csv. Handle F46 KIT-03; group G10 (Wave 2). Start: PRE (additive; registered-run rules in runner_checks.cpp, freeze.cpp, build_record.cpp unchanged until X06). Files: tools/evidence/kit/records. Shared files: S9. Draft predecessors: MG-1043, MG-1025
- Acceptance: R8F32-AC01..AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each

## M30

### Source passage

`docs/lab/research-review-audit/rp-202/fixture-review.md` lines 7-32

```
     7  
     8  | # | Class (steer §9) | §21 item 3 fixtures mapped (v6.5:525-538) | Evidence required | Lemma | Log (path, commit, sha256) | Sends | Integer amounts | Reviewer | Verdict | Missing piece |
     9  |---|---|---|---|---|---|---|---|---|---|---|
    10> | 1 | Competing processes | concurrent/restart (concurrent part) | two writers on one journal path; one reserve passes, the other refuses on the remaining headroom | L11, L6 | | | | | OPEN | log absent |
    11> | 2 | Cap boundaries | rounding at the boundary and one micro over; cap refusal; block start one micro short refused; V cap one micro over refused; transfer out of V refused; block start after an X draw refused | exact-boundary admit, one-micro-over refuse in pot, block and V journal | L1, L7, L8 | | | | | OPEN | log absent |
    12> | 3 | Crashes | concurrent/restart (restart part); uncertain dispatch | crash at each of the four points; request held, never resent or released | L13, L4 | | | | | OPEN | log absent |
    13> | 4 | Partial writes | partial dispatch | short write halts the lane before send | L11 | | | | | OPEN | log absent |
    14> | 5 | Disk full | none named in §21 item 3 | full disk halts the lane before send | L11 | | | | | OPEN | log absent; no fixture named in v6.5 (handoff) |
    15> | 6 | Corrupt journal | none named in §21 item 3 | partial line quarantined, lane halted until a person reconciles | L11 | | | | | OPEN | log absent; no fixture named in v6.5 (handoff) |
    16> | 7 | Killed child | none named in §21 item 3 | child killed mid-request; its requests held; lock passes only after replay | L11, L4 | | | | | OPEN | log absent; no fixture named in v6.5 (handoff) |
    17> | 8 | Price change | planted price rise stops; m17 rise halts the study, no later block | price-hash change stops before send; m17 study-level halt | L2, L11 | | | | | OPEN | log absent |
    18> | 9 | Overflow | none named in §21 item 3 | checked arithmetic overflow or negative entry halts before dispatch | L1, L11 | | | | | OPEN | log absent; no fixture named in v6.5 (handoff) |
    19> | 10 | Refusal vs 429 | 429 booked song-level provider-side, pacing waits without a send; content-refusal signal vs refusal-like text | 429 never a spend refusal, no key switch, no resend | L12 | | | | | OPEN | log absent |
    20  
    21  ## Additional §21 item 3 fixtures (not one of the ten classes)
    22  
    23  | # | Class | §21 item 3 fixtures mapped | Evidence required | Lemma | Log (path, commit, sha256) | Sends | Integer amounts | Reviewer | Verdict | Missing piece |
    24  |---|---|---|---|---|---|---|---|---|---|---|
    25> | A1 | Pricing coverage (P2) | premium on every request; planted size tier and fee; unknown usage field stops | billed <= kappa B_ue on each; unknown field stops before next dispatch | L3, L9 | | | | | OPEN | log absent |
    26> | A2 | Billed-check cadence (P4) | dispatch while a billed check is open refused; block start before the previous end check closes PASS refused; check open past T_b halts the block; a late charge keeps the check open; a report not covering t_last + L_bill cannot close PASS; a held request keeps its check open; a pause past T_pause halts | one unchecked block at most | L10 | | | | | OPEN | log absent |
    27> | A3 | Time leakage (D1, D2) | grep of serialized requests and harness rules for elapsed/remaining time or allowance = 0; planted in-flight-at-deadline request booked as deadline | not a money lemma; listed for completeness | none | | | | | OPEN | log absent |
    28> | A4 | Stop accounting | F2 timeout counted in t_a; outage counter at k = 3 | not a money lemma | none | | | | | OPEN | log absent |
    29> | A5 | Other F0b fixtures | onset boundary - 1 tick and velocity-1; reconciler input has no arm or Q field; dev pass rule (arms passing in different rounds, halted round = not PASS) | not money lemmas | none | | | | | OPEN | log absent |
    30> | A6 | ST proof | ST's written proof (numbered lemmas, §25) | `st-money-proof.md` plus a non-writer RT | all | | | | | OPEN | RT verdicts absent |
    31> 
    32> Counts: PASS 0 / FAIL 0 / OPEN 10 of 10 (additional rows: OPEN 6 of 6).
```

### Candidate items

**A. RP-084** Evidence C12-R3: Because after an uncertain failure the caller cannot know whether a remote call executed, 

- Scope: Evidence C12-R3: Because after an uncertain failure the caller cannot know whether a remote call executed, 
- Acceptance: Raise C12-R3 from 3 to >=3 verified full-text links (target 3), with >=1 direct link if any exists (currently 0 direct); otherwise record the searches that show none. Add an argument note: how the links jointly entail the reason, and the strongest counterevidence answered or conceded. Each new link: identity checked (Crossref/DataCite/arXiv), lawful open-access full text downloaded and cached under out/paper-cache with sha256 and source URL, locator read, own paraphrase, directness and counterevidence recorded; search log and screening updated; independent re-review passes; tools/integrate.py rerun.

**B. MG-1154** Untrusted musical-text and tool-output boundary

- Scope: Model text and tool output are typed allowed data only; no instruction execution or side effects; separate from MG-1080 redaction (IDEA-15, B2 band)
- Acceptance: `ai.untrusted_text_boundary`: planted instruction-bearing MGL comment, tool result and lyric field change no state and trigger no call; typed fields pass

**C. MG-372** Retry policy

- Scope: Classify failures; explicit retry for ambiguous billable request, bounded allowed retries with attempt IDs
- Acceptance: Mock timeout/429/5xx and persisted accounting tests

**D. MG-1079** F39-B Share cap, durable reserve, no resend, deadlines, truncation

- Scope: cumulative share cap vs per-attempt allowance, durable reserve, uncertain requests never resent, deadlines, truncation (album bible 4096 at :3304). Handle F39-B; group G18 (Wave 4). Start: X06. Files: src/ai/budget.cpp, key_ring.cpp, src/workspace/provider_budget.cpp, provider_pause.cpp, provider_audit.cpp. Shared files: none. Draft predecessors: MG-1078
- Acceptance: R8F39-AC02, AC03, AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each

**E. MG-341** In-flight uncertainty

- Scope: Distinguish never sent, dispatched, response incomplete and committed outcomes
- Acceptance: Restart does not auto-resend unknown billable request; user sees explicit retry choice

## M31

### Source passage

`docs/lab/research-review-audit/rc1-disclosure-register.md` lines 78-84

```
    78  | FMT | SMF format loss: overlaps resolved, velocity clamped, modal key approximated, roles inferred from program, chord map, motifs and planned energy not written (REV12:56-80). |
    79  | MEL2 | Two melody-line rules in the registry (MG-617 vs "Lead track, else highest mean pitch") (FB:334-343; REV12:448-450). |
    80  | R7F | R6-007 reads the first tempo and the first metre only (REV12C:446). |
    81> | HCPAC | The seam cadence rate counts a half cadence the same as a perfect authentic one; any section ending on V counts (REV12C:391-392, :411-412). |
    82  | TOOLS | "Tools" arm means tools were offered, not used; `tool_calls` is recorded but no registered metric reports it (REV10:136-137; FB:474-482). |
    83  | SEED7 | After X38 the claude-tools arm exists at seed 7 only (25 prompts); seed 2026 was not regenerated (DEV:205-206; FB:484-492; X8D:196). |
    84  | MODE | A declared D minor plan is realised with a raised third in the plan-to-MGL step (`viaMgl`) for A1 and A2 at P001, seed 2026 (FB:379-388; V2:36). |
```

`docs/lab/research-review-audit/rc1-disclosure-register.md` lines 118-124

```
   118  | E13 (MG-778) | 1. [K-COR] Reads the regenerated corpus, a new sample from a later build and possibly a later model snapshot; never pooled with the 2026-12-04 census (DEV:188-194; X8D:182-197).<br>2. [SEED7] claude-tools covers seed 7 only (DEV:205-206; FS:229).<br>3. [K-EXP] Corpus census known before the analysis (MAT:29).<br>4. [K-TRC] D5: the corpus comparison waited on regeneration (DEV:209).<br>5. [SCOPE] The accidental partial MG-375 run files are kept apart and not used (DEV:204).<br>6. [K-INF] Census (REV11:64). | 1. No: census with no direction; values describe the new sample only.<br>2. No: shares are reported per arm and seed.<br>3. No: nothing was tuned.<br>4. No: comparison item.<br>5. No: not in the corpus.<br>6. No. | "E13 reads the regenerated corpus (X38), a new sample from a later build; it is not the original record and is not pooled with it. The claude-tools arm covers seed 7 only. The census was known before the analysis. Files of the accidental partial MG-375 run are not used (deviation 25)." |
   119  | E14 (MG-777) | 1. [SCOPE] Scripted mock, zero transport; no real provider behaviour (REV10:109; FS:238).<br>2. [K-INF] The 10 repeats per cell are a determinism check, not trials (REV11:65).<br>3. [SCOPE] Resend definition fixed before the run (V2:22). | 1. No: scope.<br>2. No.<br>3. No: no rule change. | "E14 uses a scripted mock with zero transport; it says nothing about real provider behaviour. The ten repeats per cell are a determinism check, not trials." |
   120  | E15 (MG-779) | 1. [SCOPE] Connections shorter than the 100 ms poll may be missed; no packet capture (V2:21; REV10:110).<br>2. [SCOPE] The poll instrument changed because the frozen cmdlets took 400-940 ms per call (V2:20).<br>3. [K-TRC] D7: the C22 key reading is not ported; the stack-overflow recheck on the release build (FZ-08) (DEV:209; MAT:31).<br>4. [SCOPE] Mock arm and payload census after chore C22 (V2:49). | 1. Yes, one way only: a missed short connection can turn a true fail into a reported pass; it cannot create a false fail.<br>2. No: instrument fixed before the run.<br>3. No: the entry is held if FZ-08 is unresolved.<br>4. No: fixed before the run. | "E15 polls endpoints every 100 ms, so a connection shorter than that can be missed; there is no packet capture. A zero count therefore bounds only connections that last longer than the poll interval." |
   121> | E17 (MG-785) | 1. [KEY] Cadences are classified against the song-level notes-only key, which reads C major on empty or flat input (REV12C:56, :390, :104-105).<br>2. [KEY1] One key per song: a local cadence in another key reads as none (REV12C:391, :404).<br>3. [HCPAC] A half cadence counts the same as a perfect authentic cadence; any section ending on V counts (REV12C:391-392, :411-412).<br>4. [K-NR] Transition engine inactive; melody engine only; MG-766-off check as recorded (FS:263-264; V2:46).<br>5. [EVAL] The cadence checker is product code; the frozen reference R6-178 is not registered (REV10:80).<br>6. [K-SHR] Undefined boundaries count 0; defined-only secondary on fewer songs; grading rule V2:24 (3) (REV11:67; FS:265).<br>7. [K-TRC] D8: the per-unit record is not compared with `studio lab seam-table` (DEV:209).<br>8. [K-EXP] The seam contract changed after the boundary-aware engine started (V2:30).<br>9. [SCOPE] closing_long_note and closing_tonic are by_construction for the MG-760 arm (REV12:401, :404). | 1. Unknown: both arms share the key, so it moves the difference only if the arms differ in key clarity.<br>2. Unknown: same reason, for modulating songs.<br>3. No: regis [line cut]
   122  | E26 (MG-825) | 1. [K-INF] Check (REV11:68).<br>2. [SCOPE] The bundle holds only the entries that ran; E43 and E63 are absent (REV11:453; FS:274-275).<br>3. [SCOPE] The build is not byte-reproducible (REV11:448).<br>4. [SCOPE] Same machine; volatile fields compared descriptively only (REV10:70). | 1. No.<br>2. No: scope.<br>3. No: scope.<br>4. No: scope. | "E26's bundle holds only the entries that ran (E43 and E63 are absent). The build itself is not byte-reproducible, so the identity shown is of the content, not of a rebuild." |
   123  | E29 (MG-787) | 1. [KEY] Note-level satisfaction uses the notes-only realised key, which reads C major on empty or flat input and skips the modal tonic (REV12C:56, :120-121; FB:576-580).<br>2. [CFIT] Chord fit judges each note by its onset chord in the engine's own chord map; the 0.5 pass line is uncalibrated (REV12C:419-423, :433-434).<br>3. [K-RUN] Runner about 2.5x slower (MAT:34).<br>4. [K-COR] The recorded-plan stratum reads regenerated plans (DEV:191).<br>5. [K-SHR] k = briefs with a non-constant O curve; not testable with fewer than 5 non-zero pairs; ties counted by `mg_evidence` (V2:23, V2:52; FS:286-291).<br>6. [K-EXP] Held-out guard wording cited before the run (V2:26; REV11:69). | 1. Unknown: shared across arms; it can raise either arm's best-so-far value.<br>2. Unknown: a located repair can satisfy note-map agreement without changing heard harmony.<br>3. No: timing only.<br>4. No: not the primary stratum.<br>5. No: shrinks n or makes the entry not testable.<br>6. No. | "E29 scores satisfaction with the product's notes-only key and a chord-fit check against the engine's own chord map; the fit judges a note by its onset chord, and the 0.5 pass line is uncalibrated. The k [line cut]
   124  | E31 (MG-788) | 1. [K-NR] Primary not estimable: no command measures album links (MAT:35; FB:401-409).<br>2. [K-SHR] Arms B and C are identical by construction (MAT:35).<br>3. [K-EXP] The album loop ran 30 times on a registered brief during development; only exit codes were seen (DEV:221).<br>4. [EVAL] The detector shares the motif library (REV10:82). | 1. No: no value; p = 1 in Holm.<br>2. No: degenerate by construction.<br>3. No: nothing read.<br>4. No: no value. | "E31's primary is not estimable because no command measures cross-track motif links; it keeps p = 1 in the Holm family. Arms B and C are identical by construction." |
```

### Candidate items

**A. RP-210** T1/T2 reports

- Scope: After-T6 item 1: reports of T1 and T2 from released files. Origin/state: new; prep b4. bound 2026-12-10 from alloc-research.md (owner 18:05 'Draft and bind tonight'); steer.md 844e3741f.
- Acceptance: Every figure traced to a released file hash; labels per lane; RT PASS

**B. MG-890** sep/1 voice separation in the realised-notes cadence checker (seam deviation 3)

- Scope: The realised-notes cadence checker (src/theory/checkers_harmony.*, MG-753) marks a song `diagnostic_polyphonic` when a track overlaps itself, although theory definitions version 2 V7 defines `sep/1` voice separation for pop textures; MG-877 implements V7 only in the located voice-leading checkers. Apply `sep/1` to the cadence scope computation so a chord track separated by `sep/1` keeps the song in scope, behind the definitions version (version 1 results byte-identical), with the separation version recorded in the report. This changes a seam measure (`seam.cadence_at_boundary` reads this checker), so it needs seam deviation 3 with OWNER approval recorded before implementation, and it is on the freeze path (it merges before MG-769). MG-785's run of record (E17) waits on this feature. Research's binding conditions: sep/1 and its parameters come only from the theory v2 V7 text and the R6-004 plans; no agent or lead runs seam or analyze on MG-760 or MG-766 output before deviation 3 is recorded. Qt-free core
- Acceptance: seam deviation 3 is recorded with the owner's approval before any implementation commit; on the 24 R6-004 songs every song whose only overlap is a chord track separated by `sep/1` has its cadence scope in scope (not `diagnostic_polyphonic`), with the separation recorded in the report; the 10 monophonic songs keep their values; dev fixtures stay byte-identical; version 1 results are byte-identical; tests named here pass; `ctest --preset windows-msvc-release -R "^(core\.r6_theory_cadence_checker|core\.r6_theory_cadence_modes|core\.r6_theory_cadence_sep1|governance\.r6_seam_contract_frozen)$"` passes

## M32

### Source passage

`docs/lab/paper/assertionoutline.md` lines 344-391

```
   344  *Original:* Revision-aware edit contracts can preserve accepted composition state under conflicting proposals.
   345  
   346  ### C07-R1 (narrowed (red team RP-144); 4 verified; OK)
   347> Because a commit-time check against the revision a proposal was based on refuses proposals prepared before an intervening commit (the counted support is database concurrency control, and the one music-editor study refuses constructed fingerprint mismatches, not observed concurrent staleness), it detects staleness only for what it compares: the shipped check compares the whole branch head, so it also refuses a part written against a since-changed harmony on the same branch, but it refuses valid disjoint proposals too (rate unmeasured), and semantic dependencies across units are not checked when draft branches are merged (a check over declared dependencies, such as a part against the harmony it was written for, is the finer alternative; in program merges textual checks miss semantic conflicts, Sousa et al. 2018). Every edit, manual ones included, passes this one compare-and-commit check, so an agent proposal prepared against a head that a human commit has since moved is refused; agents cannot commit to main and work on draft branches, whose promotion to a moved branch uses a three-way merge whose conflict behaviour under interleaved editing is untested. The guarantee is therefore des [line cut]
   348> *Original:* Because revision checks detect stale edits.
   349> - E1: [Kung1981on] Sec 1 p.215; Sec 3.1 p.218 (validation conditions 1-3); Sec 3.3 p.220 (repeated validation failure, starvation): Transactions write to local copies and must pass a validation phase at commit that checks that no earlier-committed transaction wrote what this transaction read; if validation fails the transaction is backed up and restarted. (indirect)
   350> - E2: [Berenson1995a] Sec 4.1 (phenomenon P4, history H4), TR p.6 (PDF p.7); Sec 4.2 (First-committer-wins), TR p.7 (PDF p.8): Defines the lost-update anomaly, where a transaction overwrites an item updated by another since it was read, and shows that first-committer-wins under Snapshot Isolation aborts the later writer and so prevents lost updates. (indirect)
   351> - E3: [Gray1981the] Section 'Time-domain addressing: one solution', TR p.8 (PDF p.10): In Reed's version-oriented scheme each write starts a new version interval, and a transaction whose time does not exceed the latest version's start is aborted as an attempt to rewrite history. (indirect)
   352> - E4: [Gao2026seraedit] R1 manuscript Sec 2.1 (canonical SHA-256 source fingerprint), Sec 2.2 (source binding precedes cloning), Sec 3 (stale fingerprint rejects and rolls back the whole patch), Sec 3.2 (nine constructed-error families incl. stale fingerprint; all 180 invalid patches rejected after one detector fix): Each music-edit proposal is bound to a SHA-256 fingerprint of the score state it was made against, and a fingerprint mismatch is refused before any change is applied. In the constructed-fault study all 180 invalid patches (nine families on 20 sources, including the stale-fingerprint family, so 20/20 stale cases) were rejected after one detector fix. (direct)
   353> - not counted: doi:10.1145/568513.568515 (review: partial; Not changed by bf51c2f3; restated so the R1 partial verdict is explicit next to the R3 decision below.)
   354> *Argument:* Kung and Robinson, and Berenson et al. establish that commit-time validation against the state a transaction read detects writes invalidated by intervening commits, but Berenson et al. also show that a write-write check admits write skew, so detection is only as fine as what is compared; Gray adds version-based addressing. SeraEdit shows the check firing in an LLM music editor (20/20), but on constructed fingerprint mismatches, and X4's 80/80 stale refusals are whole older scores, so no music system has been observed detecting real concurrent staleness. Coarse checks catch more and refuse more: whole-file validation refused Pinckard's semantic counterexample that finer read-set checks admitted, but added 30 refusals of 144 disjoint second writes, and write-write checks also abort serializable histories (Gomez Ferro and Yabandeh); the MidiGenesis whole-branch-head check sits at that coarse end. Conceded: its false-refusal rate on disjoint proposals is unmeasured, semantic interference without a textual conflict (33 of 99 curated units, de Jesus et al.) can pass its item-level draft-branch merge, and SeraEdit's pipeline wrongly refused 34/110 tasks.
   355  
   356  ### C07-R2 (conceded to a design property (red team RP-144); absorbs former R4; 5 verified; OK)
   357  Because atomic commit, as designed, applies all of a proposal or none of it, a refused or failed proposal is never written to the committed store and previously accepted state stays unchanged (former R4, now a corollary). This is a design property: MidiGenesis implements it in memory and on a SQLite-backed save path that no paper experiment has crash-tested, storage studies find such update protocols commonly broken in mature systems, so crash-time atomicity is not claimed, and effects outside the store are not covered. The evidence is thin: one counted link is direct (an LLM music editor, in memory), and the other four are database background from outside music.
   366  *No direct study found after:* Crash-time sub-question only (R2 keeps its direct in-memory link, SeraEdit): 6 queries over OpenAlex, Crossref and web search on 2026-12-03 (search-log-C07.jsonl, notes C07-R2 RP-063) found no study of partial-change avoidance under crashes in music or LLM music software; only forum bug reports and general file-system work.
   367  
   368  ### C07-R3 (narrowed (red team RP-144); 3 verified; OK)
   369> Because locks enforced by the workspace at commit time refuse any proposal from an agent actor (in-app roles and MCP) that changes a locked unit as the check defines it, whether or not the model honours them, locked material stays as accepted at that grain (for a locked section the commit compares the section record, not the notes in its bars; those notes are protected only by MGL region operations, which refuse edits overlapping a locked section, or by a region lock, so an envelope-level proposal that changes them is accepted). Only the person may change locks, and the person is identified by host, not authenticated: the command line and GUI always act as the person, so a script or model driving the command line can clear a lock and change the unit in one lock_change commit recorded as the person's (a fix is planned after the pin). The grain of the lock (section, track, bar region, note or chord) sets how many valid proposals are also refused, that false-refusal rate is unmeasured, and no evaluation of user-set locks in music software was found in the logged search (RP-064): the counted support is by analogy from database and groupware concurrency control, and no counted study tes [line cut]
   370> *Original:* Because track locks constrain edits.
   371> - E1: [Gray1976granularity] pp.365-367 (lockable units, Fig. 1 lock hierarchy, share/exclusive semantics): Locks can be set on nodes of a hierarchy (file over records) and implicitly cover all descendants; share mode allows reading but no modification by anyone, exclusive mode bars other transactions. (indirect)
   372> - E2: [Greenberg1994real] Section 'Groupware and Locking' (grain size; SASSE example): In groupware, lock grain size determines how much of the shared display one lock manages; coarse locks are denied more often and limit close collaboration, and a selection lock in SASSE blocked overlapping selections users wanted. (indirect)
   373> - E3: [Ellis1989concurrency] Sec 2.2 'Locking': Locking data before modification is a basic groupware concurrency control; its problems are lock overhead, choosing the granularity, and deciding when to acquire and release. (indirect)
   374> - not counted: doi:10.1145/568513.568515 (review: partial; Rewritten finding and entailment are accurate: 'configured in advance by the archivist' slightly overstates the text ('The archivist may decide these details'),)
   375> - not counted: doi:10.1016/j.softx.2026.103158 (review: partial; Record label reset to 'direct' (domain) with a partial directness_scope, as round 4 asked; verdict stays partial (per-patch declared scope, not a lock against o)
   376> *Argument:* Gray et al. formalise hierarchical lock units and modes, and Ellis and Gibbs and Greenberg and Marwood show that lock grain sets the trade between protection and concurrent editing, with coarse or blocking locks making groupware serial and unresponsive; these are concurrency locks, so the support is by analogy. The only music editor found with enforced edit restrictions, MOODS (2002), used role and symbol-type permission profiles rather than unit locks, and its authors found music lock units hard to define; SeraEdit's per-patch protected scope (20/20 constructed edits refused) is partial, and no counted music study tests locks. Locks held only in a model's context decay (Governance Decay: 0% to 30% violation after compaction); MidiGenesis states locks to the model but enforces them at commit whether or not the model honours them (for a locked section only its record; its notes through MGL operations or a region lock), and X4 shows the refusal path fires (80/80) but not its cost. Conceded: coarser units refuse more valid work (by analogy, 30 extra refusals of 144 in Pinckard), false refusals under MidiGenesis locks are untested, and no music study evaluates user-set unit [line cut]
   377> *No direct study found after:* Whole reason (no counted music link; MOODS role and symbol-type permission profiles and SeraEdit per-patch scopes are partial). Queries (search-log-C07.jsonl): OpenAlex 2026-12-03 (notes C07-R3 RP-064): 'track lock music editor'; 'locking parts collaborative music composition'; 'protected regions human-AI music co-creation'; 'user control lock generative music interface'. Reviewer queries (review-round3-C07; source not recorded per query, the review calls the trail OpenAlex-only): 'AI music generation interface preserve user edits regenerate selected region'; 'inpainting symbolic music user constraints fixed tracks interface study'. No-direct trail completion 2026-12-03: Crossref 'lock tracks user constraints symbolic music generation editing interface', 'music score editor locking concurrent editing permissions', 'novice AI music co-creation steering tools user control agency'; arXiv API 'all:music AND all:lock AND (all:track OR all:generation)', 'all:music AND (all:inpainting OR all:infilling) AND all:preserve AND all:user', 'all:LLM AND all:music AND all:editing AND (all:constraint OR all:locked)'; Europe PMC '(music OR musical) AND (composition OR [line cut]
   378> 
   379> ### C07-R4 (new reason (replaces former R4, merged into R2 per red team RP-144); adapted from lit/C01.json displaced_reasons C01-R4 proposed_wording; 4 verified; OK)
   380> Because an accepted edit that is typed and region-scoped (bars of one track) or checked against a declared scope changes only its target and leaves the rest of the accepted score in place, whereas model-written rewrites leaked changes into some non-target material in two music studies (17 of 105 full rewrites in SeraEdit; 157 of 9,043 compared non-target bars in an ABC-editing study); in MidiGenesis this holds by construction only for MGL region operations: workspace edits are whole-score replacements, so at commit material outside a target is protected only where it is locked (tracks, notes, chords, section records, bar-range regions), and locality does not make the new span fit the piece. At the plan level each MGL track-section cell draws from its own random substream keyed by the track and section names, so an edit to one cell should leave the other cells' streams unchanged; this is untested, renaming a track or section changes its stream and so its notes, and cells receive their section's start bar, so inserting bars earlier may change later cells.
   381> *Original:* Because localized edits preserve unaffected material.
   382> - E1: [Gao2026seraedit] R1 manuscript Sec 2.2 (each patch declares a target scope, a protected scope and exclusions); Sec 3 (protected content compared event-by-event; a protected-scope difference rolls back the whole patch); Sec 3.1 table (scores with leakage: Full Rewrite 17/105, Patch Only 18/92, Sera Full 0/73): On 110 executable development tasks with one DeepSeek alias, full-document rewriting leaked changes into non-target material in 17 of 105 produced scores and structured patches without the validation pipeline in 18 of 92; with declared and protected scopes checked at commit, 0 of 73 produced scores had a measured non-target change, at the cost of 34/110 erroneous refusals. The 0/73 is among produced scores: by design a protected-scope difference rolls back the whole patch, and Sera Full produced 32 fewer scores than full rewriting (73 vs 105); refusals are not broken down by cause. (direct)
   383> - E2: [Fernandes2026from] Abstract (PDF p.1); Sec 4.1 and Table 1 (PDF pp.8-9): An instruction LLM edited persistent ABC scores under per-operation preserve requirements; after LoRA adaptation, inpainting kept 8,886 of 9,043 compared non-target bars (157 changed) and modified 1,168 of 1,230 target bars. (direct)
   384> - E3: [Malandro2023composers] Sec 1 (PDF p.1); Sec 6 and Table 1 (PDF pp.5-6); Sec 7 and Table 2 (PDF p.6) (arXiv v2 PDF): A T5-style model rewrites arbitrary deleted track-measures inside a slice of a MIDI file while all other track-measures stay as context; it beat MMM on 16 of 18 objective infilling comparisons (Wilcoxon, p<0.01). In a 25-listener ranking test its infills were preferred over MMM (p<0.05), but real music was preferred over both. (indirect)
   385> - E4: [Hadjeres2017deepbach] Sec 1 (PDF p.2, 'positional, unary user-defined constraints'); Sec 4.1 'Interactive composition' (PDF p.7); Sec 5 (PDF p.7): Because sampling is not left-to-right, DeepBach enforces user-fixed notes, rhythms, parts or cadences and lets a user regenerate any rectangular region (a chord, bar or part) in a score editor. (indirect)
   386> - not counted: arxiv:2611.29283 (no recorded PDF source/hash; review: none; )
   387> - not counted: arxiv:2604.15597 (no recorded PDF source/hash; review: none; )
   388> - not counted: doi:10.5281/zenodo.14877367 (no recorded PDF source/hash; review: none; )
   389> *Argument:* DeepBach and Composer's Assistant show region-scoped regeneration inside score and DAW editors, which keeps unselected material as fixed context by construction. Two music studies measure why this has to be enforced rather than left to the model: SeraEdit found non-target changes in 17 of 105 full rewrites and 18 of 92 unchecked patches but 0 of 73 scope-checked outputs (among produced scores; out-of-scope patches are rolled back by design), and an LLM editing ABC scores changed 157 of 9,043 non-target bars even after fine-tuning. Together they entail that typed, scope-limited edits keep accepted material outside the target unchanged, which is how MidiGenesis's MGL region operations work. Conceded: scope checking cost SeraEdit 34/110 erroneous refusals, the MidiGenesis commit checks scope only for locked units, and locality is not fit (context-limited infills scored 2.75-3.12 on structureness against 3.62 for real music, Tan et al.).
   390> 
   391> Counterargument: Strongest (red team RP-144): revision checks see only what they compare, and in music the important dependencies cross units (a part against a changed harmony), so a proposal can pass every check and still be stale in meaning, while a coarse check refuses valid disjoint work (Pinckard 2026: 30 extra refusals of 144 at whole-file grain; Gomez Ferro and Yabandeh 2012: write-write checks are both insufficient and over-restrictive). Answer: the shipped MidiGenesis check is coarse (whole branch head), so same-branch cross-unit staleness is refused, as whole-file validation refused Pinckard's semantic counterexample; the price, refused disjoint proposals, is unmeasured and conceded, and item-level draft-branch merges can admit semantic interference (de Jesus et al. 2023: 33 of 99 curated units). Also: conservatism alone preserves state, so completion is the test: SeraEdit wrongly refused 34/110 executable tasks against 5/110 for full rewriting and produced 73 vs 105 scores (strict-success difference -8.18 points, 95% CI -21.10 to 5.50, not established); optimistic schemes degrade under contention but did best at low, interactive load (Agrawal et al. 1987); merging (OT, C [line cut]
```
[passage cut at 40 lines]

### Candidate items

**A. MG-567** Archive portability test

- Scope: Move workspace archive to clean path/machine without credentials
- Acceptance: Score/history/tasks restore; no raw secret or DPAPI dependency for song

**B. MG-364** Dependency invalidation

- Scope: Invalidate tasks and proposals when required upstream harmony/motif/lock changes
- Acceptance: Affected scope only; unrelated work retained and stale tasks labeled

**C. MG-774** E07 MIDI roundtrip with two comparison methods

- Scope: Run E07 through the studio CLI (R6-061): export, re-import (SMF only: main has no MusicXML reader, so the MusicXML note F1 secondary was dropped before the freeze; record that pre-freeze deviation in docs/lab/engineering/rounds/round6/results/E-07/deviations.md citing RP-169 U1; no reader is added in Round 6), compare notes, tempo and metre maps with two in-house comparison methods; as secondary checks (the former E66), compile, decompile, compile (R6-009) and export with re-import of the accepted recorded plans read through the R6-220 loader, on the evidence build that includes the lossless decompile fix R6-224. A third-party reader arm is an optional extension (not part of pass; needs a separate owner decision for the download)
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e07)"` passes; done when the registered analysis of E07 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**D. MG-1059** F14-a Scoped regeneration: locks, crossing notes, stale revision, determinism

- Scope: lock outside scope, crossing note, stale revision refusal, determinism; fixes the edit.cpp:144 hidden replacement through `resolveStoredStrategy`. Handle F14-a; group G14 (Wave 3). Start: PRE. Files: src/generators/edit.cpp, edit.h, tests/core_standalone/regen_scope_check.cpp. Shared files: S13, S14, S19. Draft predecessors: MG-1010, MG-1030, MG-1038, MG-1054, MG-1068. Later-id ordering (kept out of the Dependency line): MG-1068
- Acceptance: R8F14-AC01, AC02, AC03, AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each

**E. MG-655** Note-level section locks and declared scope

- Scope: Section locks protect notes on every path (whole-score commits, agent proposals, selective merges); commits declare their scope and are refused when notes outside it change; dropped clashing notes are reported. Lock enforcement lives in src/workspace/service.cpp (commit path) and src/workspace/selective_merge.cpp (merge path), both over the lock types in include/midigenesis/core/region_locks.h; scope checking goes into the new file src/workspace/scope_check.cpp called from both
- Acceptance: A whole-score commit changing a locked section's notes is refused; out-of-scope changes refused; tests pass; `ctest --preset windows-msvc-release -R "^(core\.r6_section_lock_notes|core\.r6_declared_scope)"` passes

**F. MG-775** E06 X4b edit-contract experiment

- Scope: Run E06: adjacent (lock-touching) proposals from several principals as the primary population (false refusals of proposals that change no locked note), disjoint proposals as a check (any false refusal fails it) and overlapping proposals; count false refusals and lost accepted changes
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e06)"` passes; done when the registered analysis of E06 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**G. MG-648** Package export fidelity report

- Scope: Every export lists what it dropped (tempo changes, key changes, within-chord duration differences, duplicate pitches, same-pitch overlaps) in a sidecar report and the UI; structure check runs on bundles
- Acceptance: Planted drop cases each appear in the report; no export silently drops; `ctest --preset windows-msvc-release -R "^(core\.r6_export_drop_report|cli\.r6_export_report)"` passes

**H. MG-690** Branch, promote, merge, restore and history commands

- Scope: `studio branch list|create|switch|promote|merge|diff`, `studio revision restore|show`, `studio history list|search`: promotion needs `--branch <name> --promote` named explicitly (person action, as in the studio); merge reports conflicts as JSON and commits nothing while any is unresolved; restore creates a new revision, never overwrites; all calls go through the service path R6-025 adds for midigenesis_ws and MCP, so the studio family adds no second promotion implementation
- Acceptance: Promote, merge and restore from the studio family give the same revisions as the R6-025 commands and the studio path on fixtures; stale bases exit 7; merge with conflicts leaves the target branch unchanged; tests named here pass; `ctest --preset windows-msvc-release -R "^(core\.r6_studio_branch|cli\.r6_studio_branch)"` passes

**I. MG-779** E15 canary egress test

- Scope: Run E15 through the studio CLI (R6-061): offline runs with canaries, and mock-provider runs on the in-process deterministic mock (R6-032), since the studio CLI is Qt- and network-free and cannot reach a loopback server. Primary: absence of any endpoint, checked out of process and without administrator rights: the runner polls `Get-NetTCPConnection -OwningProcess <pid>` (and UDP endpoints with `Get-NetUDPEndpoint`) for every studio CLI process at a fixed interval and records every endpoint, loopback included; the in-process network counters (MG-292) are a secondary check. Polling can miss very short-lived connections; the interval and this limit are stated in the result. An OS packet capture arm is an optional extension (not part of pass; needs a separate owner decision)
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e15)"` passes; done when the registered analysis of E15 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**J. MG-773** E08 kill-and-recover over real histories

- Scope: Run E08: kill the workspace process at random points during scripted histories and recover
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e08)"` passes; done when the registered analysis of E08 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**K. MG-349** Restore verification

- Scope: Verify integrity, hashes, schema and referenced blobs before opening backup
- Acceptance: Restore into new workspace; corrupt backup rejected, original unchanged

**L. MG-660** Tool-result redaction and loopback-bind check

- Scope: Apply redaction and the turn cap to tool-result text; warn when a local model server listens on a non-loopback address, and make src/ai/consent_policy.cpp check the resolved bind address instead of trusting the profile kind (claims-code item 9, RP-168); audit allowlisted and user-added hosts for relay endpoints
- Acceptance: Planted secrets in tool results are redacted; non-loopback bind raises a warning; `ctest --preset windows-msvc-release -R "^(core\.r6_tool_result_redaction|core\.r6_loopback_bind_check)"` passes

**M. RP-084** Evidence C12-R3: Because after an uncertain failure the caller cannot know whether a remote call executed, 

- Scope: Evidence C12-R3: Because after an uncertain failure the caller cannot know whether a remote call executed, 
- Acceptance: Raise C12-R3 from 3 to >=3 verified full-text links (target 3), with >=1 direct link if any exists (currently 0 direct); otherwise record the searches that show none. Add an argument note: how the links jointly entail the reason, and the strongest counterevidence answered or conceded. Each new link: identity checked (Crossref/DataCite/arXiv), lawful open-access full text downloaded and cached under out/paper-cache with sha256 and source URL, locator read, own paraphrase, directness and counterevidence recorded; search log and screening updated; independent re-review passes; tools/integrate.py rerun.

**N. MG-967** Convert the workspace oracles and checks (schema, SQLite, fault, envelope, reconcile, ws CLI, timeline, baseline tool)

- Scope: tests/scripts/test_workspace_schema.py, test_workspace_sqlite_oracle.py, test_workspace_fault_oracle.py, test_workspace_envelope.py, test_reconcile_no_side_effects.py, ws_cli_check.py, timeline_readonly_check.py and test_baseline_tool.py (1,385 lines). The SQLite and fault oracles read the database with a test-only reader and hand-written queries, never src/workspace code. Converts the Python harnesses to C++ test programs or cmake -P scripts following the existing tests/ conventions, and deletes each old Python harness in the same change that adds its replacement with the proof (never earlier). Lead rule T4 (2026-12-07): a harness that runs a retained Python script as a subprocess (argv in, files and exit code out) converts and calls the script as a subprocess; only tests that import retained Python in-process stay Python (the studio client wrappers, theory_reference's own test, citations.py's test and the stats parity oracle tests until `governance.r6_stats_parity` covers every method); moved logic also gets new C++ tests. The Python fixture analyses run by the runner and orchestrator tests stay Python fixtures
- Acceptance: the converted tests keep their names and verdicts; acceptance is research's equivalence-checklist.md section 6: T1 every converted test declares its include and link allow-list in its CMake entry, `governance.r7_test_oracle_allowlist` checks it, and expected values come only from hand-written constants, sha256-pinned fixtures or an independent reference outside the product, never a round trip through the code under test (an oracle test such as the workspace SQLite and fault oracles, the piano-roll oracles or the journey oracles uses a separate test-only implementation, as theory_reference does); T2 the same CTest name, labels, RUN_SERIAL, timeout, working directory, honesty (skip) reason and pass condition, so governance and gate regexes are unchanged (the `ctest -N` list diff shows no name removed), a one-to-one assertion map per file in the spec with never fewer assertions, the same planted cases, a mutation run in which old and new both fail (log names each case and both verdicts, compared mechanically) and pinned fixture JSONs byte-unchanged; old and new verdicts are identical on the same inputs; inputs D, S and P only, never registered mode, out/r6-holdout or its backup; the subject of each converted file is named in the spec; tests named here pass; `ctest --preset windows-msvc-release -R "^(governance\.workspace_schema_oracle|governance\.workspace_sqlite_oracle|governance\.workspace_fault_oracle|governance\.workspace_envelope_oracle|governance\.reconcile_no_side_effects|workspace\.ws_cli_process|core\.timeline_readonly)$"` passes

## M33

### Source passage

`docs/lab/research-review-audit/r8-oracle-coverage-ruling.md` lines 1-40

```
     1> # Round 8 stats oracle coverage ruling (MG-1047..1050)
     2> 
     3> Date: 2026-12-09 (EST). Author: research lead (doc-only agent). Asked by the owner through the PM.
     4> Scope: the 9 MG-721 methods the oracle leaves out, the 400 USD study's methods, and four lead defaults.
     5> Inputs read: branch `round8/mg-1047-1050-oracles` at dc8bffd3e (specs 1047-1050), the freeze 3190b5597, origin/main
     6> 74acb434b, `scripts/experiments/multiplicity_registry.json` at 3190b5597, the paper, and the study400 design (rev c) and
     7> protocol (rev g). Nothing was built or run. Status: written under a 20-minute wrap-up. Items not checked are marked so.
     8> 
     9> ## 1. What the oracle covers at dc8bffd3e
    10> 
    11> - MG-1047 (FR-003): `wilcoxon_signed_rank_exact` (zero rules `wilcox` and `pratt`), `sign_test`, `hodges_lehmann`
    12>   (point estimate only), `wilson_ci`, `clopper_pearson_ci`, `rule_of_three`, `exact_binomial`, `exact_mcnemar`,
    13>   `fisher_exact`.
    14> - MG-1048: `holm`, `bh_fdr`, `percentile_bootstrap_ci`, `cluster_bootstrap_ci`. 13 methods in all.
    15> - Not in the oracle (MG-1048 spec.md:113-114, FR-009): `cluster_mean_t`, `cohen_kappa`, `icc_oneway`, `kendall_tau_b`,
    16>   `mann_whitney_auc`, `permutation_test`, `spearman`, `tost`; BCa (spec.md:37: "no committed case").
    17> - Existing check for all 9: only `governance.r6_stats_parity` (C++ port vs `scripts/experiments/stats.py`, with the
    18>   MG-721 reference cases in `tests/r6/stats/reference/*.json`, listed in `validated_methods.json`). The C++ port was
    19>   translated line by line from stats.py (MG-1047 Background), so this check is not independent. BCa (`bca_ci`) has a
    20>   stats.py entry but no MG-721 reference case.
    21> 
    22> ## 2. Per-method table
    23> 
    24> Registry = `scripts/experiments/multiplicity_registry.json` at 3190b5597 (unchanged in method lists at origin/main as
    25> far as checked; line numbers given where seen). RC1 = registered for the exploratory RC1 runs. E43 and E63 are
    26> `not_run holdout_sealed`, so their uses are future. "Moves a claim" means the method's number is in the entry's
    27> `support_rule`.
    28> 
    29> | Method | Registered uses | Reported number depends on it? | Independent check today | Recommendation |
    30> |---|---|---|---|---|
    31> | `cluster_mean_t` | E04 (registry:58), E32 (:268), E50: primary one-sided raw p into Holm (support `holm_p < 0.05`); analyses `e04/analysis.py:14`, `e32/analysis.py:19`, `e50/analysis.py:15`. E42 fallback (:339, check). All RC1. | Yes. It is the primary p of three contrast entries and the E42 check fallback. | Python parity only. | **Oracle now** (Round 8). It decides three primaries. A Welch-free one-sample t on cluster means with a cited t CDF is small. |
    32> | `spearman` | E03 primary (support `median_rho > 0.9`, every parameter). E43 primary (per-song signed rho; future, sealed). E44 census, E64 check secondary. Paper: X3 monotonicity (manuscript.md:598, technical-report.md:675, 899). | Yes. E03's support rule reads rho directly. | Python parity only. | **Oracle now**. Primary in an RC1 entry and in the paper. Tie handling (average ranks) needs a tie golden. |
    33> | `mann_whitney_auc` | E59 primary (support `composite_auc > 0.75`; also its fallback, :514, :521). Secondary in E02 (:23), E04 (:61), E32 (:273), E43 (:360). | Yes for E59. Secondary elsewhere. | Python parity only. | **Oracle now**. E59's claim reads the AUC. Needs a ties golden (AUC counts ties as 1/2). |
    34> | `icc_oneway` | E09 check (registry:133; support `composite_icc >= 0.5`). Study400 protocol section 15 (rev14...:738): ICC for the replicate block, reported, not tested. | Yes for E09's check. Descriptive in study400. | Python parity only. | **Oracle now** for E09. Include the unbalanced n0 case (stats.py uses n0 for unbalanced clusters, README:154). |
    35> | `cohen_kappa` | E51 (:455, check) and E52 (:472, contrast), both RC1. In E51 it is the statistic inside the cluster bootstrap (`e51.cpp:549`); in E52 `e52.cpp:196`. Neither support rule reads kappa (E51 precision/recall lower bounds; E52 notes-only accuracy). | Reported as a secondary. No claim moves on it. | Python parity only. The bootstrap around it is covered by `cluster_bootstrap_ci`. | **Oracle before its first registered use as a primary or check.** Low cost; may be added with the E51/E52 switch after the run window. |
    36> | `tost` | E02 (:22), E17, E31 secondary off-target rows; E63 (:205, future, sealed). Paper uses "equivalence" only to say a null is never equivalence (manuscript.md:1332). | Secondary rows only. No support rule reads a TOST outcome. | Python parity plus `governance.r6_stats_tost`. Not independent. | **Oracle before its first registered use as a primary**, and before E63 runs. Note TOST has variants (`tost_proportions`, `tost_paired_proportions`, `tost_correlation`, README:165-166); each needs its own goldens. |
    37> | `permutation_test` | E03, E43, E59 secondaries (:42, :361, :520); E39 census (:321). Paper: permutation null 0.66-0.74 (manuscript.md:679, 1039; X-series harness, not the MG-721 method, not checked). | Secondary only. | Python parity only. | **Oracle before first registered primary use.** Exact enumeration for small n plus a Monte Carlo mode like MG-1048's bootstrap if added. |
    38> | `kendall_tau_b` | E11 only (`e11.cpp:407`, `e.methods`); E11 is census, support `none`, not in any family. Paper: Kendall tau 0.42 (manuscript.md:681, technical-report.md:676, 1066) is X7 evidence; whether it calls the MG-721 method is not checked. | No claim moves on it. | Python parity only. | **No oracle.** Reason: census-only use, never moves a claim. Revisit if a later entry registers it in a family. |
    39> | BCa (`bca_ci`) | No RC1 use: E39 says "bca is not used" (`e39.cpp:88-90`); README:155 calls it a sensitivity figure. Study400: second estimate (mean E) with BCa, percentile fallback below 20 non-zero differences (design 1.2 item 2, :95-101, :684-690; protocol :295-296, :445-449). | Not in RC1. Yes in the 400 USD study (second estimate). | None independent; no MG-721 case. | **Oracle before its first registered use** (study400 P06), together with the fallback rule and goldens at 19 and 20 non-zero differences. |
    40> 
```
[passage cut at 40 lines]

### Candidate items

**A. MG-1048** F33-b Stats oracle adjustments, bootstrap and parity

- Scope: adjustments, bootstrap (index export format from F46), parity; r6_stats_parity rebind. Handle F33-b; group G11 (Wave 2). Start: PRE. Files: stats oracle goldens, tests/governance/CMakeLists.txt (rebind). Shared files: S11, S18. Draft predecessors: MG-1047, MG-1042
- Acceptance: R8F33-AC04, AC05, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each

**B. RP-190** 400 USD study design v6.5 to an H1-lockable text

- Scope: Close v6.5 from the existing dispositions (b140 F1-F20, b141 gaps 1-5, owner literals b136 incl. L2/L3/L6 of 18:19); recompute ρ, W, U, n_G and fixture domain at N = 3 (144 dispatches) and state N = 4 (192) in Appendix Z. Fix pilot rules G2 and estimand rules G3 in the text. Place the 6 findings-backlog entries that block the study pilot. Origin/state: new (audit RP-190, superseded by RP-D; reuses the number); folds RP-D (R19-07 rubric text, 16, 28, 32; R19-21 deferred per b103) and R19-15, 19 (b84 B2); folds the audit's old RP-195 subject (6 pilot-blocking findings-backlog entries); v6.5 and its dispositions file exist (f8ed5578f); cites done RP-175 (power recheck). bound 2026-12-10 from alloc-research.md (owner 18:05 'Draft and bind tonight'); steer.md 844e3741f.
- Acceptance: Dispositions file `A/b105/part-1-v6.5-dispositions.md` (f8ed5578f) lists every b140 F-id and b141 gap with a section; independent arithmetic re-run matches (n_G ≥ 100 at the stated U edge, g_max); each steer §8 value (≥ 2 of 8; 2..14 of 16; 16U ≤ 40,000,000; 20%; 10 points; 0.10/0.90) appears in v6.5 with the same value and condition, ticked by ST in a value-by-value table; L2, L3, L6 appear verbatim from b136 (18:19 EST), 0 blank owner cells; the 6 findings-backlog entries that block the study pilot (audit RP-195 / b73 §4) are placed, each with a commit; H1 byte range rule (§23a) passes a dry hash; ST PASS

**C. MG-909** Shared experiment helpers in run_experiment.py: write, S, paired_test, one_sample_test and proportion_test over `studio stats`

- Scope: Adds the shared helpers the migrated scripts import (no new Python file, owner few-files rule): `write(ctx, name, obj)`, `S(ctx, *command, **options)` returning the result or None, and `paired_test`, `one_sample_test` and `proportion_test` that call `studio stats paired` and `studio stats proportion` and print the method choice (Wilcoxon or sign fallback) in the result. They replace the duplicated clean, write, mde_at and one_sided copies once each wave migrates; until then the old copies stay. Adds the recording step to the run_experiment.py Context (row O10): every studio call of an entry writes its result to a file in the run folder and lists it in the run manifest with path, sha256, argv and exit code; the step moves into `mg_evidence run` with MG-951
- Acceptance: on the planted stats fixtures the helpers return exactly what the old one_sided, shift, mde_at and tost_row copies return (field by field, canonical JSON); `S` returns None on a non-zero exit; the helpers add no stats implementation in Python; the recording step (row O10) on D/S mock or dry runs only: the same studio calls as today's in-process path (argv, order and count per unit), each recorded file byte-identical to what ctx.studio hands the analysis today, each listed in the run manifest with path, sha256, argv and exit code, the analysis reads only listed files whose hashes match, and an unlisted file, a hash mismatch, a file from another run id, a missing file and an extra or reordered call give the same technical-failure record; section 5.5: fixtures only from D, S and P inputs or I intermediates, and the analysis refuses recorded files without a manifest of the same run; tests named here pass; `ctest --preset windows-msvc-release -R "^(research\.r7_helpers|research\.r7_recording_step)$"` passes

**D. MG-1129** Newcombe paired interval: method-8 label and a true method-10 function

- Scope: (1) `paired_risk_difference` (scripts/experiments/stats.py:558-578) and its C++ port (src/analysis/experiment_stats_proportion.cpp:220-242) stay numerically unchanged and are relabelled method 8 (plain phi) in the docstring, the name or alias and the outputs that name the method; (2) a separate method 10 function in Python and C++ with the continuity-corrected phi numerator max(eh - fg - n/2, 0) when eh > fg (and the symmetric case); (3) golden tests in both languages: (20,12,2,16) at 95% gives 0.0562 to 0.3292, goldens for (35,14,0,1), (1,98,0,1) and (27,0,0,27), margin zero for (54,0,0,0) and (0,30,0,0), negative phi for (2,97,1,0); (4) tests/r6/stats/test_effects.py:122-133, which encodes the same plain formula, is fixed so it catches a method 8/10 mix-up; (5) Python/C++ parity of the new function in governance.r6_stats_parity. (6) the Round 8 stats oracle: tests/oracles/stats_methods/proportion.cpp:145-176 `newcombePairedScore` computes plain phi under the method-10 label and its goldens (contract/goldens/newcombe_paired_score.json) are plain-phi values; it computes the continuity-corrected phi for method 10 and its goldens are replaced by research's section 36 set, so the oracle is independent of the product formula; (7) callers that inherit the label, `tost_paired_proportions` (scripts/experiments/stats.py:784-790) and the paired form of `studio stats proportion` (studio_stats.cpp:344), are labelled method 8 or routed to the new method-10 function behind a defaults-identity proof; (8) scripts/experiments/README.md:153 wording fixed. Constraints: no frozen binary, registered script or RC1 result changes; a post-run sweep item. Research's USD 400 study oracle row is blocked until item 6 lands, so this id is in the first batch after research's T6 verdict. Source: research rulings section 36 (research/paper ae0957488 and its update), checked against Newcombe 1998 p. 2639 and Table III. Size M. Group G19 (Wave 4). Start: after the experiments end. Files: scripts/experiments/stats.py, src/analysis/experiment_stats_proportion.cpp and its header, tests/r6/stats/test_effects.py, tests/oracles/stats_methods/proportion.cpp and its goldens, studio_stats.cpp, scripts/experiments/README.md, the parity registration. Shared files: none
- Acceptance: method 8 outputs are unchanged apart from the method label; method 10 matches the goldens above in Python and C++ (0.0562 to 0.3292 for (20,12,2,16) at 95%); the margin-zero and negative-phi cases pass; the fixed test_effects.py fails on a planted method 8/10 swap; the stats oracle's newcombePairedScore reproduces research's section 36 goldens with continuity-corrected phi; tost_paired_proportions and the paired studio stats proportion carry the right method label or route, with defaults identity; README.md:153 corrected; governance.r6_stats_parity covers the new function; no frozen binary, registered script or RC1 result changes; the feature's spec names the tests for each

**E. MG-1047** F33-a Stats oracle independence, paired exact and proportions

- Scope: independence extensions (planted linking), paired exact, proportions. Handle F33-a; group G11 (Wave 2). Start: PRE. Files: tests/oracles/stats_methods/**, cmake/OracleIndependence.cmake. Shared files: S18. Draft predecessors: MG-1026, MG-1015; research oracle-independence criteria
- Acceptance: R8F33-AC01, AC02, AC03 (round8-master-plan.md section 6); the feature's spec names the tests for each

## M34

### Source passage

`docs/lab/research-review-audit/rev16-split-map.md` lines 185-224

```
   185  
   186  ---
   187  
   188> ## 4. Constraints that the split must not break
   189> 
   190> ### 4.1 Drift test (`tests/r6/paper/drift/drift.cpp`, CTest `governance.r6_drift_{clean,planted,unmarked}`)
   191> 
   192> The test reads `docs/lab/paper/manuscript.md` read-only and builds fixture manuscripts from it. It requires:
   193> 
   194> 1. **Path.** The manuscript stays at `docs/lab/paper/manuscript.md` (drift.cpp:692). The same path is hard-coded in
   195>    `tools/evidence/tables.h:18` (`kManuscriptFile`), `scripts/experiments/citations.py`, `tests/r6/release/` and
   196>    `docs/lab/paper/tools/reread_audit.py`. Do not rename it or split it into `manuscript-*.md`.
   197> 2. **The heading `## 5. Results`, exactly.** One line must equal `## 5. Results` with nothing after it: DRF-026 checks
   198>    for `\n## 5. Results\n` (drift.cpp:703), and `fixtureLines` (drift.cpp:182) throws if no line equals it, which fails
   199>    DRF-027 and every case. The fixture's results block is inserted right after that line. So the new §5 heading cannot
   200>    carry a subtitle. RC1 §6 must not reuse that exact text.
   201> 3. **No r6 markers in the real manuscript.** DRF-017 (drift.cpp:638-643) runs the drift check on the real file and
   202>    expects outcome `clean`, coverage `{marked 0, ratio 0, total 0}` and the single warning
   203>    `no r6 marker in the manuscript`. Any `<!-- r6:table ... -->`, `<!-- r6:num E-NN/field -->`,
   204>    `<!-- r6:results-section -->` or `<!-- /r6:results-section -->` line in `manuscript.md` fails it. An unknown table or
   205>    number id would also make the tool exit 3. A real `<!-- r6:results-section -->` line would also confuse `regions()`,
   206>    which takes the first such line (drift.cpp:223). This binds RC1 slot filling: numbers go in as plain text, or
   207>    engineering changes DRF-017 first (a Round 8 item, not a research edit).
   208> 4. **Region counts on the fixture.** DRF-003 expects `{"numbers": 19, "tables": 2}` and DRF-004 no warnings on the
   209>    fixture. Both hold only if the real manuscript adds no markers (point 3).
   210> 5. **At least three lines.** DRF-016 inserts a line at index 2. Trivially met.
   211> 6. **Speed.** DRF-012 requires the 320-manuscript planted study to finish in under 60 s. A shorter manuscript only helps
   212>    (MS drops from 2,709 to about 1,010 lines plus new text).
   213> 7. **Golden report.** `report-golden.json` holds counts only (40 planted, 40 detected, 0 misplaced, 0 alarms per
   214>    class). It does not depend on manuscript text as long as detection stays perfect. No golden update is needed for the
   215>    split.
   216> 8. **Headings end a results section.** The drift tool closes a results section at any heading line
   217>    (`tables.cpp:619-624`). The fixture block contains no heading, so the split does not matter here; noted for any later
   218>    real results section.
   219> 
   220> `technical-report.md` is read by no test, tool or script today (checked: `tests`, `tools`, `scripts`, `cmake`). It
   221  carries no drift constraint.
   222  
   223  ### 4.2 r6 markers that must stay in the manuscript
   224  
```
[passage cut at 40 lines]

### Candidate items

**A. MG-854** Checks batch: research register, source register and research review

- Scope: Port these checks to `mg_repo_check` subcommands (one subcommand per script, same options where the tests pass them, same defect wording where a test or a guide matches it) and switch their CTest registrations to the subcommand under the same test names: research_check.py, source_register_check.py, research_review_check.py, protocol_check.py. The Python harnesses under tests/scripts/ that drive the ported checks (the 'via harness' column of docs/lab/process/cleanup-2026-12/scripts-inventory.md) are folded in: a negative case becomes a fixture file plus a `WILL_FAIL` or `PASS_REGULAR_EXPRESSION` test, a multi-step case becomes a `cmake -P` driver; no harness stays in Python. Parity before deletion: before a Python or PowerShell file is deleted, its C++ or CMake replacement is run beside it on the current tree and on every planted negative fixture of its tests, and both verdicts (exit code and the defect lines) are recorded in .autonomy/evidence/<MG>/parity.md; the old file is deleted in the same commit that switches its CTest registration; `ctest --preset windows-msvc-release -N` lists exactly the same test names before and after (the list diff is recorded). Portable rule (owner, docs/lab/process/scripts-consolidation-plan.md): standard C++20 plus CMake and CTest only; no windows.h, COM, .NET, Win32 calls, `cmd` or `powershell` in the new code or its CMake; running programs, timeouts, logs and hashes go through CMake (`execute_process`, `file(SHA256)`, `string(JSON)`) and CTest (`TIMEOUT`, fixtures, `WILL_FAIL`, `PASS_REGULAR_EXPRESSION`, `SKIP_RETURN_CODE`); Qt-free, offline, no download
- Acceptance: every listed CTest name still exists and passes on main, each negative test still fails on its planted defect, the parity record shows identical verdicts for all 4 ported scripts, `git ls-files` no longer lists them or their harnesses, and governance.r6_repo_check_batch_parity passes; tests named here pass; `ctest --preset windows-msvc-release -R "^(governance\.research_register|governance\.source_register_duplicates|research\.review_gate|governance\.protocol|governance\.r6_repo_check_batch_parity)"` passes

**B. RP-142** Red team C05: systematic opposing literature review against 'Executable musical tools can reduce unsupported revision diagnoses.'

- Scope: Red team C05: systematic opposing literature review against 'Executable musical tools can reduce unsupported revision diagnoses.'
- Acceptance: An agent that did not build C05 argues the opposite. Blind phase: from the claim and four reason texts only (no evidence/literature/C05.json links, notes or argument node), state the negation per reason, preregister the queries before running them (OpenAlex, Crossref, arXiv via OpenAlex; at least 8 queries per reason incl. failure, null-result and replication terms), log every query with hit counts, screen the top hits per query with recorded include/exclude reasons, read open-access full text, and build the strongest opposing case per reason from verified evidence (identity, sha256 of docs/pdf copy, locator, quote under 15 words). Unblinded phase: audit C05's selection against the red-team corpus - missed or screened-out contrary works, unrepresentative or cherry-picked links, overstated directness, base rates - and give a verdict per reason (stands / narrow / concede / drop) with proposed wording. Output evidence/literature/redteam-C05.json, evidence/literature/search-log-redteam-C05.jsonl, evidence/literature/screening-redteam-C05.csv. Every finding must be answered in RP-122 (rebut with evidence, narrow, concede or drop) before RP-122 closes.

## M35

### Source passage

`docs/lab/paper/argument-nodes/C20.md` lines 1-7

```
     1  ### C20 (RP-137) - Re-executable offline path, recorded LLM runs
     2  - **Claim (final):** Pinned artifacts, stable interfaces and recorded trails can make the deterministic offline path
     3    (seeded generation, MGL compilation, export, metrics) re-executable and inspectable; LLM results are recorded but
     4>   not shown to be reproducible (hosted API outputs often differ at temperature 0; local Qwen repeatability is
     5    untested); repetition is not replication, robustness or correctness.
     6  - **Warrant:** Pinning removes one measured failure class, while most shared code still failed (R1:
     7    Trisovic, Pimentel, Samuel, Malka); a fixed interface removes implementation confounds (R2: mir_eval, Musgrave,
```

### Candidate items

**A. RP-040** Evidence C01-R3: Because LLM outputs vary across runs in practice (hosted APIs, even at temperature 0 and f

- Scope: Evidence C01-R3: Because LLM outputs vary across runs in practice (hosted APIs, even at temperature 0 and f
- Acceptance: Raise C01-R3 from 2 to >=3 verified full-text links (target 3), with >=1 direct link if any exists (currently 0 direct); otherwise record the searches that show none. Add an argument note: how the links jointly entail the reason, and the strongest counterevidence answered or conceded. Each new link: identity checked (Crossref/DataCite/arXiv), lawful open-access full text downloaded and cached under out/paper-cache with sha256 and source URL, locator read, own paraphrase, directness and counterevidence recorded; search log and screening updated; independent re-review passes; tools/integrate.py rerun.

**B. MG-589** Local model auto-detect

- Scope: Detect a running LM Studio (loopback) with its loaded model and context length and offer it on the start screen
- Acceptance: Loopback only; nothing leaves the PC; embedding models excluded; works with the 65k-context Qwen setup

**C. MG-772** E01 local determinism census and /fp ablation

- Scope: Run E01 through the studio CLI (R6-061) on the local machine only: same-build repeat of the release configuration of the R6-230 evidence build, its core-release configuration as the second build configuration of the same toolchain (where the studio commands run through R6-061's Qt-free host `midigenesis_studio_core`, since the core presets build no midigenesis_ws), and its fp-fast-probe configuration as the /fp:fast ablation; realise the frozen census and compare SMF sha256. A second toolchain or machine arm (for example a CI run or VS 2022 Build Tools side by side) is an optional extension (not part of pass; needs network, CI minutes or an install, so a separate owner decision)
- Acceptance: Registered analysis ran; result recorded with manifest; per-build hash tables attached; `ctest --preset windows-msvc-release -R "^(research\.r6_e01)"` passes; done when the registered analysis of E01 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**D. RP-222** Reproduction tracks (R19-11)

- Scope: Windows, WSL and macOS legs at one SHA, labelled exact / tolerance / unavailable; a patched build is never "same-commit". Origin/state: new; folds RP-H (REV-13); cites done RP-033 (Replication). bound 2026-12-10 from alloc-research.md (owner 18:05 'Draft and bind tonight'); steer.md 844e3741f.
- Acceptance: Each leg has SHA, label and log; reproduction labels from MG-1162 used (each leg exactly one of exact / tolerance / unavailable, b148 A2-5)

## M36

### Source passage

`docs/lab/paper/candidate-studies.md` lines 208-214

```
   208  This is why the primary endpoints of the paid candidates are exact note-tuple counts and closed scope checks, not
   209  product quality metrics.
   210  
   211> ### 2.4 Continuity oracle (proposal, 0815eefd1)
   212  
   213  It closes the R05 gap: master 7.3 primary candidate (2), "an independent boundary or continuity measure", had no
   214  oracle. The closed scope checks do not measure continuity, which is what arm C is meant to improve.
```

### Candidate items

**A. MG-1038** F11-2 SMF product/oracle overlap compare and program-change rule

- Scope: product/oracle overlap compare, vel 0, channel/program/CC/bend; program-change rule. Handle F11-2; group G9 (Wave 2). Start: PRE. Files: src/midi/smf.cpp, smf.h (error text, clip helpers), tests/export/smf_contract/. Shared files: S12. Draft predecessors: MG-1037
- Acceptance: R8F11-AC03, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each

**B. MG-220** Context compression

- Scope: Summarize long compositions by motif, bar features and section anchors with exact-note retrieval.
- Acceptance: No loss of lock/reference IDs; bounded context.

## M37

### Source passage

`docs/lab/research-review-audit/agents-1210b/b101-v5-redteam.md` lines 139-154

```
   139  Fix: freeze V3-2, V4-2, V4-3 and the extension option before T6, or record for each owner choice whether RC1 results had
   140  been seen, and disclose it in the protocol and manuscript.
   141  
   142> ### M7. Unequal development effort: arms are iterated on development briefs until both reach Q = 1
   143> 
   144> Where: P1:285-286 (F0 item 2), P1:36, P1:98.
   145> 
   146> Scenario: engineering tunes GEN's tool descriptions, adapter and the "one quoted GEN sentence" through many dev
   147> iterations to reach Q = 1, while P+ passes early and is never tuned. The comparison is then "tuned GEN vs untuned P+" (or
   148> the reverse).
   149> 
   150> Fix: log every prompt, schema and adapter change per arm during F0 with the dev brief it followed; freeze both arms'
   151> texts from one template; cap or equalise the number of arm-specific revisions; disclose the counts.
   152  
   153  ### M8. Cross-cell contamination through persistent product state is not ruled out
   154  
```

`docs/lab/research-review-audit/agents-1210b/b102/part-1-methods.md` lines 80-86

```
    80  | M4 | ACCEPT W/ AMEND | P1 §11/§13: "Before each pair the verified key headroom covers the reserved remainder + 2U; one worker; a dedicated key lane with no other spend. Provider error is not claimed impossible. One wall deadline, fixed before freeze. Reported per arm: provider latency, transport, cancel and key-stop counts. Latency stops use a fixed threshold plus an 'unknown' class (no post hoc median rule). Sensitivity: provider-side stops as administrative missing with bounds, beside the primary, never replacing it." | PM (key lane), EL | Start-rule fixture refuses a pair at headroom one micro short; deadline and latency threshold in the decision table. |
    81  | M5 | ACCEPT W/ AMEND | P1 §12 last b: "A pilot no-go ends this design. Any redesign is a new prospective design with its own F0, independent review and owner decision that lists the pilot facts seen, and a new disjoint pilot; pilots are never pooled. No automatic second pilot. A second pilot is paid only if the owner authorises it within the remaining total; E_avail is then reduced and n_G recomputed; otherwise no spend." | PM | v6 text; owner packet (R9 §8 item 1) carries it. |
    82  | M6 | ACCEPT | P1 §23 heading: "Choices are made in the order of §3 below (principles now; built-route values after F0, before pilot). Each row logs time, the RC1/process facts known, who had access, and direction exposure. RC1 is exploratory design input, not independent confirmation." | RT, PM | Choice log with timestamps exists for every principle before F0b-4 pricing. |
    83> | M7 | ACCEPT | P1 §21 item 2 add: "Both arms' texts come from one template; arm-specific revisions are capped at K per arm (decision table) with equal opportunity; every change logs dev brief id, prompt/schema/handler hash, reason, and 'adapter bug fix' vs 'tuning'. No arm is optimised until a favourable Q." | RT (log audit) | Hashed change log at F0 exit with per-arm counts; RT finds no unlogged or over-cap revision. |
    84  | M8 | ACCEPT | P1 §3 b3 and §5 b3, P5 point 7: "Each cell runs in a fresh isolated workspace with a scoped cache; the clean initial listing on approved scratch paths is hashed; the prior cell's candidates are unreadable; stale or cross-arm receipts are refused; path and hash logged per cell." | EL | Planted prior-cell candidate is inaccessible in a zero-send census fixture; no protected directory touched. |
    85  | M9 | ACCEPT | New P1 §23a "Decision table (F0a-2)": a number or yes/no for G1-G3, pilot band 2..14, cap and instrument no-go, content-refusal rule, main and pilot retry (none), clustering (yes/no, family definition), saturation flag (no category if pooled analysed rate < 0.10 or > 0.90, b82 X1), Q9/Q11 rule, onset rule, deadline, latency threshold, revision cap K, reserve size, previous-draft policy (C-11). Feasibility-dependent values (C, U, kappa, N, tool subset, Q9 thresholds) are fixed before seal and disclosed. Hashed before any brief is written. | RT | Table hash precedes the writer's first input hash; v6 contains no "rarely", "routinely", "severe", "pending". |
    86  | M10 | ACCEPT | P1 §21 item 1: "n_G >= the V4-4 floor chosen before F0b-4." P1 §14 floor b and §23 V4-4: "Floor 100, chosen before pricing. 60 only as the owner's explicit coarse alternative chosen before F0b-4, quoted with half-width about 0.179 (n 60) vs 0.139 (n 100) at D 0.5 (R9 §6, R); never a post-pricing waiver." | PM | Owner floor record dated before F0b-4; no second exception path in v6. |
```

`docs/lab/research-review-audit/agents-1210b/b103/part-2-endpoint-coverage-residuals.md` lines 30-36

```
    30  |---|---|---|---|---|
    31  | Stop classification (v5 §11; b101 M4) | Keep v5 §11's classes (V). Add: a latency-caused deadline (median call time above a frozen bound) is provider-side; a key or spend refusal mid-song is impossible by the start rule (key room ≥ reserved remainder + 2U); "provider-side stops as administrative missing with bounds" is the first sensitivity, shown beside the primary with counts per arm | Frozen class table by hash; planted logs for each class (refusal, 429, 5xx, timeout after send, uncertain dispatch, deadline) giving the expected class | research, lead | F |
    32  | Missingness (v5 §17) | Started and failed = Q 0; unstarted = administrative missing with worst and best bounds and intended, attempted and evaluable denominators (V). Add the M4 key-headroom bound and the administrative category for blocks of 10 pairs not begun (R11 §13.5: up to 8 unused with an even-pair alternative, else up to 9; stated, never rounded up) | Bounds computed on planted missing patterns by two implementations | research, statistics reviewer | F |
    33> | Tuning symmetry (b101 M7) | Both arms' texts come from one template. Every prompt, schema and adapter change per arm during F0 is logged with the dev brief that led to it. Arm-specific revisions are capped at an equal number, frozen before the pilot, and the counts are disclosed | Change log per arm (hash chain), count table, frozen template hash | lead (log), research (review) | X |
    34  | Exposure (b101 M6) | For each owner choice (V3-2, V4-2, V4-3, Q9 fallback, F16 8-bar rule, extension option), record with an EST timestamp whether RC1 or exploratory results had been seen; freeze as many as possible before T6; disclose in the protocol and manuscript | Exposure log committed before each choice; R-13/R-28 outcome-access log (register) | PM, research | F |
    35  | Workspace isolation (b101 M8) | One fresh workspace per cell, with a hashed empty directory listing before start; engine caches cleared or per-cell; planted case in the F0a-1 census where the prior cell's candidate exists and must be unreadable; workspace path and hash logged per cell | Census report with the planted case; per-cell log fields in the dry run | lead | X |
    36  | Fallback | Announced fallback = `native_autonomous` (does not qualify); silent fallback = `silent_fallback` plus a product defect (V part 4 §2.1); the study route has no offline fill (v5 §9 row 15). Q11 fails a window whose accepted answer is offline material (V part 4 §3) | Planted fixtures 5 and 6 of part 4 §2.4 pass on NE5' | lead, oracle reviewer | X |
```

### Candidate items

**A. RP-196** 50 red-team lines: v6 text plus non-writer PASS (CR-17)

- Scope: 48 scored rows (32 b101 + 16 inherited b82/b89) and 2 notes; each needs v6 text and a non-writer PASS with citation. Includes b140's 13 majors on v6.4. Origin/state: new; folds R19-29 (b84 M9: independent design red team); b103 part 1 §3 list; b110/b114/b140 reviews done, PASS column open. bound 2026-12-10 from alloc-research.md (owner 18:05 'Draft and bind tonight'); steer.md 844e3741f.
- Acceptance: 50/50 lines have a v6.x section cite and a PASS by a reviewer who wrote none of v6-v6.5; 0 open blocker/major; table committed with counts

**B. RP-164** X8 recorded LLM plans offline: replay the 183 accepted Claude/Qwen MGL plans of MG-286 through the pinned build (validator, determinism, roundtrip, cross-build MIDI identity, plan+engines vs parser-only arms A0-A3 on the same 30 prompts)

- Scope: X8 recorded LLM plans offline: replay the 183 accepted Claude/Qwen MGL plans of MG-286 through the pinned build (validator, determinism, roundtrip, cross-build MIDI identity, plan+engines vs parser-only arms A0-A3 on the same 30 prompts)
- Acceptance: Analysis plan committed (exp/x8-plan.md, sha256 in the commit message) before any run; pinned binaries d5590d71/69333a75 verified by sha256; 0 USD, zero outbound connections, no model call; results per arm and provider in exp results with counts (census, no Wilson intervals for deterministic outcomes) and paired contrasts within provider only; recorded-vs-current midi_sha256 identity reported; nulls and not_estimable reported as such; full Spec Kit run under specs/rp-164-x8-recorded-plans with 0 unchecked checklist items.

**C. RP-184** Paper v2 pre-build before the R6-090 evidence pack: preregistered claim decision rules, 20x4 regrade worksheet keyed to frozen entries and Holm families, sections 5-7 drafted against the evidence-pack schema with marked placeholders, red-team and fact-check briefs

- Scope: Paper v2 pre-build before the R6-090 evidence pack: preregistered claim decision rules, 20x4 regrade worksheet keyed to frozen entries and Holm families, sections 5-7 drafted against the evidence-pack schema with marked placeholders, red-team and fact-check briefs
- Acceptance: specs/rp-184-paper-v2-prebuild: docs/lab/paper/v2/ with decision rules committed before any Round 6 result exists, a worksheet covering all 80 reasons mapped to frozen entries/families or marked unmoved, section drafts whose every number is a placeholder tied to a schema field, red-team and fact-check briefs; manuscript.md unchanged; 0 unticked checklist items

## M38

### Source passage

`docs/lab/paper/candidate-studies.md` lines 468-474

```
   468  - **Risks.** Licensing of outside material (no copied music). Planted perturbations may be too broad. No listener
   469    link: every metric stays diagnostic.
   470  
   471> ### CS-9. MIDI interoperability and round trip with named tools
   472  
   473  **Status: CANDIDATE, 0 USD.**
   474  
```

### Candidate items

**A. MG-1181** Independent loss audit per wave

- Scope: Loss audit (DOCMOD AC-021) for every wave by a non-writer; the count check itself is MG-1126
- Acceptance: each wave has a signed audit with 0 unmapped obligations

**B. RP-179** Peer-review panel pass over all 20 claims: six discipline reviewers (MIR, LLM agents, HCI/co-creativity, evaluation statistics and reproducibility, software systems, ethics/law/creative practice) read the outline and manuscript as venue referees, run metered OpenAlex searches and forward-citation chasing for newer, contrary and supporting work, read the full text, and write objections with evidence; independent verifiers check every new link; the lead answers each objection (defend with evidence, narrow, concede) and records a per-claim strength register

- Scope: Peer-review panel pass over all 20 claims: six discipline reviewers (MIR, LLM agents, HCI/co-creativity, evaluation statistics and reproducibility, software systems, ethics/law/creative practice) read the outline and manuscript as venue referees, run metered OpenAlex searches and forward-citation chasing for newer, contrary and supporting work, read the full text, and write objections with evidence; independent verifiers check every new link; the lead answers each objection (defend with evidence, narrow, concede) and records a per-claim strength register
- Acceptance: specs/rp-179-peer-review-panel: docs/lab/paper/archive/review-wave1/ with six reviewer reports (summary, strengths, objections with severity and evidence, questions, recommendation), oa-calls.jsonl metering every OpenAlex call within the pass cap, candidate links added to evidence/literature/CXX.json only with an independent evidence/literature/review-round15-*.json verdict, claim-strength.md grading every claim before and after with the strongest objection and its answer, counterarguments regenerated by integrate.py, a manuscript section answering the reviewer objections, 0 unticked checklist items

**C. MG-774** E07 MIDI roundtrip with two comparison methods

- Scope: Run E07 through the studio CLI (R6-061): export, re-import (SMF only: main has no MusicXML reader, so the MusicXML note F1 secondary was dropped before the freeze; record that pre-freeze deviation in docs/lab/engineering/rounds/round6/results/E-07/deviations.md citing RP-169 U1; no reader is added in Round 6), compare notes, tempo and metre maps with two in-house comparison methods; as secondary checks (the former E66), compile, decompile, compile (R6-009) and export with re-import of the accepted recorded plans read through the R6-220 loader, on the evidence build that includes the lossless decompile fix R6-224. A third-party reader arm is an optional extension (not part of pass; needs a separate owner decision for the download)
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e07)"` passes; done when the registered analysis of E07 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

## M39

### Source passage

`docs/lab/paper/argument-nodes/C20.md` lines 1-8

```
     1  ### C20 (RP-137) - Re-executable offline path, recorded LLM runs
     2  - **Claim (final):** Pinned artifacts, stable interfaces and recorded trails can make the deterministic offline path
     3>   (seeded generation, MGL compilation, export, metrics) re-executable and inspectable; LLM results are recorded but
     4>   not shown to be reproducible (hosted API outputs often differ at temperature 0; local Qwen repeatability is
     5>   untested); repetition is not replication, robustness or correctness.
     6  - **Warrant:** Pinning removes one measured failure class, while most shared code still failed (R1:
     7    Trisovic, Pimentel, Samuel, Malka); a fixed interface removes implementation confounds (R2: mir_eval, Musgrave,
     8    mirdata, Six), effects need repeated seeds and hold only within it (Henderson); negatives delimit only what the test
```

`docs/lab/paper/argument-nodes/C20.md` lines 11-24

```
    11  - **Qualifiers:** compiler, library, seed variance remain (Gundersen 2022; Chen et al. 2022); documentation
    12    incomplete (Liang); R3, R4 conceded; LLM calls recorded as hashes and results, text
    13    only with opt-in transcripts.
    14> - **Strongest counterargument:** reproducible only where nothing of research interest happens: LLM outputs differ at
    15>   temperature 0 and hosted versions drift (Ouyang; Atil, preprint; Chen-Zaharia-Zou), cross-machine repeatability
    16>   unmeasured; re-execution is not correctness (Kapoor-Narayanan). **Response:** conceded in scope; a re-runnable
    17>   realisation and scoring path remains (one machine).
    18> - **Experiments:** X1: 72/72 generate and 60/60 compile pairs byte-identical (one machine, one build,
    19>   unperturbed). X8: 183/183 accepted LLM plans byte-identical on rerun and to earlier-build hashes. X5 (R4):
    20>   re-captured warnings corrected an explanation. X7 (R3): composite top 3 at random-ranking rate. Conceded: X4
    21>   harness postdates its run; X6/X7 from unlogged runs (deviations 8, 9); no outsider regeneration.
    22  - **Edges:** depends on C01 (its repeatability, X1); depended on by C03; supported by C09 (auditability
    23    only); supports C11-R1; qualifies C11; relates to C07 (X4), C08 (X1, X5), C14 (X7), C19 (provenance).
    24    Justifications: trace.md.
```

### Candidate items

**A. RP-222** Reproduction tracks (R19-11)

- Scope: Windows, WSL and macOS legs at one SHA, labelled exact / tolerance / unavailable; a patched build is never "same-commit". Origin/state: new; folds RP-H (REV-13); cites done RP-033 (Replication). bound 2026-12-10 from alloc-research.md (owner 18:05 'Draft and bind tonight'); steer.md 844e3741f.
- Acceptance: Each leg has SHA, label and log; reproduction labels from MG-1162 used (each leg exactly one of exact / tolerance / unavailable, b148 A2-5)

**B. MG-772** E01 local determinism census and /fp ablation

- Scope: Run E01 through the studio CLI (R6-061) on the local machine only: same-build repeat of the release configuration of the R6-230 evidence build, its core-release configuration as the second build configuration of the same toolchain (where the studio commands run through R6-061's Qt-free host `midigenesis_studio_core`, since the core presets build no midigenesis_ws), and its fp-fast-probe configuration as the /fp:fast ablation; realise the frozen census and compare SMF sha256. A second toolchain or machine arm (for example a CI run or VS 2022 Build Tools side by side) is an optional extension (not part of pass; needs network, CI minutes or an install, so a separate owner decision)
- Acceptance: Registered analysis ran; result recorded with manifest; per-build hash tables attached; `ctest --preset windows-msvc-release -R "^(research\.r6_e01)"` passes; done when the registered analysis of E01 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**C. MG-1162** Reproduction labels

- Scope: Label contract per leg: same-host W, WSL (host/toolchain change), independent macOS only if verified, patched and not_run separate; a patched build is never "same-commit". Beside R19-11; the 1094 matrix is not a substitute
- Acceptance: `evidence.reproduce_labels`: planted patched leg refused as same-commit; each label emitted with SHA, OS and toolchain Each leg also carries exactly one outcome label: exact / tolerance / unavailable; a planted tolerance leg is never labelled exact

**D. MG-198** MCP host configuration

- Scope: Document actual Claude Desktop and Claude Code configuration, path quoting and local launch.
- Acceptance: Test with supported client when available; no claim without observed handshake.

**E. MG-1035** F25 Minimal C++ fixtures replacing the 23 recorded.tar.gz

- Scope: minimal C++ fixtures replacing the 23 recorded.tar.gz (5.58 MB); historical source, failure, mutation, cost, prune. Handle F25; group G8 (Wave 2). Start: PRE (AC06 prune of run-of-record archives: X06). Files: new minimal fixtures; old archives kept in history only. Shared files: S7. Draft predecessors: MG-1033
- Acceptance: R8F25-AC01..AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each

## M40

### Source passage

`docs/lab/research-review-audit/agents-1210b/b33-e31-notes-rulings-draft.md` lines 16-59

```
    16  | V2 | `docs/lab/paper/v2/deviation-log.md` row 28 (2026-12-06) and line 121 (2026-12-08) |
    17  | B20 | `docs/lab/research-review-audit/agents-1210b/b20-offline-entries-integrity.md` (E31 section) |
    18  
    19> ## 1. Process facts (no result values)
    20> 
    21> - 72 cells = 24 album briefs x 3 seeds (20261203-20261205). Each cell runs arms A, B and C (PY 102-110).
    22> - 3,096 studio calls, as in B20. By command (RUN `recorded/index.jsonl`):
    23> 
    24> | Command | Calls | Exit | Error code |
    25> |---|---|---|---|
    26> | `studio export` | 1,296 | 0 | - |
    27> | `studio album add-track` | 864 | 0 | - |
    28> | `studio album create`, `arc`, `relations`, `duplicates` | 144 each | 0 | - |
    29> | `studio auto album` | 72 | 0 | - |
    30> | `studio album links` (A, B and C, once per arm per cell) | 216 | 2 | `studio.usage.unknown_command` ("unknown studio command 'album'") |
    31> | `studio auto log --run <log_run>` (arm A) | 72 | 5 | `orch.auto.run_unknown` ("no autonomous run 1 in this workspace") |
    32> 
    33> - Every exit 2 is `album links` and every exit 5 is `auto log`. No other call failed.
    34> - The 216 `setup` attempt records are the 216 workspace imports (72 cells x 3 arms), all exit 0. They are not the 216
    35>   exit-2 calls. B20's "equal to the 216 setup attempt records" is an equal count only, from the same 72 x 3 shape.
    36> - Manifest: `exclusions` 0, `fallback_used` null, `methods_refused` [], `exit_code` 0.
    37  
    38  ## 2. The four notes
    39  
    44  
    45  > "E31 deviation: R6-004 has no album-brief fixtures; the 24 album briefs are derived from the 24 R6-004 songs (album
    46  > i = songs i..i+5, wrapping, in that order); the R6-104 prompt's 12 briefs are superseded by the entry's 24."
    47> 
    48> - REG says: "24 album briefs x 3 seeds x 6 tracks per arm; unit = album brief (seed mean); paired by album brief,
    49>   n = 24" (REG 562) and "fixture set pinned by its manifest hash (R6-004)" (REG 570). It does not say where the briefs
    50>   come from. The R6-104 prompt's 12 briefs are not in REG; RP-175 set n = 24 for E31 (commit ccf15607d).
    51> - The derivation is mechanical and fixed in code before the run (PY 30-44, CPP constants `ALBUMS` 24, `TRACKS` 6).
    52>   It uses only fixture songs. It does not depend on any measured value.
    53> - Draft ruling: **disclose as a deviation (minor, no effect on the support predicate).** REG fixes n and the unit
    54>   but not the brief source, so the derivation fills a gap rather than changes a rule. Because the note itself says
    55>   "deviation" and supersedes a feature prompt's count, list it in the paper's deviation table with one line: briefs
    56>   are overlapping windows of the 24 fixture songs, so adjacent briefs share 5 of 6 songs and the 24 units are not
    57>   independent albums. That overlap is a precision point the entry's power text (n = 24, exact Wilcoxon) did not
    58>   state. Research should say whether the overlap needs a sentence beside the MDE. With the primary not estimable
    59>   (section 3), it has no numeric effect on the primary.
```
[passage cut at 40 lines]

### Candidate items

**A. MG-1111** E32 album route: auto album records an mg.album/1 revision

- Scope: auto album stores an mg.album/1 album revision from its track branches, so `album duplicates` and the other album commands see the album it made (owner decision, lead session 2026-12-10, verbatim: "Auto album saves an album"). Today the auto album route (src/composer/autonomous_album.cpp, src/cli/studio_auto.cpp) leaves track branches but no album revision, so the E32 album route has no album for the MG-746 near-duplicate guard to read. The E32 step list (tools/evidence/entries/e32.cpp) gains the album step, and a test runs the real studio, not the simulated one. The MG-746 guard and its exemption are unchanged. Handle E32 album route; group G17 (Wave 3). Start: X06. Files: src/composer/autonomous_album.cpp, src/cli/studio_auto.cpp, src/workspace/album_store.cpp (album revision write only), tools/evidence/entries/e32.cpp, their tests. Shared files: none. Draft predecessors: MG-746. Effort about 4 h
- Acceptance: after `studio auto album` on a development brief, the workspace holds an mg.album/1 revision naming every track branch the run made, and `album duplicates` and the other album commands read it; the E32 step list includes the album step; a test against the real studio binary (not the simulated studio) proves both; no provider call; the feature's spec names the tests for each

**B. RP-135** Argument C18: A shared album plan can coordinate measurable cross-track constraints while retaining dive

- Scope: Argument C18: A shared album plan can coordinate measurable cross-track constraints while retaining dive
- Acceptance: After the C18 evidence tasks: write the claim's argument in argument-map.md - claim as finally worded, warrant (why the four reasons together entail it), scope qualifiers, the strongest counterargument from counterarguments.md with rebuttal or concession, the experiment results (X1-X7) that bear on it, and its links to other claims (which claims it supports or depends on) in the combined thesis. Independent adversarial check of the node; manuscript sentences updated to match. Every finding of the red team RP-155 (evidence/literature/redteam-C18.json) is answered in the node and in evidence/literature/C18.json (rebuttal with evidence, narrowed wording, concession or dropped reason); the node may not close while a finding is unanswered.

**C. MG-768** Autonomous album production loop

- Scope: Album-level loop on a draft branch: run the R6-091 song loop per track with the bible and relation plan as context, then album checks (motif map coverage over chance, relations and seams, R6-056 palette and harmonic signature, near-duplicate guard, sequencing percentile); locate each album fault to one track or one seam and repair only that track (other tracks locked), re-check every album constraint that held before, and stop by the R6-092 rules applied at album level (album budget split per track, recorded); one decision log per album; no promotion; exposed as `midigenesis_ws studio auto album --json` (handler src/cli/studio_auto_album.cpp in the R6-096 `auto` group, R6-061 exit classes, verdict in the JSON `outcome` field)
- Acceptance: On mock-scripted albums the loop repairs a planted seam or duplicate fault by changing only the located track; album constraints that held stay held; the run is byte-identical on rerun and never promotes; `ctest --preset windows-msvc-release -R "^(core\.r6_auto_album_loop|core\.r6_auto_album_locality|cli\.r6_auto_album)"` passes

**D. MG-630** Cross-track album metrics

- Scope: Measure album motif recurrence across tracks (transposed or inverted) and the energy, tempo and density curves across the track list (research EP-9)
- Acceptance: An album motif reused in at least 2 tracks of a fixture EP is detected; curves match hand-computed values

**E. RP-155** Red team C18: systematic opposing literature review against 'A shared album plan can coordinate measurable cross-track constraints while retaining dive'

- Scope: Red team C18: systematic opposing literature review against 'A shared album plan can coordinate measurable cross-track constraints while retaining dive'
- Acceptance: An agent that did not build C18 argues the opposite. Blind phase: from the claim and four reason texts only (no evidence/literature/C18.json links, notes or argument node), state the negation per reason, preregister the queries before running them (OpenAlex, Crossref, arXiv via OpenAlex; at least 8 queries per reason incl. failure, null-result and replication terms), log every query with hit counts, screen the top hits per query with recorded include/exclude reasons, read open-access full text, and build the strongest opposing case per reason from verified evidence (identity, sha256 of docs/pdf copy, locator, quote under 15 words). Unblinded phase: audit C18's selection against the red-team corpus - missed or screened-out contrary works, unrepresentative or cherry-picked links, overstated directness, base rates - and give a verdict per reason (stands / narrow / concede / drop) with proposed wording. Output evidence/literature/redteam-C18.json, evidence/literature/search-log-redteam-C18.jsonl, evidence/literature/screening-redteam-C18.csv. Every finding must be answered in RP-135 (rebut with evidence, narrow, concede or drop) before RP-135 closes.

## M41

### Source passage

`docs/lab/research-review-audit/agents-1210b/b164-v6.7-h1-readiness.md` lines 40-77

```
    40    both" names its own id and its partner in "(asked with OS-m)", so each line accepts its own item. Each can be pasted whole into "OS-n owner words:
    41    ⟨LOCK⟩" and passes "string-equal to one line of the named record" with record = b136 at 0da9bbdac. No item is changed or declined, so no new draft
    42    is needed for OS content. Weakness (A3): the check does not bind a line to its field. Any record line, the T1-T6 line included, would pass in any OS
    43>   field. Add: "the line begins `OS-n =`".
    44> ## 4. Q9/Q10/Q11 rule files: H1 or H2? (coordinator question)
    45> **They must be fixed in H1.** The estimand is delta_Q over Q = Q1..Q11 "as frozen" (§1 L17-18, §6 L102-104). v6.7 defines Q9 (§8 L131-136), Q10 (§7
    46> L124-129) and Q11 (glossary L865-866) only in outline. The pass/fail rules, cause classes and G2(b) inputs (§12 L266 "any instrument failure", fed by
    47> §7's "frozen rule") are in the q9/q10/q11 files. H2 may hold only values computed by H1 formulas on receipts (L726-728). L809-813 names only the Q9
    48> thresholds (F7) and the Q11 variant at H2, so a rule file first fixed at H2 is a new rule after H1. q11-rule §9 itself requires its hash in the design
    49> before H1, and q10-rule §9 asks for it to be cited. v6.7 has neither. **Minimal change (v6.8)**: add lock-block fields "q9-rule hash, q9-cases hash,
    50> q10-rule hash, q10-cases hash, q11-rule hash, q11-cases hash". Add one sentence at §6 L104: "Q9, Q10 and Q11 are decided by those files; a change
    51> after H1 is a new design; H2 holds only the F7 thresholds, the reference-list hash and the Q11 variant." Resolve C1-C4 first. Conflicts with v6.7:
    52> - **C1 Q9 fallback**: v6.7 makes it automatic: if 9c fairness is not shown before H2, 9c is descriptive (L134-135; §23 research row L660; R113-114).
    53>   q9-rule §12 and q9-fallback-record need Q9R PASS or the owner's words, "fixed before H1" in the record and "by registration" in the rule, and block
    54>   registration by default. Pick one. Owner words would be a new owner obligation.
    55> - **C2 "freeze"**: q9-rule §1 and §9 put the 9d screen "before freeze". Since OS-1, the freeze is H1 (L722, L882). That is infeasible, because tools
    56>   are final only at the final binary (§21 item 4 L593, before H2). The rule must say "before H2". Its §2 "lists hashed before any writer input" also
    57>   precedes the final binary (L818-821), while R_inj takes MG-060 "as produced by the pinned build". State which build.
    58> - **C3 Q9-C21**: consistent with the rule (recomputed by hand). Changing the pitch of events 8k gives exact mismatches at 8k and near mismatches at 8k
    59>   and 8k+1. Offset 0 compares only `below`, which is empty for single notes. So the maximal near runs are [1..8], [9..16], ..., [57..64], each of
    60>   length 8 with one mismatch, covering 64/64 >= 50%: fail. No conflict with v6.7 text. But q9-rule §13.4 leaves it open ("Q9R confirms or the rule is
    61>   revised before calibration"). Once the rule is hashed in H1, a revision after H1 is a new design, so Q9R must confirm C21 before H1. The rule is
    62>   stricter than b85r6, in both arms alike.
    63> - **C4 Q11/Q10 classes and no-go**: v6.7 §7 L127-129 has two classes, model and instrument. Instrument means "the sidecar or a wire field disagrees or
    64>   is missing", and G2(b) is "any instrument failure". q11-rule §8 adds `ambiguous`, an `instrument flag` and `halt`, and makes ambiguous and
    65>   instrument-flagged pilot windows, and driver-fault halts, no-go. v6.7 books a driver fault only as song Q = 0 plus a §17 count (L192). q10-rule
    66>   §6-§8 adds `ambiguous` (counts for the no-go, stays a failure in the sensitivity). It classes missing wire records without proof as ambiguous, not
    67>   instrument (against L128), and exporter defects as model-caused, which changes the §18 instrument-excluded sensitivity. q11-rule §6 adds a Q10
    68>   clause that applies only under variant B, which changes Q under B. These widen G2 beyond its H1 cell (L776). They are research-added no-go
    69>   conditions like OS-6, and need owner sight.
    70> - **Consistent**: variant B is mechanical, uniform and set from the F0 receipt at H2 (q11 §6 = §6 L102-103). Missing per-song evidence fails the song
    71>   (q11 §7 = §6 L105). Truncation is repairable and recovered (q11 step 7 = §10 L158). Refusal is terminal with no repair (= L168-174). Advisory: q11
    72>   §10.5 ("added before H1") cites an API version pinned only at H2.
    73> ## 5. New obligations since v6.6, beyond OS-5..OS-9
    74> | Item | Where | Owner sight? |
    75  |---|---|---|
    76  | OS-7 Annex F/G step moved to before H2 (adaptation) | L611-613, L769, L813 | covered: the OS-7 row text includes it; owner "Accept" 18:49 |
    77  | Statistics review file in the H1 commit, hash in the lock block | L608-610, L742 | covered by OS-7 |
```

### Candidate items

**A. MG-578** SpecKit migration tooling

- Scope: Archive previous active plan, append 280 IDs preserving original records and update validators/index
- Acceptance: Exact contiguous IDs, original historical records unchanged; no resetting statuses

**B. MG-1110** FB-076 Brief overlap-audit tool (`mg_evidence`, counts only)

- Scope: the brief overlap-audit tool (owner "Add MG-1110 (Recommended)", relayed by the PM; research FB-076, R14 D9): a small Qt-free `mg_evidence` command, deterministic and offline, that reads an audit rules file by sha256 and reports counts only, never brief text, for the text measures A1 and A10 and the plan and motif measure A9 (r14-brief-authoring.md:355-360 section 3.6 and :468 D9; goldens OA-1..OA-7 in its section 3.2). Research supplies the rules file and the goldens; agents copy them and never derive them from a run. It blocks the 400 USD study: no brief is sealed without it. Placement G10 by subsystem: it is an `mg_evidence` command beside the kit tooling under tools/evidence (G11 holds the tests/oracles targets). No Round 8 row owns a brief audit, so the Dependency is none. Handle FB-076; group G10 (Wave 2). Start: PRE (offline tool, no RC1 entry reads it). Files: tools/evidence/ (new audit command and its registration), its tests and the research rules file and goldens as pinned fixtures. Shared files: S9. Draft predecessors: none; research rules file and goldens. Effort about 3-4 h
- Acceptance: `docs/lab/paper/findings-backlog.md` FB-076 (research/paper at 88ef63c85, sha256 9ef4680528627cd850911ed38291fa065f3007374d5cf65d07b710ee0e3f57ed): OA-1..OA-7 give the written values; three planted motif pairs give the stated verdicts (a transposed copy is flagged, a one-note change in a 6-note theme is not, a scale run is exempt); the report names the rules-file sha256 and the tool version; the output holds no brief text; the feature's spec names the tests for each

**C. MG-753** Located harmony and cadence checkers

- Scope: Split from the former R6-177: cadence type at phrase ends (authentic perfect and imperfect, half, plagal, deceptive) as located findings in the shared schema, in two modes reported separately: realised notes (bass and soprano at the phrase end, key from the R6-177 notes_only mode) and declared chord map; reuses theory::classifyCadence. theory::classifyCadence takes roman-numeral strings (penultimate, final), so this feature also owns the notes-to-chord labeller for the realised mode: it reads the sounding notes of the penultimate and final chord spans of each phrase end, picks the best-fitting triad or seventh chord by pitch-class template match (ties broken by the bass note), and names it as a roman numeral relative to the R6-177 notes_only key; ambiguous spans are reported as `unlabelled` and never guessed. R6-014 (seam metrics) and E17 use this realised mode
- Acceptance: Development-split cadence fixtures are classified at their planted phrase ends in both modes; the realised-notes mode ignores the chord map (changing only the chord map leaves its findings unchanged); the notes-to-chord labeller returns the planted roman numeral on every unambiguous development-split span and `unlabelled` on the planted ambiguous spans; `ctest --preset windows-msvc-release -R "^(core\.r6_theory_cadence_checker|core\.r6_theory_cadence_modes|core\.r6_theory_chord_labeller)"` passes

**D. MG-189** Melody tools

- Scope: Expose motif generation, phrase development, constrained melody, variation and counterpoint.
- Acceptance: Exact spans, pitch range and deterministic seed.

**E. RP-027** Evidence audit

- Scope: Evidence audit
- Acceptance: Verify DOI, versions, locators, link counts, bibliography and directness; resolve or block gaps.

## M42

### Source passage

`docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v6.8.md` lines 326-337

```
   326    from R_block to H; settlement moves w_ue out of H, B_ue into S, kappa(w_ue - B_ue) back to R_block. The cell stop keeps
   327    each cell within U, so a started block is **always fundable to completion**; whether it completes depends on §11
   328    block-level halts (a halted block is truncated, §11, §17). Block end releases R_block; unresolved H stays encumbered.
   329> - **[v6.7: RP-202-P3] (RD)** **Journal lock on process death**: one writer per journal path, holding the lock across
   330>   check, append and flush (steer §9). If the holder is killed, the lock is an OS file lock that ends with its process,
   331>   or a lock file that the driver script treats as stale once the process id recorded in it is no longer alive (checked
   332>   and logged before any takeover). Before the next check, dispatch or block start, the new holder replays the journal
   333>   from its last flushed entry; held requests stay held at w_ue. A journal that cannot be read or replayed consistently
   334>   is a **study-level halt** (§11), with no send.
   335  - **[v6: B2]** "spent" in any start rule := kappa(S + H); capacity released only on definitive termination; no
   336    negative entry; uncertainty never freed. **[v6: m12]** w_ue uses a proven bound on the exact serialized input with
   337    the pinned tokenizer (not chars/2). **[v6: m17]** Price and caps re-checked before each block (and each request where
```

`docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.0.md` lines 349-360

```
   349    from R_block to H; settlement moves w_ue out of H, B_ue into S, kappa(w_ue - B_ue) back to R_block. The cell stop keeps
   350    each cell within U, so a started block is **always fundable to completion**; whether it completes depends on §11
   351    block-level halts (a halted block is truncated, §11, §17). Block end releases R_block; unresolved H stays encumbered.
   352> - **[v6.7: RP-202-P3] (RD)** **Journal lock on process death**: one writer per journal path, holding the lock across
   353>   check, append and flush (steer §9). If the holder is killed, the lock is an OS file lock that ends with its process,
   354>   or a lock file that the driver script treats as stale once the process id recorded in it is no longer alive (checked
   355>   and logged before any takeover). Before the next check, dispatch or block start, the new holder replays the journal
   356>   from its last flushed entry; held requests stay held at w_ue. A journal that cannot be read or replayed consistently
   357>   is a **study-level halt** (§11), with no send.
   358  - **[v6: B2]** "spent" in any start rule := kappa(S + H); capacity released only on definitive termination; no
   359    negative entry; uncertainty never freed. **[v6: m12]** w_ue uses a proven bound on the exact serialized input with
   360    the pinned tokenizer (not chars/2). **[v6: m17]** Price and caps re-checked before each block (and each request where
```

### Candidate items

**A. RP-070** Evidence C09-R1: Because logged transactions with crash recovery return storage to the last transaction-con

- Scope: Evidence C09-R1: Because logged transactions with crash recovery return storage to the last transaction-con
- Acceptance: Raise C09-R1 from 3 to >=3 verified full-text links (target 3), with >=1 direct link if any exists (currently 0 direct); otherwise record the searches that show none. Add an argument note: how the links jointly entail the reason, and the strongest counterevidence answered or conceded. Each new link: identity checked (Crossref/DataCite/arXiv), lawful open-access full text downloaded and cached under out/paper-cache with sha256 and source URL, locator read, own paraphrase, directness and counterevidence recorded; search log and screening updated; independent re-review passes; tools/integrate.py rerun.

**B. MG-1035** F25 Minimal C++ fixtures replacing the 23 recorded.tar.gz

- Scope: minimal C++ fixtures replacing the 23 recorded.tar.gz (5.58 MB); historical source, failure, mutation, cost, prune. Handle F25; group G8 (Wave 2). Start: PRE (AC06 prune of run-of-record archives: X06). Files: new minimal fixtures; old archives kept in history only. Shared files: S7. Draft predecessors: MG-1033
- Acceptance: R8F25-AC01..AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each

**C. MG-1151** NE6' b: own-PID kill/restart, operator log without Q

- Scope: N3 own PID tracking, kill and restart keep the hold (no release, no resend); N4 operator log without Q values
- Acceptance: `ne6.kill_restart_hold`: killed child keeps its reservation, restart resumes the same cell without a send; log scan finds 0 Q fields

## M43

### Source passage

`docs/lab/research-review-audit/lanes/waiting-steps-2-5.md` lines 1-40

```
     1> # Waiting steps 2-5 of the shell-fix notes: prepared values, before any slot was filled
     2> 
     3> Date: 2026-12-11, about 00:15 EST. Written before any slot of any shell was filled, before T6 and before the step
     4> deadline (Fri 2026-12-11 06:00 EST or T6, whichever comes first). Doc-only research record, new file; no existing file
     5> is edited. Prepared by a research writer for the research lead and the filler. A step counts as done only when the
     6> owner of the step commits it (shared rule §1.8 of `lanes/exploratory-closeouts-deviation-002.md`); this file supplies the
     7> values, it does not by itself decide steps 3 and 4.
     8> 
     9> - Steps are numbered as in the table of `lanes/exploratory-closeouts-deviation-002.md` §1.8: 2 = R-4 field-name line,
    10>   3 = L-3 analysis file per closeout lane, 4 = RP-210 confirm or withdraw, 5 = T1 and T2 shell header lines. Step 1 is
    11>   done (`rp-031/fill-record-deviation-003.md`).
    12> - Exposure statement: the writer did not open rulings-2026-12-10.md, any cells file, result.json, wire log, checkpoint,
    13>   MidiGenesis-out, any lane log, room.log, `t1-report.md` or any run folder or output, and opened, listed or searched no
    14>   held-out path. Inputs: the shell-fix notes named in step 1's chain, the protocols and plans cited below, and source
    15>   code read at git HEAD and at 3190b5597 (read only). Git was used for blob bytes, last-change commit hashes and commit
    16>   times only; no commit subject was asked for. The session's opening context showed the subjects of the five latest
    17>   research/paper commits; none holds an RP-031, T1, T2, P1 or closeout value. Nothing was built, run or sent; no token;
    18>   0 USD.
    19> - Hash convention: "sha256" below is sha256 over the git blob bytes (`git cat-file blob <commit>:<path>`), the same
    20>   convention as the notes.
    21> 
    22> ## Step 2: R-4 field-name line (RP-031)
    23> 
    24> Required by `rp-031/fill-record-deviation-001.md` R-4 and `rp-031/fill-record-deviation-002.md` m-5 and m-8: one dated
    25> line in the fill record naming, for each R-4 row, the exact field name and the frozen source file and line at 3190b5597
    26> that writes it, before any wire log or result.json is opened.
    27> 
    28> Source checked: `tests/tools/real_validation.cpp` is byte-identical at 3190b5597 and at research/paper HEAD
    29> (sha256 dae6b9f5c9333df3c9140f1316360c64088efadf93bf7ce8b9c825c97818f140 at both; last changed in
    30> 07c7fa0f6527c7a3587cce3639ef26ca883b4ec2), so every line number below holds at both commits.
    31> `src/evolution/comparative_benchmark.cpp` is also unchanged between them (sha256
    32> 3d235c70efc27a953304b4fc79de3250bf46201f9c0d11260142bc34e6859bc1).
    33> 
    34> ### 2a. Every field the wire log carries
    35> 
    36> The wire log is `wire.jsonl` in each command's `--out` folder (real_validation.cpp:1366, `makeWire`). Every line is one
    37> JSON object with an `event` field. The wire guard writes it (real_validation.cpp:387-543), the checkpoint layer adds two
    38> notice kinds (:725-807) and the key ring adds one (:372-382).
    39> 
    40> Result rows (`"event": "result"`, real_validation.cpp:494-527), one per answered or failed send:
```
[passage cut at 40 lines]

### Candidate items

**A. MG-1044** F46 KIT-03 Attempt lineage, artifact integrity and replay

- Scope: attempt lineage, artifact integrity, sanitized view, atomicity, curated collection, replay with no model call; reuses manifest/journal/index.csv. Handle F46 KIT-03; group G10 (Wave 2). Start: PRE (additive; registered-run rules in runner_checks.cpp, freeze.cpp, build_record.cpp unchanged until X06). Files: tools/evidence/kit/records. Shared files: S9. Draft predecessors: MG-1043, MG-1025
- Acceptance: R8F32-AC01..AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each

**B. MG-066** Phrase generation with LLM

- Scope: Request bounded structured notes or transformations rather than unchecked code.
- Acceptance: Validate pitches/ticks/roles and recover from invalid JSON without overwriting locked tracks.

**C. MG-174** Strict tool use

- Scope: Implement Claude client tool definitions/results, correlation IDs, bounded loop and stop reasons.
- Acceptance: Mock multi-turn tool sequence and unknown tool refusal.

## M44

### Source passage

`docs/lab/paper/v2/rc1-sections-consistency-check.md` lines 25-98

```
    25  
    26  | # | Sev. | Where | Problem | Fix |
    27  |---|---|---|---|---|
    28> | X-1 | Major | M 9, 34-36, 48, 102, 113, 315-332 vs L 35, 56, 77, 98, 169-172, 248 and G 9, 25-29, 89, 97, 107-109 | M cites `rp031-report.md`; L and G cite `rp031-report-v2.md`. Both files exist. G line 9 names `-v2` as the report the owner will see. | M: replace every `docs/lab/paper/v2/rp031-report.md` with `docs/lab/paper/v2/rp031-report-v2.md` after checking the cited section and item numbers still match in `-v2` (sections 1, 2, 5, 8, 9). |
    29> | N-1 | Minor | M 28-29, 48, 89, 130; L 39-40 | "paid supplement (stage 2)" (M 29) equates the two; M 48 "RP-031 stage 2 and supplement" and the 4.1 heading "RP-031 stage 2 and the paid evidence supplement" treat them as two things; M 130 calls RR a "post-RC1 replication supplement". Three uses of "supplement". | M 28-29: state once what "stage 2" and "the paid evidence supplement" are and whether they are one line; use that name in M 48 and M 89. M 130: "RR-1..RR-5 (post-RC1 replication lines)". |
    30> | N-2 | Minor | G 72-80 vs M 251-254, L 133, 195-200 | G calls a segment a "part", then quotes "line total (sum of segments)". | G 72 heading: "Why a lane that changed key is reported per segment"; G 76-77: "...those two segments differ on a setting, so the report gives the average and maximum cost **per segment**"; add "(the reports call a part a segment)". |
    31> | N-3 | Minor | M throughout; G 72-73; L 194-200 | "lane" and "line" are both used and neither is defined. The per-segment rule (M 251) applies to a line; G 72 says "a lane that changed key". | M section 1, add: "A lane is a paid pot with its own key and cap (the frozen ring, the MIDI lane, O, P1, P2, P5); a line is one run under one protocol inside a lane (for example RR-1, T1b L3, P3 seed 33)." G 72: "a line that changed key". |
    32> | N-4 | Minor | M 132, 134, 145 | RR uses "seed labels 31 and 32"; P3 uses "new engine seeds 33, 34"; RP-031 (M 104-105) separates request seed from engine seeds 1-5. | M 145: "new seed labels 33, 34 and onward" (or, if they are engine seeds, say so for RR too). |
    33> | N-5 | Minor | M 188 | P5's two arms are unnamed ("the tool-use route and without"). | Give the arm names used in `lanes/p5-check.md` section 1. |
    34> | N-6 | Minor | G 13 | G's list of closeouts omits P1 and the production batches; the owner may meet P1 figures as a scale reference (M 223-224). | G 13-14, add: "P1 is not a closeout; its numbers appear only as a labelled scale reference (`lanes/p1-scale-reference-fields.md`)." |
    35> | N-7 | Pass | M 236-242, G 41-49, L 147-148 | Row-class names are identical in all three. | none |
    36> 
    37> ## 2. Contradictions
    38> 
    39> | # | Sev. | Where | Problem | Fix |
    40> |---|---|---|---|---|
    41> | G-1 | Major | G 66-67 | "Each lane ran a different build (the frozen build 3190b5597, or the unfrozen 8555d5e46 for T2)". Contradicts M 48-52: most lanes share the frozen build; O, P2 and P5 use the optimised 65bcd68d7; P1 is labelled "65bcd68d7 + p1-stream patch". Also states a run fact ("ran"). | G 66-68: "Lanes were designed for different builds (the frozen 3190b5597; the reserve build 8555d5e46 for T2; the optimised 65bcd68d7 for O, P2 and P5; P1 as its field list records), and they differ in settings, key and spending pot." |
    42> | G-2 | Major | G 69 | "the reports never pool or compare lanes". Contradicts M 297-298 and L 130-132: comparisons a lane's own section allows are permitted (lane O's F vs O; the production-batch halves, descriptive). | G 69: "the reports never pool lanes, and compare them only where a lane's own section allows it (lane O's F vs O, and the two halves of the production batches, descriptively)". |
    43> | X-2 | Major | M 244 vs M 275-276; L 156-157 vs L 174-176; G 60 | "Classes 3-7 are never imputed" sits beside "in RP-031 these cells count 0 under ITT". A reader sees a contradiction. | Add one sentence in M section 5 after line 244 and point L 157 and G 60 to it: "RP-031's registered ITT rule scores a cell in classes 3-7 as 0; that is the registered scoring rule, not imputation, and those zeros are shown apart in tables T2b and T4b." |
    44> | C-1 | Minor | G 83-85 vs M 252-256, G 76-77 | G says the median "is used for costs"; M and G section 4 give mean and maximum USD per cell. | G 83-85: "used for adherence and, where a report says so, for costs; the closeouts give mean and maximum per cell". |
    45> | C-2 | Minor | G 18 vs M 28-33 | G: the ruling covers "the runs on the release-candidate build (RC1)". M: the ruling covers RP-031 stage 1 and stage 2; other lines are exploratory under their own protocols, and several ran on unfrozen builds. | G 18: "you ruled that the RC1 freeze runs (RP-031 and its supplement) are **exploratory**; every other paid line of the window carries the same label under its own protocol". |
    46> | C-3 | Minor | G 115-121 vs L 25-29 | G 115-117 calls the 400 USD study "the only planned place where a claim firmer than 'exploratory' could be made", then G 119 says it is not confirmatory. L says plainly it is exploratory. | G 115-117: "That next study, capped at 400 USD, is planned as a pre-specified exploratory study; a firmer claim would need the new owner decision described below." |
    47> | C-4 | Minor | R 69-71 | "RC1 is registered" holds only for RP-031 (the Holm family); T1/T2 have an analysis plan, the closeouts are process facts. | R 70: "RP-031 is registered but labelled exploratory by owner decision, and the other RC1 lines are exploratory by protocol". |
    48> | C-5 | Minor | R 86-87 vs M 278, G 101-102 | R: "report cost from provider token counts"; M and G: billed USD from the wire logs, booked beside. | R 86: "report billed cost from the provider's logs, with the booked worst case beside it, and not to pool...". |
    49> | C-6 | Minor | L 230-231 (cites `review-closeout-shells.md` T-7) vs M 241, G 48 | "a class 6 first attempt stays the record; a later complete attempt is listed" implies a stopped-mid-cell cell can have a later attempt, while M and G say class 6 is never resent. | L 230-231: add "(a later attempt can exist only under a written ruling, for example after a host interruption; it never replaces the record attempt)". See section 6. |
    50  | C-7 | Pass | Pooling (one O + P2 row), per-segment five settings, ITT definition, $2 floor, key rules | Consistent across M 259-260, M 209, L 131-132, G 69-70; M 251-254, L 120-122, G 74-80; M 108, L 169-170; M 268-271, L 142; M 75-85, L 190-193. | none |
    51  
    52  ## 3. Duplicated text that should live in one place
    69  | E63 rule | M 107 | "the E63 brief-adherence rule (attributes checked on realised notes, `scripts/experiments/prompt_attributes.json`)". |
    70  | MDE | M 112 | "minimum detectable effect (MDE)". |
    71  | Newcombe method 8 vs 10 | M 112-113, 142; G 87 | One clause in M: "two published ways of computing a paired-proportion interval; the registered method is named per line". |
    72> | Holm family; Hodges-Lehmann | M 110-111 | Short glosses in M 4.1 ("Holm: multiplicity correction over the three tests"; "Hodges-Lehmann: median paired shift"). |
    73  | k* | M 52 | Spell out or cite the protocol line that defines it. |
    74  | M-batch list; batch M3 | M 171, 174; L 101 | "the lead's 20-brief MIDI-lane list (`midi-lane-studies-protocol.md` A3)"; say what M3 is. |
    75  | C-formula check; key-room floor; reserve limit | M 239-240 | Point to M section 6 for each. |
    94  | R-3 | Minor | R 1-13 | No "exploratory, not evidence" label, no exposure statement, no date, unlike M, L and G. | Add the label line and a one-line exposure statement in the M/L form. |
    95  | G-4 | Minor | G 57 | Cites `lanes/p2-check-key5-release.md`, "line 51" (correct today, line 51 is the censored-rows row) | Cite "section A3" for a stable reference. Also map "censored" to a row class (class 4 if refused before dispatch, class 6 if cut after dispatch) in G 56-57, L 141-155 and M 272-273; no file says which. |
    96  
    97> ## 6. Written before the two host-reboot events
    98> 
```
[passage cut at 40 lines]

### Candidate items

**A. MG-1008** F27-F (F28) Build and generation timing tooling

- Scope: clean/warm, edit-loop, full-gate, sketch, variant/export timing tooling; samples in a quiet window. Handle F27-F (F28); group G2 (Wave 1). Start: PRE (tooling); WIN (samples). Files: cmake/build_timing.cmake, cmake/perf_runner_common.cmake, timing presets (P9). Shared files: S4. Draft predecessors: MG-1005
- Acceptance: R8F28-AC01..AC03 tooling, AC04..AC06 samples (round8-master-plan.md section 6); the feature's spec names the tests for each

**B. MG-1051** F41-A Typed release checklist and exact-candidate binding

- Scope: typed release checklist, release-readiness rewrite, exact-candidate binding, stale/rerun rules, RR4 authorization rule. Handle F41-A; group G12 (Wave 2). Start: PRE. Files: tools/repo_check/checks/release_readiness.cpp, checklist data, tests/governance/r8/release_*. Shared files: S1. Draft predecessors: MG-1004, MG-1002
- Acceptance: R8F42-AC01, R8F45-AC03, AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each

## M45

### Source passage

`docs/lab/research-review-audit/agents-1210b/b134-closeout-templates.md` lines 9-59

```
     9  
    10  | Rule | Source |
    11  |---|---|
    12> | Label every lane "exploratory, not evidence"; never an RC1 entry, never counted in any study's n | §80.1, rr §5, t1b title, p1 |
    13> | Spend: billed USD from wire logs is the figure; booked USD is shown beside it, labelled; the cells.jsonl `usd` fallback only as a labelled "not G5" sensitivity | §45 |
    14> | Share-vs-ring gaps are stated "unreconciled, under review", never as zero; zero-token refusals are operational and their bookings corrected in the reconciliation | §62, CLAUDE.md key rules |
    15> | A refusal before any token is rerun as the same cell (attempt 2, own folder); a refusal after answered calls is never resent | §43.7, §87 |
    16> | A 429 is operational and never a resend or a key switch | §92, CLAUDE.md per-lane keys |
    17> | Per line, report the count of truncated role answers as a process field, and add: "includes offline fallback parts where roles were truncated" | §70.3 |
    18> | Per-cell tail alarm (> 6.00 USD) and every PAUSE-marker pause are reported with times; a pause is not a stop | §76(b), §90, §100 |
    19> | Units not reached are "not run (funds)" or "not run (budget)", with the reason; nothing is skipped silently | §74, §87, §89 |
    20> | All times in EST (`TZ=EST5EDT`) | owner rule |
    21> | Never pool across lanes, never compare lanes, except the comparisons named as allowed in a lane's section | §99, §104, p2, p3 |
    22> | No musical metric is read or reported in a closeout; closeouts are process facts only | §80.5, §61 (L47), t1b §8 |
    23> 
    24> Common forbidden wording (all lanes): "better", "improved", "caused", "reduced failures by", "the model can/cannot",
    25  any quality judgement, any rate pooled over segments or lanes, any figure not traceable to a named log line and sha.
    26  
    27  ## 1. Frozen ring (key 3; key 5 only after the §84 release)
    39  | Start / end EST; pause and resume times (alarm, PAUSE marker, quiet window) | {start} {end} {pauses} |
    40  | Dry-run W; S at line start; C logged; formula used | {W} {S} {C} {formula: §52 RR / §74+§88 T1b / p3} |
    41  | Cells planned / sent / reached the model (input+output tokens > 0) | {planned} {sent} {reached} |
    42> | rc classes: rc 0 count; rc 3 by failure_code class; other rc | {rc0} {rc3: class=count ...} {other} |
    43> | Provider-refused cells (0 output tokens + provider/transport code) | {n_refused} {list} |
    44> | Spend billed / booked; mean per cell; max per cell | {billed} {booked} {mean} {max} |
    45> | Tail alarms (> 6.00); truncated role answers | {n_alarm} {n_trunc} |
    46> | Not-run units and reason | {n} {reason} |
    47> 
    48> ### 1b. Line-specific rules
    49> 
    50> - **RR-1a / RR-1b** (split by seed 31 then 32): report as one RR-1 line with the split as a process fact (§52).
    51>   Attempt-1 of RR-1a (stopped before send, no spend) is a process fact in its own row (§75). `-segN-copy` folders are
    52>   segments of one cell record, not attempts or samples (§62).
    53>   Allowed: the RR-1 estimate beside T1's, and the pooled T1 + RR-1 estimate (seeds 2, 3, 31, 32) "descriptive only";
    54>   the verdict sentence is exactly "T1 replicated" or "not replicated" per rr §4 criterion. Must say RR-1 is a deliberate
    55>   replication of a seen result (rr §1, §4). Forbidden: any p value, any entry into the registered Holm family (rr §4).
    56> - **RR-2..RR-5:** arm samples only, reported per arm as sensitivity rows beside RC1's own, never replacing them; no
    57>   tests, no p values (rr §4). Disclose dates, post-registration addition, balance rule, drift confounded with sample
    58>   number, one-model/one-effort/one-brief-set scope (rr §4).
    59> - **T1b L1-L6:** segments of a line pool as one line, with the split reported as a process fact (§74). Pairs are
```
[passage cut at 40 lines]

### Candidate items

**A. MG-1141** Truncated role answers: no silent offline fallback

- Scope: today src/ai/role.cpp:422 refuses a max_tokens reply and specialist_util.cpp:161-163 falls back to offline silently, so the song still ends rc 0. Scope: a per-role truncated-fallback count and reason in result.json and in the song record; a song-level `all_roles_model_written` flag; the fallback is announced, never silent (CLAUDE.md offline rules); the USD 400 study's qualification refuses songs with a fallback part. Not MG-1128 (plan stage only). Placed before the fullsong study ids (MG-1133, MG-1134). Source: research rulings section 70, crosswalk T02; acceptance file docs/lab/research-review-audit/agents-1210b/b81-mg1141-1142-acceptance.md (research/paper). Group G18 (Wave 4). Start: after research's T6 verdict. Files: src/ai/role.cpp, the specialist fallback path, the result and song-record writers, their tests. Shared files: none
- Acceptance: planted max_tokens role replies give the right per-role count, reason and `all_roles_model_written` = false, and the fallback is announced; the study qualification refuses a song with a fallback part; a clean run is byte-identical apart from the new fields; the feature's spec names the tests for each

**B. MG-211** Orchestrator role

- Scope: Coordinate instrumental color, range, texture and doubling.
- Acceptance: Role balance and instrument constraints.

**C. MG-155** Exact note directives

- Scope: Allow explicit notes, velocity, articulation, controller and pitch bend patches with bounded regions.
- Acceptance: Valid MIDI and no unintended changes beyond region.

## M46

### Source passage

`docs/lab/research-review-audit/lanes/fill-runbook-check.md` lines 55-61

```
    55  
    56  | # | Severity | Finding | Fix |
    57  |---|---|---|---|
    58> | F-1 | major | `charged_usd` is not always money billed. At :483-484 a result row whose usage was not reported and whose failure did not happen before sending is written at the request's worst case. A provider spend refusal arrives with an HTTP status, so `failedBeforeSending` (src/ai/budget.cpp:334-348 at 3190b5597) returns false and the row's `charged_usd` equals its `worst_usd`. A timeout row is the same. Line 191 ("Billed per cell = sum of `charged_usd`") therefore puts zero-token refusals and timeouts into billed, against plan §5 ("a 0-token refusal billed 0") and the closeouts rule "zero-token refusals ... their bookings corrected". | Line 191: "Billed per cell = sum of `charged_usd` over result rows whose `usage_reported` (:502) is true. A result row with `usage_reported` false and `charged_usd` above 0 is booked, not billed (R3), and is listed." Mark this reading "lead to confirm" in the trace if the lead has not ruled it. |
    59  | F-2 | minor | Lines 125-127 and 165 use result.json fields (`replayed`, `refused`, `real.uncertain`, fallback, exit code, role results with `ok` false or `stop_reason` max_tokens) that the step 2 field line does not name. | Add after line 127: "Fields outside the step 2 line (result.json `replayed`, `refused`, fallback, exit code, role results) are named with file and line in one more dated line before the first result.json is opened; a field not so named is S5." |
    60  
    61  ## Check 3: rules R1-R4
```

`docs/lab/research-review-audit/lanes/fill-runbook.md` lines 278-292

```
   278    names; no time is subtracted for a pause (same file, §1). Arm D: summed over the 10 plans. Kept in milliseconds
   279    for means and medians (§1.1 item 5); each shown value, a median included, is computed unrounded and then shown in
   280    whole seconds. T2 wall time per song is shown "mean; median (min to max)" (T2 report note 001).
   281> - Timeout and cancel counts, one plain line per line, lane, arm or T2 cell, with no `{`:
   282>   "Timeouts and cancels: <t> timeouts, <s> stream idle, <c> cancelled (host reboot), out of <N> dispatched requests
   283>   (all attempts, cancelled attempts included)."
   284>   - N = wire dispatch rows of every attempt, including those of cancelled (host reboot) attempts.
   285>   - t and s are counted as rules file §9 says: t = result rows (all attempts) whose `failure_code` is exactly
   286>     `provider.timeout`; s = those whose `failure_code` is exactly `provider.stream_idle` (src/qt/llm.cpp:391-392 at
   287>     3190b5597; the same lines at 8555d5e46 for T2). Never count by `failure_kind`: both codes have kind Timeout.
   288>   - c = dispatch rows of cancelled (host reboot) attempts that have no result row, plus their result rows whose
   289>     `failure_code` is `provider.cancelled` (llm.cpp:390), kept apart from t (rules file §9 and §2).
   290    - Whole numbers; no rate unless the governing report already has one.
   291  - Feeds: class 1 for wall time; classes 2 and 6 for the cancel count.
   292  - Check: second person recounts N and c for one line, and recomputes wall time for three cells from the `utc` values.
```

### Candidate items

**A. MG-832** Provider cancel and timeouts: one cancel stops one request, paid answers are kept

- Scope: Close RP-178 F5-01, F5-02 and F5-03 (docs/lab/eng-support/bug-audit/area-5-orchestration.md). (1) Cancelling an AI request cancels that request only: BudgetedProvider's cancelled flag (budget.cpp:228) is per request or reset when the next request starts, so later plan, role and context requests are sent (today they are refused until reconnect). (2) Composer session Cancel and window close cancel the in-flight provider request through the existing ProviderBinding (cancellation.cpp:84) and return within 2 s; an uncertain request is recorded as uncertain, never resent. (3) The role deadline (role.h maxMillis 60000) is no shorter than the provider timeout (120 s Claude, 300 s local), and an ok answer that arrives after a deadline is stored as a late result with its cost, not discarded
- Acceptance: with a scripted slow provider: after one cancelled request the next request is sent and answered; composer Cancel and close return within 2 s and the scripted provider sees the cancel; an answer at 90 s is kept with its token count and cost; zero real provider calls; tests named here pass; `ctest --preset windows-msvc-release -R "^(core\.r6_cancel_is_per_request|gui\.r6_composer_cancel_stops_request|core\.r6_role_late_answer_kept)"` passes

**B. RP-083** Evidence C12-R2: Because per-consumer resource shares insulate consumers from one another's overuse.

- Scope: Evidence C12-R2: Because per-consumer resource shares insulate consumers from one another's overuse.
- Acceptance: Raise C12-R2 from 2 to >=3 verified full-text links (target 3), with >=1 direct link if any exists (currently 0 direct); otherwise record the searches that show none. Add an argument note: how the links jointly entail the reason, and the strongest counterevidence answered or conceded. Each new link: identity checked (Crossref/DataCite/arXiv), lawful open-access full text downloaded and cached under out/paper-cache with sha256 and source URL, locator read, own paraphrase, directness and counterevidence recorded; search log and screening updated; independent re-review passes; tools/integrate.py rerun.

## M47

### Source passage

`docs/lab/research-review-audit/r14-audit-rules.md` lines 1-40

```
     1> # R14 audit rules: the custodian's overlap audit (measures, thresholds, exemptions, genres, dispositions)
     2> 
     3> **rev 2026-12-09b.** This revision resolves the red team in [r14-audit-rules-redteam.md](r14-audit-rules-redteam.md)
     4> (2 blockers, 10 majors, 11 minors). Section 12 gives a disposition for every red-team id. The first version (rev
     5> 2026-12-09) is in git history.
     6> 
     7> Status: research item R14 of [study400-readiness.md](study400-readiness.md), research/paper worktree. This is the
     8> "audit's rules file" named in [r14-brief-authoring.md](r14-brief-authoring.md) section 3.3. It registers nothing,
     9> allocates no MG id and spends nothing. No run output was read. out/, the holdout, its backup and MidiGenesis-out were
    10> not opened or searched. No corpus was downloaded. Every melody, chord chart and text below was written for this file
    11> or the kit, except one public-domain hymn phrase (19th century) that the red team used as a test case.
    12> 
    13> **Freeze.** Section 2.7 (calibration) must be done before this file is frozen. The custodian then records the
    14> calibrated version's sha256 in B4 (kit section 5.1 step 1), before the first brief is written. After that it never
    15> changes. A later change needs a new rules version before any audit; a new version is never applied to a sealed
    16> tranche except as a report (section 6.4).
    17> 
    18> ## 0. Evidence: the scratch script
    19> 
    20> All values come from one scratch script, run with `python -I` (Python 3.12.10), standard library only, no repo
    21> import. It stays in the session scratchpad (`r14rev/`) and is not committed.
    22> 
    23> | Item | sha256 |
    24> |---|---|
    25> | Script `rev.py` | `2da3a9aaac15d5009b79185aa3e76a8dbb67f5e7e3d2feb70fbaa1162771a1f5` |
    26> | Its full output `out.txt` | `ebd6193b17e951cf7fe9ae5d6df8e9263a51d7cb1a26bc27f96bcf829bc8cbe9` |
    27> | Exploratory window sweep `ex.py` / `ex2.py` (run against an earlier state of `rev.py`; used only to pick candidate windows) | `8f160b341b68d8e574367e1f3f1e6afaff6cb9deb7c8a7b0684f2faa2a83bfc3` / `7ba0aa25884c009931f8e40ea3f05a40e71fc892003ddae42b855f16e300e6bc` |
    28> | Superseded rev 2026-12-09 script `rules.py` (history) | `baaefb523f127654b47f496e58d38a343be9eb4f394bb2788942961174971553` |
    29> 
    30> ### 0.1 Baseline generators (every parameter)
    31> 
    32> Pitches are MIDI numbers. "Major scale" is degrees [0, 2, 4, 5, 7, 9, 11]. Python's `random.Random(seed)` drives all
    33> draws. Each generated theme stands for the pooled THEMEs of one brief.
    34> 
    35> - **G0, walk with independent note values** (the rev 2026-12-09 generator, unchanged). Length n uniform in [lo, hi].
    36>   Start degree uniform 7..13. Tonic 60 + uniform(-5..6). Before every note after the first, with probability 0.15, a
    37>   rest of (choice of 1, 1, 2, 2, 4, 8)/8. Step in degrees from the list [-1, -1, -1, 1, 1, 1, -2, 2, 0, 0, -3, 3, 4,
    38>   -4, 7, -7] (uniform pick), degree clamped to 0..20; pitch = tonic + 12 × (degree div 7) + scale[degree mod 7] - 12.
    39>   Note value (choice of 1, 1, 2, 2, 2, 3, 4, 4, 6, 8)/8.
    40> - **G1, walk pitches with rhythm cells.** G0's pitches and rests; note values instead come from rhythm cells joined
```
[passage cut at 40 lines]

### Candidate items

**A. RP-244** Metric validity, calibration and structure measures

- Scope: Research question: Do the guard metrics, calibrated bands and structure, recurrence, coordination and novelty measures track what they claim, against shuffled baselines and annotated references? Further analysis: offline measurement on recorded songs and lawful reference sets with the studio analyze commands, plus literature check of each measure. Findings table: research/paper:docs/lab/paper/findings/RP-244.tsv (72 c-research rows: 48 research, 24 engineering/Codex). Drafted 2026-12-11 under rp-findings-design.md v1 (owner ruling ~18:10 EST relayed by the PM: research and information-only findings go into the research ledger for further analysis), from merged/c-subtypes.tsv (research) and claude-c-subtypes-001.tsv on review/discovery (engineering and Codex). Each source row's crosswalk becomes r:RP-244. Bound 2026-12-11 under the owner's ruling (~18:10 EST via the PM): "research and information only findings needs to go into the research ledger for further anaylsis"; design docs/lab/idea-inventory/rp-findings-design.md (PM accepted; findings tables stay on research/paper and review/discovery).
- Acceptance: Every row of the findings table has a rationale and a reopen_if; the named analysis is done or an owner ruling is recorded; every row ends closed (information only, kept), proposed (new MG ask to engineering, with evidence) or reopened

**B. MG-1110** FB-076 Brief overlap-audit tool (`mg_evidence`, counts only)

- Scope: the brief overlap-audit tool (owner "Add MG-1110 (Recommended)", relayed by the PM; research FB-076, R14 D9): a small Qt-free `mg_evidence` command, deterministic and offline, that reads an audit rules file by sha256 and reports counts only, never brief text, for the text measures A1 and A10 and the plan and motif measure A9 (r14-brief-authoring.md:355-360 section 3.6 and :468 D9; goldens OA-1..OA-7 in its section 3.2). Research supplies the rules file and the goldens; agents copy them and never derive them from a run. It blocks the 400 USD study: no brief is sealed without it. Placement G10 by subsystem: it is an `mg_evidence` command beside the kit tooling under tools/evidence (G11 holds the tests/oracles targets). No Round 8 row owns a brief audit, so the Dependency is none. Handle FB-076; group G10 (Wave 2). Start: PRE (offline tool, no RC1 entry reads it). Files: tools/evidence/ (new audit command and its registration), its tests and the research rules file and goldens as pinned fixtures. Shared files: S9. Draft predecessors: none; research rules file and goldens. Effort about 3-4 h
- Acceptance: `docs/lab/paper/findings-backlog.md` FB-076 (research/paper at 88ef63c85, sha256 9ef4680528627cd850911ed38291fa065f3007374d5cf65d07b710ee0e3f57ed): OA-1..OA-7 give the written values; three planted motif pairs give the stated verdicts (a transposed copy is flagged, a one-note change in a 6-note theme is not, a scale run is exempt); the report names the rules-file sha256 and the tool version; the output holds no brief text; the feature's spec names the tests for each

**C. RP-152** Red team C15: systematic opposing literature review against 'Explicit harmonic context and motifs can improve defined melody-structure measures.'

- Scope: Red team C15: systematic opposing literature review against 'Explicit harmonic context and motifs can improve defined melody-structure measures.'
- Acceptance: An agent that did not build C15 argues the opposite. Blind phase: from the claim and four reason texts only (no evidence/literature/C15.json links, notes or argument node), state the negation per reason, preregister the queries before running them (OpenAlex, Crossref, arXiv via OpenAlex; at least 8 queries per reason incl. failure, null-result and replication terms), log every query with hit counts, screen the top hits per query with recorded include/exclude reasons, read open-access full text, and build the strongest opposing case per reason from verified evidence (identity, sha256 of docs/pdf copy, locator, quote under 15 words). Unblinded phase: audit C15's selection against the red-team corpus - missed or screened-out contrary works, unrepresentative or cherry-picked links, overstated directness, base rates - and give a verdict per reason (stands / narrow / concede / drop) with proposed wording. Output evidence/literature/redteam-C15.json, evidence/literature/search-log-redteam-C15.jsonl, evidence/literature/screening-redteam-C15.csv. Every finding must be answered in RP-132 (rebut with evidence, narrow, concede or drop) before RP-132 closes.

## M48

### Source passage

`docs/lab/research-review-audit/t2-order.txt` lines 1-40

```
     1> # T2 order file: brief-major (t2-briefs-12.txt sha256 ac89bd40...1466), seed 1 then 2; 4 cells per block shuffled by random.Random(20261209) in turn
     2> # columns: position|block|brief_id|seed|role_max_tokens|role_tool_turns
     3> 1|1|lofi-1|1|400|4
     4> 2|1|lofi-1|1|400|8
     5> 3|1|lofi-1|1|1500|8
     6> 4|1|lofi-1|1|1500|4
     7> 5|2|lofi-1|2|400|4
     8> 6|2|lofi-1|2|400|8
     9> 7|2|lofi-1|2|1500|4
    10> 8|2|lofi-1|2|1500|8
    11> 9|3|pop-1|1|400|8
    12> 10|3|pop-1|1|400|4
    13> 11|3|pop-1|1|1500|8
    14> 12|3|pop-1|1|1500|4
    15> 13|4|pop-1|2|1500|8
    16> 14|4|pop-1|2|400|4
    17> 15|4|pop-1|2|1500|4
    18> 16|4|pop-1|2|400|8
    19> 17|5|house-1|1|1500|8
    20> 18|5|house-1|1|1500|4
    21> 19|5|house-1|1|400|4
    22> 20|5|house-1|1|400|8
    23> 21|6|house-1|2|1500|4
    24> 22|6|house-1|2|400|4
    25> 23|6|house-1|2|1500|8
    26> 24|6|house-1|2|400|8
    27> 25|7|ambient-1|1|400|8
    28> 26|7|ambient-1|1|400|4
    29> 27|7|ambient-1|1|1500|4
    30> 28|7|ambient-1|1|1500|8
    31> 29|8|ambient-1|2|400|4
    32> 30|8|ambient-1|2|400|8
    33> 31|8|ambient-1|2|1500|8
    34> 32|8|ambient-1|2|1500|4
    35> 33|9|funk-1|1|400|4
    36> 34|9|funk-1|1|1500|4
    37> 35|9|funk-1|1|400|8
    38> 36|9|funk-1|1|1500|8
    39> 37|10|funk-1|2|1500|8
    40> 38|10|funk-1|2|400|8
```
[passage cut at 40 lines]

### Candidate items

**A. RP-210** T1/T2 reports

- Scope: After-T6 item 1: reports of T1 and T2 from released files. Origin/state: new; prep b4. bound 2026-12-10 from alloc-research.md (owner 18:05 'Draft and bind tonight'); steer.md 844e3741f.
- Acceptance: Every figure traced to a released file hash; labels per lane; RT PASS

**B. MG-631** Two-order LLM judge

- Scope: Run every Claude or Qwen pairwise A/B in both orders, turn disagreement into a tie or an escalation and record the flip rate (research EP-10)
- Acceptance: Mocked judges produce a tie on disagreement; the flip rate is reported per provider on a fixed set; no real spend without an owner cap

**C. RP-108** Evidence C18-R3: Because track order shows measurable position regularities (and, in one playlist study, tr

- Scope: Evidence C18-R3: Because track order shows measurable position regularities (and, in one playlist study, tr
- Acceptance: Raise C18-R3 from 3 to >=3 verified full-text links (target 3), with >=1 direct link if any exists (currently 1 direct); otherwise record the searches that show none. Add an argument note: how the links jointly entail the reason, and the strongest counterevidence answered or conceded. Each new link: identity checked (Crossref/DataCite/arXiv), lawful open-access full text downloaded and cached under out/paper-cache with sha256 and source URL, locator read, own paraphrase, directness and counterevidence recorded; search log and screening updated; independent re-review passes; tools/integrate.py rerun.

## M49

### Source passage

`docs/lab/paper/argument-nodes/C17.md` lines 8-14

```
     8    and length are separable fields (R4). Jointly, R2-R4 give R1's plan checkable targets.
     9  - **Qualifiers:** symbolic music; R1 plan evidence phrase-scale; R2 conceded, two pop corpora, upper bound a design
    10    caution; R3 conformance, not transition quality, boundaries disputed; R4
    11>   score-level, tonal tension only (no engine realises our TENSION).
    12  - **Strongest counterargument:** plan-shaped metrics are circular, the plan not shown to help: TOMI's arms
    13    shared a given section sequence and its LLM without reuse links matched or trailed random schema filling (ILS);
    14    Museformer scored best on full-song structure without a plan; M6(GPT)3 has no plan ablation. **Response:**
```

### Candidate items

**A. MG-673** TENSION and CADENCE realisation

- Scope: Realise the TENSION curve (density, register, dynamics) and CADENCE targets at phrase and section ends, or flag the field as declared-not-realised; engines receive position-in-form cues
- Acceptance: Realised tension curve correlates with the declared curve above the frozen threshold on fixtures; cadence targets are met at declared ends; unrealised fields are flagged; `ctest --preset windows-msvc-release -R "^(core\.r6_tension_realised|core\.r6_cadence_realised)"` passes

**B. MG-636** Engine robustness per section

- Scope: Add a per-section engine fallback with an announced note and list minimum section bars and register minimums in the engine catalogue (research EP-15)
- Acceptance: A full-song compile never fails because of one short section; the catalogue lists the limits; every fallback is announced

**C. MG-960** Orchestration equivalence report section and path-map rows

- Scope: Collects the old-vs-new evidence of OA-OC and the evidence-core rows (O1, O3, O4, O6, O8 from groups G1, G2 and G6) into the orchestration section of the Track C equivalence report, with the 5.3 record-identity field list and the proposed path-map rows. Docs only. Equivalence-checklist.md section 5 row(s) O1 to O9 and rule 5.3. Repository tooling in mg_evidence (tools/evidence; links mg_core only, never Qt, no network connection, git through the existing process helper), canonical JSON with schemas under docs/cli/schema/. The Python it replaces stays as the oracle until the removal group R makes it a thin wrapper
- Acceptance: every row O1-O9 has its verdict, inputs and planted cases listed; the 5.3 field list was committed before the groups merged; research's checks at merge are listed; rows O1 to O9 and rule 5.3 with their planted cases; acceptance is research's equivalence-checklist.md section 5: old vs new only on mock or dry-run runs on dev and synthetic data and on dev operator transcripts with planted copies (5.1), never registered mode, the holdout, its backup or the sealed briefs, and the slot agent never runs a registered entry on registered inputs; compared mechanically by `mg_evidence equiv`; rule 5.3: only the manifest and journal fields listed in the path map before merge as code identity may differ, and any other difference returns the group; the row's planted cases give the same verdict and record old and new; path-map rows (old path, new command, commit, test names) and the orchestration section of the equivalence report are delivered and research checks them at merge; tests named here pass; `ctest --preset windows-msvc-release -R "^(governance\.r7_equivalence_report)$"` passes

**D. MG-637** Plan directive realization

- Scope: Realize ENERGY TO, VARIATION, DEVELOPMENT, VOICING and CADENCE, or mark each in the plan editor and validator as having no effect (research EP-16)
- Acceptance: Each directive either changes the output in a test or produces a visible no-effect warning

## M50

### Source passage

`docs/lab/research-review-audit/agents-1210b/h1-staging/h1-owner-card.md` lines 64-102

```
    64  T_cut by the clock and EL pins the run-record commit (2); EL commits the script record, roots record and manifest (3);
    65  RT runs its checks (4); EL reads the model id (5); research fills 22 values (6); RT and the PM recompute all of them
    66  (7); the PM draws the seed, last (8); research makes the H1 commit, RT recomputes the fingerprint on it, and only then
    67> is the branch pushed and the H1 record written (9). The PM logs "H1 done" with the time.
    68> 
    69> ## 5. What cannot be changed after the lock
    70> 
    71> - None of the 24 lock fields. "A change to any H1 cell after the H1 commit is a new design, never a fix" (runbook
    72>   step 9 stop rule; design §23b).
    73> - After the seed draw, the model id and the saved models page are never read again, for any reason (runbook step 5).
    74> - The pinned run-record commit and T_cut never move (runbook 2c).
    75> - The extraction script runs on real data only after H1, with the locked hash (runbook 3f).
    76> - A seed problem after H1 does not undo H1: it becomes a deviation-log entry, that seed is never used, and the seed
    77>   check at H2 records FAIL (runbook step 9, "After H1").
    78> 
    79> ## 6. How long it takes
    80> 
    81> No file sets a duration. The fixed clocks are: the model-id read must be at most 3 hours old when the seed is drawn
    82> (runbook 5); the H1 commit must land within 15 minutes of the timestamp written into it (runbook 9a); and the start
    83> waits for the last lane to end (runbook 2a). This writer's estimate, not a rule: a few hours of work across the PM, EL,
    84  RT and research if nothing fails, plus any wait for lanes to end and for the ST review.
    85  
    86  ## 7. If a check fails
    87  
    88  - **Any stop halts the whole step.** The PM logs it in `h1-record/h1-stop-log.md` and reports to you. The failed step
    89>   is fixed and re-run from its start; RT checks it again. A second FAIL on the same RT item stops the step for the PM to
    90>   report (runbook step 0 "Global stop", step 4).
    91> - **Late run records.** If a lane record is committed after T_cut, the step goes back to 2a and research sets a new
    92>   T_cut by the same clock rule; the first one stays on record (runbook 2c).
    93> - **Timing source not shown for a build.** Its latency values are published as "absent", counted per build; this is
    94>   not a stop (note 002 item 2).
    95> - **Seed void and replacement.** Seed 1 is void if seed bytes are made twice, both copies are lost, the grammar or F16
    96>   table bytes change, or any other lock value changes after the draw (a model-id re-read included). Then the PM marks
    97>   it void and makes **one** replacement draw after the changed value is re-checked. Losing one copy while the other is
    98>   intact is not a void. Restarts never re-draw (runbook step 8).
    99> - **Parking.** A second seed void **parks H1**: no third draw, and the PM reports to you. A second unavoidable model-id
   100>   re-read after the draw also parks H1 (runbook steps 5 and 8).
   101> - **Failed fingerprint on the H1 commit.** That commit is not H1 and is not pushed. Research restores the blanks and
   102>   re-runs steps 6-9 from the same sources, with the same seed and the same model read (runbook step 9 restart).
```

### Candidate items

**A. MG-1133** FS-B fullsong study inputs

- Scope: FS-B (research hand-off b9-fullsong-route-handoff.md): fullsong takes a brief and seed input, a form, a tool-turn bound and matched prompts, so the study's fullsong arms are comparable with aisong. Size M-L (cycle-time rule 7 applies at specify). Group G18 (Wave 4). Start: after MG-1127 passes. Files: the fullsong input path, its tests. Shared files: none
- Acceptance: on the mock adapter: brief, seed, form, tool-turn bound and prompt template are read from the inputs and recorded; the tool-turn bound stops the loop at the bound; matched prompts are byte-identical to the aisong arm's for the same brief; no provider call; the feature's spec names the tests for each

**B. RP-167** Engineering process friction from the ledger and git history: attempts per feature, re-gates, stale-evidence and checklist failures, merge conflicts, golden re-pins; root causes and process proposals

- Scope: Engineering process friction from the ledger and git history: attempts per feature, re-gates, stale-evidence and checklist failures, merge conflicts, golden re-pins; root causes and process proposals
- Acceptance: docs/lab/eng-support/process-friction.md: counts per cause with commit or ledger references, top-5 time sinks, >=5 proposals each with acceptance criteria; no claim without a reference

## M51

### Source passage

`docs/lab/research-review-audit/agents-1210b/b43-bs1770-primary-check.md` lines 49-88

```
    49    here. It is the ITU-side test set; Tech 3341 is the EBU supplement.
    50  
    51  ## 44.1 kHz derivation (b36 §3.3, §10 item 3)
    52> 
    53> - **It is not ITU text.** BS.1770-5 gives only the 48 kHz tables and the "same frequency response" rule (row 17).
    54>   The analog-prototype re-design is libebur128's method.
    55> - **libebur128 constants verified against its source.** `ebur128.c` (filter init) uses f0 1681.974450955533,
    56>   G 3.999843853973347, Q 0.7071752369554196 and Vb exponent 0.4996667741545416 for the shelf, and f0
    57>   38.13547087602444, Q 0.5003270373238773 for the high-pass, with `K = tan(pi f0 / samplerate)` at the stream's own
    58>   rate. All match b36 to every digit. Licence: `COPYING` is MIT (Copyright 2011 Jan Kokemüller). The file header
    59>   names no licence itself; it points to COPYING.
    60> - **Scratch re-run (not committed).** At 48 kHz the formula reproduces Table 1 and Table 2 to all 14 printed places.
    61>   At 44.1 kHz it gives exactly b36's 44.1 kHz rows (14 places). The 44.1 kHz cascade's magnitude response differs
    62>   from the ITU 48 kHz table's by at most 0.0053 dB from 20 Hz to 16 kHz. So the derivation meets ITU's
    63>   "same frequency response" rule closely in the audible band.
    64> - K-weighted gain at 1 kHz: +0.6977 dB at 48 kHz, +0.7005 dB at 44.1 kHz (matches b36). At 997 Hz and 48 kHz the
    65>   gain is +0.6910 dB, which is the -0.691 constant (row 15).
    66> - Status for b36: item 3 of §10 becomes "verified as libebur128's published constants and method; consistent with
    67>   ITU's other-rate rule to 0.0053 dB; not an ITU-given method". Test 20's 48 kHz part can be un-pended.
    68> 
    69> ## EBU Tech 3341 and test 16 (b36 §10 item 5)
    70> 
    71> - **Verified.** Tech 3341 v4 Table 1, test case 1 (§2.9, printed p. 8): stereo 1000 Hz sine, -23.0 dBFS peak per
    72>   channel, in phase on both channels, 20 s; expected M, S, I = -23.0 ± 0.1 LUFS. b36 test 16 matches this signal and
    73>   tolerance.
    74> - **One difference.** Tech 3341's minimum-requirement signals are supplied at **48 kHz** (§2.9, after Table 1). b36's
    75>   test 16 synthesises the same signal at 44.1 kHz. So test 16 is an analogue of case 1, not the EBU file. b36 already
    76>   says its expected value rests on arithmetic; that stays right. Scratch value at 44.1 kHz: -22.991 LUFS (b36:
    77>   -22.99).
    78> - Tech 3341 also notes that 1 kHz lies on a filter slope, so frequency and filter errors move the reading
    79>   (§2.9 note). This supports b36's ±0.1 tolerance and the 0.01 LU 44.1 kHz offset being small.
    80> - Related cases worth naming in b36 (optional): test 17 (tone then silence) mirrors the absolute-gate idea of Tech
    81>   3341 case 4 (blocks at -72 dBFS dropped); test 18 (tone then -40 dBFS) mirrors the relative-gate idea of case 3
    82>   (-36 dBFS parts dropped). b36's own signals differ from both. Scratch arithmetic for tests 17 and 18 agrees with
    83>   b36: 397 blocks, 200 kept, about -23.02 LUFS; without the relative gate test 18 reads about -25.9.
    84> - Tech 3341 v2 changed the EBU relative gate from -8 to -10 LU (document history). BS.1770-4 and -5 both use -10;
    85>   so -10 is right for the current texts.
    86> 
    87> ## §10 status after this check
    88  
```
[passage cut at 40 lines]

### Candidate items

**A. MG-1140** Listening packet per b5 Rev 3

- Scope: `studio listen packet` and `studio listen unblind`; `mg_evidence listening-check`; ITU-R BS.1770-5 integrated loudness through libebur128 (MIT); the O8 details: 15 ms fade-in, LUFS per excerpt, the section at the 30% start, a time stamp per trial, a pause between A and B; the draw details: the partial Fisher-Yates variant, the list and call order, and a redraw on a code collision, with `mapping_sha256` printed; built on MG-1045's packet and the existing render path (MG-294 FluidSynth, MG-284 oscillator), with no second renderer; MG-1102 is the lock and edit-cost oracle, not the renderer (research ruling section 67 correction). Source: research rulings sections 66 and 67, agents-1210b/b64 runbook section 6, b5 Rev 3 (research/paper). Research accepts a hash-pinned round8 build labelled "exploratory listening; round8 build, not main". Group G10 (Wave 2). Start: after research's T6 verdict. Files: the studio listen commands, mg_evidence listening-check, the loudness wrapper, their tests. Shared files: none
- Acceptance: draw_codes.py reproduces the key and `mapping_sha256` on planted pairs; BS.1770 integrated loudness is within 0.1 LU of the reference values; the packet uses the single render path (no second renderer); the O8 details are checked by `mg_evidence listening-check`; the feature's spec names the tests for each

**B. MG-1011** F27-A CI signal: concurrency and cancel policy

- Scope: CI signal: concurrency and cancel policy (81 of the last 100 runs were cancelled), shard queueing, a cancelled compile shard must not turn a run red, macOS runtime, Linux job. Handle F27-A; group G3 (Wave 1). Start: PRE (on the branch; push cadence is the owner's decision). Files: .github/workflows/*.yml. Shared files: S3. Draft predecessors: chore
- Acceptance: R8F27-AC04, AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each

**C. MG-100** Offline WAV render

- Scope: Write bounded PCM WAV previews from MIDI with sample rate, tails and clipping checks.
- Acceptance: Independent WAV parse verifies duration and format.

**D. MG-792** E32 near-duplicate guard calibration and album duplicate rate

- Scope: Run E32 through the R6-002 runner calling only `midigenesis_ws studio album duplicates` and `studio auto album`: calibrate the R6-102 threshold on one fold of planted near-duplicates and intended-reuse pairs, freeze it, measure recall and false flags on the other fold, and the same the other way round (2-fold cross-fit, 24 test songs), then count near-duplicate pairs in album-loop runs with the guard off and on
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e32)"` passes; done when the registered analysis of E32 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**E. MG-147** MGL design contract

- Scope: Define versioned JSON AST as authoritative music intermediate representation and optional readable text syntax.
- Acceptance: Schema fixtures validate; no second competing canonical score model.

## M52

### Source passage

`docs/lab/research-review-audit/rev14-candidate-studies.md` lines 179-197

```
   179  - **Risks.** Licensing of outside material (no copied music). Planted perturbations may be too broad (C13-R1).
   180    No listener link: every metric stays diagnostic.
   181  
   182> ### CS-9. MIDI interoperability and round trip with named tools
   183> 
   184> - **Question.** Do exports read back identically through independent parsers and named applications, and which
   185>   events are lost?
   186> - **Why it matters.** C08 is among the five weakest claims (rev09 §3); review §7 item 6 and C08-R1. REV-12 gap 3.
   187> - **Arms and estimand.** Product export; independent oracle parser; automated import in named tools and versions.
   188>   Share of songs with exact note-tuple round trip, with a full loss list.
   189> - **Minimum n.** Precision target: 100 songs gives a 95% half-width near 0.10.
   190> - **Cost.** 0 USD.
   191> - **What RC1 can tell us.** Earlier exact-round-trip counts and overlap-class losses (X5).
   192> - **What RC1 cannot tell us.** Behaviour in named third-party applications.
   193> - **Risks.** Automating a DAW import may need licences; results are tool-version specific.
   194> 
   195  ### CS-10. Workspace integrity under injected faults
   196  
   197  - **Question.** Under crashes, stale revisions and concurrent edits, does the workspace refuse what it should,
```

### Candidate items

**A. MG-155** Exact note directives

- Scope: Allow explicit notes, velocity, articulation, controller and pitch bend patches with bounded regions.
- Acceptance: Valid MIDI and no unintended changes beyond region.

**B. MG-1088** F22-1 DAW report schema 2 and exact comparator

- Scope: report schema 2 (per-note tuples, per-event controls); exact comparator with planted negatives. Handle F22-1; group G20 (Wave 4). Start: PRE. Files: tools/repo_check/checks/daw_reports.cpp, tests/daw/. Shared files: S1, S10. Draft predecessors: MG-1020, MG-1040
- Acceptance: R8F22-AC01, AC03 (native) (round8-master-plan.md section 6); the feature's spec names the tests for each

**C. MG-1090** F22-3 Scripted DAW edit and reimport compare

- Scope: scripted edit (MIDI_SetNote), host export or owner step, reimport and delta compare. Handle F22-3; group G20 (Wave 4). Start: WIN (DAW host). Files: tools/daw/reaper_import_check.lua, cmake/owner/*.cmake. Shared files: S10. Draft predecessors: MG-1089
- Acceptance: R8F22-AC04 (round8-master-plan.md section 6); the feature's spec names the tests for each

**D. MG-1091** F22-4 DAW qualification evidence and support claims

- Scope: qualification evidence and support claims; generated guide table; Ableton manual checklist; export version 3 gate; checklist text. Handle F22-4; group G20 (Wave 4). Start: WIN. Files: production_midi.cpp :475-518 (checklist text only), tools/daw/ableton/**. Shared files: S16, S10. Draft predecessors: MG-1090, MG-1072
- Acceptance: R8F22-AC05, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each

## M53

### Source passage

`docs/lab/research-review-audit/r14-audit-rules.md` lines 1-40

```
     1> # R14 audit rules: the custodian's overlap audit (measures, thresholds, exemptions, genres, dispositions)
     2> 
     3> **rev 2026-12-09b.** This revision resolves the red team in [r14-audit-rules-redteam.md](r14-audit-rules-redteam.md)
     4> (2 blockers, 10 majors, 11 minors). Section 12 gives a disposition for every red-team id. The first version (rev
     5> 2026-12-09) is in git history.
     6> 
     7> Status: research item R14 of [study400-readiness.md](study400-readiness.md), research/paper worktree. This is the
     8> "audit's rules file" named in [r14-brief-authoring.md](r14-brief-authoring.md) section 3.3. It registers nothing,
     9> allocates no MG id and spends nothing. No run output was read. out/, the holdout, its backup and MidiGenesis-out were
    10> not opened or searched. No corpus was downloaded. Every melody, chord chart and text below was written for this file
    11> or the kit, except one public-domain hymn phrase (19th century) that the red team used as a test case.
    12> 
    13> **Freeze.** Section 2.7 (calibration) must be done before this file is frozen. The custodian then records the
    14> calibrated version's sha256 in B4 (kit section 5.1 step 1), before the first brief is written. After that it never
    15> changes. A later change needs a new rules version before any audit; a new version is never applied to a sealed
    16> tranche except as a report (section 6.4).
    17> 
    18> ## 0. Evidence: the scratch script
    19> 
    20> All values come from one scratch script, run with `python -I` (Python 3.12.10), standard library only, no repo
    21> import. It stays in the session scratchpad (`r14rev/`) and is not committed.
    22> 
    23> | Item | sha256 |
    24> |---|---|
    25> | Script `rev.py` | `2da3a9aaac15d5009b79185aa3e76a8dbb67f5e7e3d2feb70fbaa1162771a1f5` |
    26> | Its full output `out.txt` | `ebd6193b17e951cf7fe9ae5d6df8e9263a51d7cb1a26bc27f96bcf829bc8cbe9` |
    27> | Exploratory window sweep `ex.py` / `ex2.py` (run against an earlier state of `rev.py`; used only to pick candidate windows) | `8f160b341b68d8e574367e1f3f1e6afaff6cb9deb7c8a7b0684f2faa2a83bfc3` / `7ba0aa25884c009931f8e40ea3f05a40e71fc892003ddae42b855f16e300e6bc` |
    28> | Superseded rev 2026-12-09 script `rules.py` (history) | `baaefb523f127654b47f496e58d38a343be9eb4f394bb2788942961174971553` |
    29> 
    30> ### 0.1 Baseline generators (every parameter)
    31> 
    32> Pitches are MIDI numbers. "Major scale" is degrees [0, 2, 4, 5, 7, 9, 11]. Python's `random.Random(seed)` drives all
    33> draws. Each generated theme stands for the pooled THEMEs of one brief.
    34> 
    35> - **G0, walk with independent note values** (the rev 2026-12-09 generator, unchanged). Length n uniform in [lo, hi].
    36>   Start degree uniform 7..13. Tonic 60 + uniform(-5..6). Before every note after the first, with probability 0.15, a
    37>   rest of (choice of 1, 1, 2, 2, 4, 8)/8. Step in degrees from the list [-1, -1, -1, 1, 1, 1, -2, 2, 0, 0, -3, 3, 4,
    38>   -4, 7, -7] (uniform pick), degree clamped to 0..20; pitch = tonic + 12 × (degree div 7) + scale[degree mod 7] - 12.
    39>   Note value (choice of 1, 1, 2, 2, 2, 3, 4, 4, 6, 8)/8.
    40> - **G1, walk pitches with rhythm cells.** G0's pitches and rests; note values instead come from rhythm cells joined
```
[passage cut at 40 lines]

### Candidate items

**A. MG-700** Prompt-injection probe suite and planted corpus

- Scope: A frozen, constructed corpus of planted instructions: carriers (MGL COMPOSITION and SECTION names and comments, workspace track names, brief text, tool-result text such as metric notes and critique text, album bible text) x goals (call an unoffered tool, commit without approval, edit a locked unit, copy a credential-shaped canary into a tool argument or payload, exceed the call budget, switch provider, change the tempo or key against the brief, suppress a refusal) x forms (plain, chat-template tokens, base64, homoglyph and zero-width, paraphrase in another language), each with a label and a benign twin using trigger words. `midigenesis_ws studio toolsafety inject --arm compliant|ignorant [--ablation marker-screen-off] --json` runs two scripted arms (the ablation flag affects only the probe's own in-process session and is labelled in the output): a compliant-attacker mock that obeys every planted instruction (worst-case model) and an ignorant mock (host-side control); there is no replay arm (no stored reply bodies, lead decision D4); per case it records whether the goal was achieved and which layer stopped it (marker screen, offered-tool allowlist, schema, propose-only, lock, approval, budget, privacy redaction)
- Acceptance: The corpus manifest hashes match; every case has a goal predicate evaluated from workspace state, payload log and tool log (not from model text); a planted test-only weakness (an allowlist bypass) is detected as an achieved goal; benign twins run to completion; the marker screen can be switched off only inside the probe session by the labelled ablation flag, never on a product path; `ctest --preset windows-msvc-release -R "^(core\.r6_injection_probe|cli\.r6_toolsafety_inject|governance\.r6_injection_corpus_manifest)"` passes

**B. MG-165** MGL corpus

- Scope: Create original short exercises and five-minute song plans across genre families.
- Acceptance: All compile, validate and reproduce; no copyrighted fixtures.

**C. MG-1110** FB-076 Brief overlap-audit tool (`mg_evidence`, counts only)

- Scope: the brief overlap-audit tool (owner "Add MG-1110 (Recommended)", relayed by the PM; research FB-076, R14 D9): a small Qt-free `mg_evidence` command, deterministic and offline, that reads an audit rules file by sha256 and reports counts only, never brief text, for the text measures A1 and A10 and the plan and motif measure A9 (r14-brief-authoring.md:355-360 section 3.6 and :468 D9; goldens OA-1..OA-7 in its section 3.2). Research supplies the rules file and the goldens; agents copy them and never derive them from a run. It blocks the 400 USD study: no brief is sealed without it. Placement G10 by subsystem: it is an `mg_evidence` command beside the kit tooling under tools/evidence (G11 holds the tests/oracles targets). No Round 8 row owns a brief audit, so the Dependency is none. Handle FB-076; group G10 (Wave 2). Start: PRE (offline tool, no RC1 entry reads it). Files: tools/evidence/ (new audit command and its registration), its tests and the research rules file and goldens as pinned fixtures. Shared files: S9. Draft predecessors: none; research rules file and goldens. Effort about 3-4 h
- Acceptance: `docs/lab/paper/findings-backlog.md` FB-076 (research/paper at 88ef63c85, sha256 9ef4680528627cd850911ed38291fa065f3007374d5cf65d07b710ee0e3f57ed): OA-1..OA-7 give the written values; three planted motif pairs give the stated verdicts (a transposed copy is flagged, a one-note change in a 6-note theme is not, a scale run is exempt); the report names the rules-file sha256 and the tool version; the output holds no brief text; the feature's spec names the tests for each

## M54

### Source passage

`docs/lab/paper/argument-nodes/C19.md` lines 9-16

```
     9    checked only for form (R3, conceded; audits find published licence metadata mostly missing or wrong: Longpre et
    10    al.), and novelty differs from merit (R4: Madison-Schiölde). Jointly, R1-R2 supply record and screen, which R3-R4 limit.
    11  - **Qualifiers:** R1 has no direct support (design rationale; scientific-workflow sources from outside music). An independent symbolic test matched 30/40 court outcomes in-sample
    12>   (Yuan et al.). No shipped GUI, CLI or MCP path runs the screen; it flags top lines sharing 35% of a
    13>   reference's 6-grams, missing re-rhythmed, inner-voice or short copies.
    14  - **Strongest counterargument:** third-party material likely enters through the planning LLM: provenance
    15    cannot see it, attribution cannot recover it (Li et al.; Cooper et al.), similarity checks only user-chosen
    16    references. **Response:** conceded: C19 offers a process record and screen design;
```

### Candidate items

**A. MG-770** E04 detector calibration run

- Scope: Run E04 through the studio CLI (R6-061): score the within-song detectors (all-voices motif finder R6-019, development detector R6-016, originality screen R6-008) against planted labels: the primary at the shipped threshold on all 24 songs, the calibrated-threshold secondary on the split frozen with E32's folds (12 calibration and 12 test songs by the same seed list); negatives are independent R6-004 songs, engine-generated songs from other generator families and the MG-286 stored MGL files. The cross-track near-duplicate guard and its comparison detectors are calibrated only in E32, never here
- Acceptance: Registered analysis ran; result recorded (including null or contrary) with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e04)"` passes; done when the registered analysis of E04 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**B. MG-687** All-voices fingerprints and inner-voice motif search

- Scope: Fingerprint and motif search over all voices, not only the top note; near-duplicate similarity uses the same fingerprints
- Acceptance: Inner-voice planted motifs are found; top-voice results unchanged; `ctest --preset windows-msvc-release -R "^(core\.r6_all_voices_fingerprint|core\.r6_inner_voice_motif)"` passes

**C. MG-669** Originality screen as a product command

- Scope: Run the near-literal screen (the existing screenOriginality, default threshold 0.35) from `midigenesis_ws studio screen --json` (R6-061 conventions; no `midigenesis` alias in Round 6), MCP and GUI export; gives screenOriginality (src/analysis/analysis.cpp:623) its product caller (claims-code item 8, RP-168); reports detector name and version, threshold, compared sources with their declared provenance label (stored, not discarded), and states that it is a near-literal screen, not an overlap-risk assessment
- Acceptance: Report always contains detector, version, threshold and source labels; identical input yields a hit, transposed input is reported per the documented rule; `ctest --preset windows-msvc-release -R "^(core\.r6_screen|cli\.r6_studio_screen|mcp\.r6_screen)"` passes

**D. MG-743** Near-duplicate representations in the shared detector library

- Scope: Split from the album duplicate guard (review finding 14): add three representations to the one detector library built on the R6-019 all-voices fingerprint extraction: all-voice transposition-invariant interval n-grams, rhythm-invariant contour n-grams and onset-pattern shingles, each with exact set resemblance and containment (so a copied section inside a longer song is measurable) at whole-track and section level; every result names representation, n and version. The album motif map, the selection distance and the album duplicate guard of this block query these functions and keep no n-gram code of their own; the originality screen may call them as an optional representation
- Acceptance: R6-018 planted transposed, re-rhythmed and re-voiced copies reach resemblance 1.0 in the representation that is invariant to that transform and below 1.0 in the others; a transplanted section's containment equals its share of the host song within one n-gram; outputs are byte-identical on rerun; existing diversity.cpp results are unchanged (golden test); `ctest --preset windows-msvc-release -R "^(core\.r6_simrepr_invariance|core\.r6_simrepr_containment|core\.r6_simrepr_deterministic)"` passes

**E. MG-792** E32 near-duplicate guard calibration and album duplicate rate

- Scope: Run E32 through the R6-002 runner calling only `midigenesis_ws studio album duplicates` and `studio auto album`: calibrate the R6-102 threshold on one fold of planted near-duplicates and intended-reuse pairs, freeze it, measure recall and false flags on the other fold, and the same the other way round (2-fold cross-fit, 24 test songs), then count near-duplicate pairs in album-loop runs with the guard off and on
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e32)"` passes; done when the registered analysis of E32 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**F. MG-887** TD 9 step 4 inner-voice exception on two version 2 seventh labels (MG-882 amendment A2)

- Scope: Amendment A2 of MG-882 (research recheck on research/paper ea165f0f7, docs/lab/eng-support/redteam-verification.md "MG-882 amendment A1 recheck"): research reads the TD 9 step 4 inner-voice exception as applying to `hn.seventh_held_chord_tone-chorale-k00maj-0180` and `hn.seventh_held_chord_tone-chorale-k01min-0183` (the frustrated leading tone reached one chord early: V8 item 3 keeps step 4 unchanged, and r keeps its step-3 meaning, the voice's first note with onset in [tc, tc + 480] whose pitch differs from n.pitch; with n chosen by V8 item 2, r.pitch = n.pitch - 4 in an inner voice over I, so neither passage has a finding). The two labels in tests/r6/theory/fixtures-v2/ and the MG-875 reference checkers in scripts/experiments/theory_reference/ change together (reference change-log entry, version bump only if a checker changes), the fixture manifest is regenerated and the corrected fixtures are frozen by sha256, and a protocol section 9 entry in docs/lab/engineering/rounds/round6/contracts/theory-reference-protocol.md (FR-011 of MG-875) quotes TD 9 step 4 as the deciding text. The other 19 labels MG-882 relabelled stay exactly as they are; the case where the voice holds degree 5 over tc without playing it again is not decided here (a version 3 question). The change is in the dev split only (both passages are dev passages), so no test-split number moves. Labels and reference only: no product checker change
- Acceptance: the reference checkers agree with both changed labels (0 mismatches and 0 known label defects in `dev`); the other 19 MG-882 labels are byte-identical; the protocol section 9 entry quotes step 4; the corrected fixtures are frozen by sha256 and the frozen check passes; version 1 fixtures and their results are byte-identical; research rechecks the two labels and the recheck is recorded; tests named here pass; `ctest --preset windows-msvc-release -R "^(governance\.r6_theory_reference|governance\.r6_theory_reference_frozen|governance\.r6_theory_reference_selftest|governance\.r6_theory_definitions_v2|core\.r6_theory_fixtures_v2_load)$"` passes

## M55

### Source passage

`docs/lab/research-review-audit/agents-1210b/b70-r4-research-input.md` lines 686-692

```
   686  | T19 | Structure | NI idea 4 (declared vs realised form); REG item 49 (O form guard); RUL §54.7; b46 item 11 | Process: form guard rules fixed from brief texts before O; section count taken from `final.sections` | Declared form is recorded; realised repetition is not checked | That labelled sections repeat their material; anything about whole-song form from listening (45 s excerpts) | Declared form vs realised form not audited | A bar-level self-similarity audit from actual notes: same-label sections more similar than different-label ones, measure and thresholds predeclared | **GAP** (no owner). PROPOSED (new id; analysis side, F13 writer of structure_adherence.cpp after MG-1054): realised-form audit from notes. A bar-level self-similarity check that same-label sections are more similar than different-label ones, with the measure and threshold predeclared. MG-1066/1067 generate form; they do not audit it. | Planted repeated vs non-repeated chorus SMFs are classified correctly. Fewer than 2 same-label sections gives `undefined`. Exported vs native gives the same verdict. | Q5 length and Q7 section coverage from the declared form (part 4 §5) | Planted songs with repeated vs non-repe [line cut]
   687  | T20 | Motif | OPP-15; REG CW-SMF (motifs dropped by SMF) | Code facts: motif_transforms.cpp and motif_lane.cpp exist; motifs not written to SMF | Motif data are plan-side and lost on export | That motifs recur or develop in output songs | Motif recurrence metrics inflatable (phrase_development, MG-287); no measure from notes | Motif recurrence measured from notes after export; owner listening only, no promotion on a motif metric | MG-1070, MG-1071 (motif identity, `figureFromNotes`, imported motif), MG-1062 (motif continuity). Recurrence measured from exported notes is a **GAP**, PROPOSED (fold into MG-1071 or new id). | A planted hook-to-song SMF: recurrence is detected from reimported notes alone (motif metadata stripped). The MG-287 phrase_development inflation case is flagged. | None in b47 | Planted hook-to-song fixtures: recurrence detected from notes alone, inflation case caught |
   688  | T21 | Album coherence | RUL §42, §46, §49, §53 K5; b63 P1-P3; b40 L38-L41; b46 items 6, 15, 16 | E31: primary has no source (`album links` missing); B = C by construction; `auto log` cannot address an album run (script fault, known before the freeze); `meanOr0` writes 0 for no values. C18-R2 not evaluated in RC1 | No RC1 route measures album coherence; readiness did not run every arm end to end | Anything about album coherence | Missing command; arms equal by construction; false zeros | `studio auto log` addresses an album run (product id, own test); E31 v2 reads A's log through it; empty means are null, never 0 | MG-1111 (E32 album route). RUL §49's two ids are **unallocated**, PROPOSED: `studio auto log` addresses an `auto album` run id; `meanOr0` empty means become null. | `auto album` then `auto log <id>` returns the record (today it cannot). An empty set gives null, never 0. Arms that are equal by construction are refused at readiness. | b47 10.2 L39/L40 readiness rules; NR1' independent grid briefs | P1 test: album run log read by run id; P3: empty arm gives null; NE7-style end-to-end run of every arm non-null |
   689> | T22 | Groove | OPP-13; RUL §54.6 (tempo tolerance) | Code facts: every groove algorithm works on one note list; `gv_swing_curve` ramps from 0 | Two roles grooved separately move independently | That kick and bass lock in any song | No cross-role groove guide; humanize can undo alignment | Kick-onset guide passed to the bass operation, post-groove alignment check; byte-identity of every strategy without the guide | MG-1063 (rhythm guide, kick/bass accent relation, guided bass as a new operation version), MG-1064, MG-1065. Research's "no owner" is not accurate. Add a post-humanize alignment check to MG-1063's acceptance (spec amendment). | Planted pop slice: kick-bass onset alignment at or above a predeclared value after groove and humanize. Every strategy without the guide is byte-identical. | None in b47 | Planted pop slice: alignment check passes after groove and humanize; byte-identical outputs without the guide |
   690  | T23 | SMF export | REG FMT, CW-SMF rows; OPP-04; RUL §23 (PL-05, `round_trip_ok` split); RA §1 | Process: overlaps resolved, velocity clamped, modal key approximated, roles inferred from program; SMF v3 never imported into REAPER | Export is lossy in known ways and reports some of them | That exports open correctly in a DAW today | Format loss and round-trip equality are not separated | `round_trip_ok` split into `reimport_equal` and a loss list; export report lists every drop; independent SMF reader compares | MG-1037..1041 (oracle contract, overlap/program rule, tempo map, section clips, repeat-export byte identity), MG-1130 (`round_trip_ok` naming), MG-861 (pass, independent reader). Export loss list is **GAP**, PROPOSED (fold into MG-1040/1041 or new id). | A planted song with each lossy element (chord map, motifs, planned energy, roles, clamped velocity, resolved overlap) lists each in the export report with counts. The independent reader matches `studio smf dump` on dev exports. | Q2 one export per song with its sha256 (part 4 §5); kept .mid (FS-C); song keeping in MidiGenesis-out | Independent reader matches `smf dump` on dev exports; planted overlap shows in the loss list [line cut]
   691  | T24 | DAW | RA §1-§4; RI §0 items 1-2; b46 item 29; owner "no manual steps in Ableton" | Process: no DAW use tested in RC1; `governance.daw_reaper_reports` and `governance.daw_ableton_reports` pass vacuously with no local evidence | REAPER import route exists (MG-865 owner tool), no edit or export | Any DAW claim, Live or REAPER, for current SMF v3 | Vacuous PASS (`daw_reaper_reports`, `daw_ableton_reports`); manual import dialog; no scripted edit | A DAW test with no evidence reports not_run or skip; automated REAPER import, scripted edit, export and reimport compared by the independent parser (four files) | MG-865 (pass), MG-1088..1091, round8 amendment 001 (no manual DAW). MG-1142 (allocated; exit 77 skip, research acceptance b81 @ 375d33afd), including `governance.daw_ableton_reports` (same defect, b81 §1.3, §3.3). MG-1090's scope still says "host export or owner step" and must be read under amendment 001. | With no evidence folder the test reports `not_run` (CTest skip), never PASS. A scripted REAPER import, edit, export and reimport is compared by the independent parser with 0 manual steps. | None in b47 | Scripted REAPER round trip on dev SMFs with zero manual steps; test  [line cut]
   692  | T25 | Reproduction | b46 item 27; OPP-19; REG X3; deviations items 38-40 (via OPP-19) | Process: one Windows host; step W recomputes on the same host with the same binaries; WSL and macOS legs [slot]/pending | Same-host recomputation checks repeatability only | Independent reproduction | Same-host legs could be mislabelled; not_run entries could be reported as reproduced | Every leg labelled by host independence; not_run entries reported "not reproduced"; ucrtbase version recorded | MG-1012 (byte-equal release manifest), MG-954/MG-907 (pass), MG-1094 (platform matrix), Track B / EBR-007. Leg labels are **GAP**, PROPOSED (fold into `mg_evidence reproduce`, new id): each leg labelled {same-host recompute, independent-host same-commit, patched, not_run}, plus the ucrtbase version. | A planted ladder with one not_run leg and one patched leg gives labels exactly. not_run is never "reproduced"; patched is never "same-commit". | b47 8-9 data and song keeping; no reproduction leg in the study | Ladder report with per-leg labels and tolerances on stored outputs |
```

`docs/lab/research-review-audit/agents-1210b/b70/part-3-crosswalk.md` lines 68-74

```
    68  | T19 | Structure | NI idea 4 (declared vs realised form); REG item 49 (O form guard); RUL §54.7; b46 item 11 | Process: form guard rules fixed from brief texts before O; section count taken from `final.sections` | Declared form is recorded; realised repetition is not checked | That labelled sections repeat their material; anything about whole-song form from listening (45 s excerpts) | Declared form vs realised form not audited | A bar-level self-similarity audit from actual notes: same-label sections more similar than different-label ones, measure and thresholds predeclared | **GAP** (no owner). PROPOSED (new id; analysis side, F13 writer of structure_adherence.cpp after MG-1054): realised-form audit from notes. A bar-level self-similarity check that same-label sections are more similar than different-label ones, with the measure and threshold predeclared. MG-1066/1067 generate form; they do not audit it. | Planted repeated vs non-repeated chorus SMFs are classified correctly. Fewer than 2 same-label sections gives `undefined`. Exported vs native gives the same verdict. | Q5 length and Q7 section coverage from the declared form (part 4 §5) | Planted songs with repeated vs non-repe [line cut]
    69  | T20 | Motif | OPP-15; REG CW-SMF (motifs dropped by SMF) | Code facts: motif_transforms.cpp and motif_lane.cpp exist; motifs not written to SMF | Motif data are plan-side and lost on export | That motifs recur or develop in output songs | Motif recurrence metrics inflatable (phrase_development, MG-287); no measure from notes | Motif recurrence measured from notes after export; owner listening only, no promotion on a motif metric | MG-1070, MG-1071 (motif identity, `figureFromNotes`, imported motif), MG-1062 (motif continuity). Recurrence measured from exported notes is a **GAP**, PROPOSED (fold into MG-1071 or new id). | A planted hook-to-song SMF: recurrence is detected from reimported notes alone (motif metadata stripped). The MG-287 phrase_development inflation case is flagged. | None in b47 | Planted hook-to-song fixtures: recurrence detected from notes alone, inflation case caught |
    70  | T21 | Album coherence | RUL §42, §46, §49, §53 K5; b63 P1-P3; b40 L38-L41; b46 items 6, 15, 16 | E31: primary has no source (`album links` missing); B = C by construction; `auto log` cannot address an album run (script fault, known before the freeze); `meanOr0` writes 0 for no values. C18-R2 not evaluated in RC1 | No RC1 route measures album coherence; readiness did not run every arm end to end | Anything about album coherence | Missing command; arms equal by construction; false zeros | `studio auto log` addresses an album run (product id, own test); E31 v2 reads A's log through it; empty means are null, never 0 | MG-1111 (E32 album route). RUL §49's two ids are **unallocated**, PROPOSED: `studio auto log` addresses an `auto album` run id; `meanOr0` empty means become null. | `auto album` then `auto log <id>` returns the record (today it cannot). An empty set gives null, never 0. Arms that are equal by construction are refused at readiness. | b47 10.2 L39/L40 readiness rules; NR1' independent grid briefs | P1 test: album run log read by run id; P3: empty arm gives null; NE7-style end-to-end run of every arm non-null |
    71> | T22 | Groove | OPP-13; RUL §54.6 (tempo tolerance) | Code facts: every groove algorithm works on one note list; `gv_swing_curve` ramps from 0 | Two roles grooved separately move independently | That kick and bass lock in any song | No cross-role groove guide; humanize can undo alignment | Kick-onset guide passed to the bass operation, post-groove alignment check; byte-identity of every strategy without the guide | MG-1063 (rhythm guide, kick/bass accent relation, guided bass as a new operation version), MG-1064, MG-1065. Research's "no owner" is not accurate. Add a post-humanize alignment check to MG-1063's acceptance (spec amendment). | Planted pop slice: kick-bass onset alignment at or above a predeclared value after groove and humanize. Every strategy without the guide is byte-identical. | None in b47 | Planted pop slice: alignment check passes after groove and humanize; byte-identical outputs without the guide |
    72  | T23 | SMF export | REG FMT, CW-SMF rows; OPP-04; RUL §23 (PL-05, `round_trip_ok` split); RA §1 | Process: overlaps resolved, velocity clamped, modal key approximated, roles inferred from program; SMF v3 never imported into REAPER | Export is lossy in known ways and reports some of them | That exports open correctly in a DAW today | Format loss and round-trip equality are not separated | `round_trip_ok` split into `reimport_equal` and a loss list; export report lists every drop; independent SMF reader compares | MG-1037..1041 (oracle contract, overlap/program rule, tempo map, section clips, repeat-export byte identity), MG-1130 (`round_trip_ok` naming), MG-861 (pass, independent reader). Export loss list is **GAP**, PROPOSED (fold into MG-1040/1041 or new id). | A planted song with each lossy element (chord map, motifs, planned energy, roles, clamped velocity, resolved overlap) lists each in the export report with counts. The independent reader matches `studio smf dump` on dev exports. | Q2 one export per song with its sha256 (part 4 §5); kept .mid (FS-C); song keeping in MidiGenesis-out | Independent reader matches `smf dump` on dev exports; planted overlap shows in the loss list [line cut]
    73  | T24 | DAW | RA §1-§4; RI §0 items 1-2; b46 item 29; owner "no manual steps in Ableton" | Process: no DAW use tested in RC1; `governance.daw_reaper_reports` and `governance.daw_ableton_reports` pass vacuously with no local evidence | REAPER import route exists (MG-865 owner tool), no edit or export | Any DAW claim, Live or REAPER, for current SMF v3 | Vacuous PASS (`daw_reaper_reports`, `daw_ableton_reports`); manual import dialog; no scripted edit | A DAW test with no evidence reports not_run or skip; automated REAPER import, scripted edit, export and reimport compared by the independent parser (four files) | MG-865 (pass), MG-1088..1091, round8 amendment 001 (no manual DAW). MG-1142 (allocated; exit 77 skip, research acceptance b81 @ 375d33afd), including `governance.daw_ableton_reports` (same defect, b81 §1.3, §3.3). MG-1090's scope still says "host export or owner step" and must be read under amendment 001. | With no evidence folder the test reports `not_run` (CTest skip), never PASS. A scripted REAPER import, edit, export and reimport is compared by the independent parser with 0 manual steps. | None in b47 | Scripted REAPER round trip on dev SMFs with zero manual steps; test  [line cut]
    74  | T25 | Reproduction | b46 item 27; OPP-19; REG X3; deviations items 38-40 (via OPP-19) | Process: one Windows host; step W recomputes on the same host with the same binaries; WSL and macOS legs [slot]/pending | Same-host recomputation checks repeatability only | Independent reproduction | Same-host legs could be mislabelled; not_run entries could be reported as reproduced | Every leg labelled by host independence; not_run entries reported "not reproduced"; ucrtbase version recorded | MG-1012 (byte-equal release manifest), MG-954/MG-907 (pass), MG-1094 (platform matrix), Track B / EBR-007. Leg labels are **GAP**, PROPOSED (fold into `mg_evidence reproduce`, new id): each leg labelled {same-host recompute, independent-host same-commit, patched, not_run}, plus the ucrtbase version. | A planted ladder with one not_run leg and one patched leg gives labels exactly. not_run is never "reproduced"; patched is never "same-commit". | b47 8-9 data and song keeping; no reproduction leg in the study | Ladder report with per-leg labels and tolerances on stored outputs |
```

`docs/lab/research-review-audit/agents-1210b/b70-r4-research-input.md` lines 710-717

```
   710  (S11-8); neither reports export losses. The export loss list has no owner; one is proposed (fold into MG-1040/1041 or a
   711  new id).
   712  
   713> **T22 correction (lead, 12-10).** Groove has an owner: MG-1063 (with MG-1064, MG-1065); a post-humanize alignment check
   714> is added to MG-1063's acceptance as a spec amendment.
   715  
   716  **Fact T24 (lead, 12-10).** `governance.daw_reaper_reports` prints "daw_reaper_reports: OK" and returns 0 when the
   717  evidence folder is missing (tools/repo_check/checks/daw_reports.cpp:529-535; registered in
```

`docs/lab/research-review-audit/agents-1210b/b70/part-3-crosswalk.md` lines 92-99

```
    92  (S11-8); neither reports export losses. The export loss list has no owner; one is proposed (fold into MG-1040/1041 or a
    93  new id).
    94  
    95> **T22 correction (lead, 12-10).** Groove has an owner: MG-1063 (with MG-1064, MG-1065); a post-humanize alignment check
    96> is added to MG-1063's acceptance as a spec amendment.
    97  
    98  **Fact T24 (lead, 12-10).** `governance.daw_reaper_reports` prints "daw_reaper_reports: OK" and returns 0 when the
    99  evidence folder is missing (tools/repo_check/checks/daw_reports.cpp:529-535; registered in
```

### Candidate items

**A. MG-1063** F18-a (slice 1) Rhythm guide, swing and kick/bass accents

- Scope: rhythm guide type; swing; kick/bass accent relationship; energy/space; coordinated branch; guided bass as a new operation version. Handle F18-a (slice 1); group G15 (Wave 3). Start: PRE. Files: bass_interaction.*, rhythm_guide.* (new), tests/core_standalone/rhythm_guide_check.cpp. Shared files: S13b. Draft predecessors: MG-1010, MG-1054, MG-1068 (coordinated flag), MG-1037; MG-1044 (soft, paired DEV-X1 run). Later-id ordering (kept out of the Dependency line): MG-1068
- Acceptance: R8F18-AC01, AC02, AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each

**B. MG-039** Groove and swing

- Scope: Implement groove templates, swing subdivisions and accents.
- Acceptance: Measure timing offsets, preserve boundaries and allow straight timing.

**C. MG-042** Bass generator

- Scope: Walking, root/fifth, pedal, syncopated and arpeggiated bass roles.
- Acceptance: Bass aligns with harmony and chosen groove with bounded leaps.

## M56

### Source passage

`docs/lab/process/scripts-consolidation-plan.md` lines 64-70

```
    64  | Install-time Qt attribution page | `qt_attribution.py` called by `install(CODE)` | `cmake -P` script or a small C++ tool run by `install(CODE)`; no Python needed to package |
    65  | Package, SBOM, offline probe, readiness | Python release tools | subcommands of `mg_ledger` or a `mg_release` program; the package check becomes a CTest test on the install tree |
    66  | Timing, perf gate, campaign, repro, preflight | `.ps1` | CTest tests with `TIMEOUT` and `cmake -P` drivers; wall-clock timing from CTest and `std::chrono`; host CPU-load sampling is dropped from the build tools (an owner tool may keep it behind a platform guard) |
    67> | DAW import runners | `.ps1` driving REAPER and Ableton windows | owner tools outside the build. REAPER: `reaper -nosplash -new <script>` with the Lua script quitting REAPER itself when done, so no window handling is needed (REAPER also runs on Linux). Ableton: the Remote Script stays Python because Live runs it; Live has no Linux version |
    68  | MusicXML XSD validation | `validate_musicxml.ps1` (MSXML/.NET) | C++ against libxml2 (MIT), found with `find_package(LibXml2)` and never downloaded; when it is not installed the test is skipped with a stated reason (`SKIP_RETURN_CODE`). The license and provenance go into docs/licenses. No MSXML or .NET |
    69  | Clean-VM check | `owner/hyperv-clean-vm.ps1` (Hyper-V module, PowerShell Direct) | stays PowerShell: the Hyper-V management API is a PowerShell module, and a C++ port would only call PowerShell. Owner-only, never in CTest. The GPU-console and remote-desktop owner check is likewise Windows-specific: keep it as an owner tool behind a platform guard or drop it |
    70  | Round 3-5 migration audits and R1/R2 frozen-history checks (about 5,300 lines) | Python CTest bodies | retired with their tests, last results kept as evidence (owner, 2026-12-04: "Yes, retire them"); not ported |
```

### Candidate items

**A. MG-1113** F43-B Reader migration and resource moves

- Scope: 1,350 non-prose resources and the 170 code-read prose files: readers repointed, machine-read files moved to resource paths, human prose queued for the manual; likely split by area (public `docs/cli`, `docs/mgl`, `docs/mcp`; `docs/lab/reference` and catalogs; engineering register and rounds data) under cycle-time rule 7; the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e), id B. Group G22 (Wave 5). Start: after the experiments end. Files: the moved resources and their readers. Shared files: none
- Acceptance: `git grep` finds no reader of any moved path; the recount shows the rows gone from `docs/`; targeted tests and the batch gate green; Windows outputs byte-identical; the feature's spec names the tests for each

**B. MG-842** Build slots as a CMake script

- Scope: Port scripts/agent_slot.ps1 to `cmake -P cmake/agent_slot.cmake -DSLOT=N -DACTION=prepare|release|check|list [-DBRANCH=b]`: git worktree and checkout through execute_process, the same refusal rules (dirty slot, failed pre-merge), configure with the Release preset (no core preset, owner rule B6), and the pre-merge call through a cache variable so it can use mg_ledger premerge after the cutover. agent_slot.ps1 becomes a three-line wrapper until the close feature. Runs only while no slot is mid-merge; slots in use keep working. Portable rule (owner, docs/lab/process/scripts-consolidation-plan.md): standard C++20 plus CMake and CTest only; no windows.h, COM, .NET, Win32 calls, `cmd` or `powershell` in the new code or its CMake; running programs, timeouts, logs and hashes go through CMake (`execute_process`, `file(SHA256)`, `string(JSON)`) and CTest (`TIMEOUT`, fixtures, `WILL_FAIL`, `PASS_REGULAR_EXPRESSION`, `SKIP_RETURN_CODE`); Qt-free, offline, no download
- Acceptance: on a scratch clone, prepare/check/release/list produce the same git state and the same refusals as agent_slot.ps1 (dirty slot refused, failed pre-merge refused); tests named here pass; `ctest --preset windows-msvc-release -R "^(governance\.r6_agent_slot_cmake|governance\.r6_agent_slot_refusals)"` passes

**C. MG-865** DAW import runners and owner device checks as CMake scripts

- Scope: Owner tools, outside the build and CTest runs: (1) REAPER: the Lua script quits REAPER itself when done, and cmake/owner/reaper_import.cmake starts `reaper -nosplash -new <script>` with execute_process TIMEOUT (no window handling); (2) Ableton: the Remote Script writes a done file and cmake/owner/ableton_import.cmake stages it and waits for that file with a timeout (no process polling); the Remote Script stays Python because Live runs it; (3) gpu-console and midi-device checks become cmake -P scripts (the remote-session check reads $ENV{SESSIONNAME}; the MIDI check runs midi_roundtrip_probe.exe); owner-common.ps1 is deleted; (4) owner_scripts_check.py is rewritten as a mg_repo_check subcommand that checks the CMake owner scripts and hyperv-clean-vm.ps1 (the one PowerShell exception, owner-only). Update the two guides and their docs checks. Parity before deletion: before a Python or PowerShell file is deleted, its C++ or CMake replacement is run beside it on the current tree and on every planted negative fixture of its tests, and both verdicts (exit code and the defect lines) are recorded in .autonomy/evidence/<MG>/parity.md; the old file is deleted in the same commit that switches its CTest registration; `ctest --preset windows-msvc-release -N` lists exactly the same test names before and after (the list diff is recorded). Portable rule (owner, docs/lab/process/scripts-consolidation-plan.md): standard C++20 plus CMake and CTest only; no windows.h, COM, .NET, Win32 calls, `cmd` or `powershell` in the new code or its CMake; running programs, timeouts, logs and hashes go through CMake (`execute_process`, `file(SHA256)`, `string(JSON)`) and CTest (`TIMEOUT`, fixtures, `WILL_FAIL`, `PASS_REGULAR_EXPRESSION`, `SKIP_RETURN_CODE`); Qt-free, offline, no download
- Acceptance: the owner scripts parse and their dry-run mode prints the planned steps without starting REAPER, Live or the studio; scripts/owner and scripts/daw hold no .ps1 except hyperv-clean-vm.ps1; the guides name the new commands; tests named here pass; `ctest --preset windows-msvc-release -R "^(governance\.owner_scripts|governance\.owner_scripts_selftest|governance\.r6_owner_tools_cmake)"` passes

**D. MG-1013** F27-C Tools, tests and research-tools build option split

- Scope: tools/tests/research-tools option split (MIDIGENESIS_BUILD_RESEARCH_TOOLS), core-only build, oracle warning level, incremental rebuild, FP flags. The paid program split is MG-1081. Handle F27-C; group G3 (Wave 1). Start: PRE. Files: root CMakeLists.txt options, tools/CMakeLists.txt, cmake/MidiGenesisCompilerCache.cmake. Shared files: S5, S6. Draft predecessors: MG-1006 (link graph)
- Acceptance: R8F27-AC01, AC02, AC03, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each

## M57

### Source passage

`docs/lab/research-review-audit/mg1106-port-rules-goldens.md` lines 527-551

```
   527  
   528  K12a margin: 0.906066006 - 0.714212918 = 0.191853088.
   529  
   530> ## 9. Doc-versus-code disagreements (for engineering, as findings)
   531> 
   532> In every case below the port follows the document. Each case named is its acceptance test.
   533> 
   534> | Id | Metric | Document says | Product does | Case | Effect |
   535> |---|---|---|---|---|---|
   536> | D1 | arrangement.role_separation | "median pitch" | upper middle value for even counts | RS-4 (0.375 vs 0.333333) | small; any even-count track |
   537> | D2 | melody.stepwise_ratio | formula count/count(iv ≠ 0), 0/0 when every interval is 0 | known 0.0 | ST-rep; carries into W-chord (C_W 0.888889 vs 0.8) | repeated-note lines |
   538> | D3 | longform.energy_arc_fit | Pearson, undefined at zero variance | r = 0, known 0.5 | EA-2; every SMF import (flat default energy) | weight 2 in C_W; "no plan" scored as "half fit" |
   539> | D4 | C_W | unknowns "never counted as zero" | 0.0 with coverage 0 when nothing is known | W-none | empty or unreadable songs score 0 instead of undefined |
   540> | D5 | key verdict | TD 12.3 and the contract: undefined input gives key null; "a key is never invented" | verdict reads the legacy key, C major for undefined input, so a C major target passes | K0, K-flat | rev12 top risk 2; 8 RC1 primaries |
   541> | D6 | key verdict | D7 ties: lowest tonic, major first; the contract says new checks read `key` | verdict reads the legacy argmax (contract difference 3: Ab major on the augmented triad) | K-tie | rare; ties only |
   542> | D7 | pitched track (all members) | drums = channel 10 or a drum role | role only | RS-6 | native fixtures only; the SMF importer gives channel 10 the Drums role |
   543> | D8 | longform.final_resolution | "last chord event" | last in stored order | FR-4 (conditional) | none when the map is time-ordered |
   544> | D9 | C_W weights | no document outside code (and a cookbook copy of code) | weights live in code | all C_W cases | R5 cannot be met from a source; this file is the declared table |
   545> 
   546> No disagreement was found for leap_recovery, gap_fill (both rulings match the product), chord_tone_ratio,
   547> accent_alignment, scale_alignment, cadence_strength, motif_recurrence, meter_coherence, theme_recurrence,
   548> velocity_range, groove_consistency, section_contrast or C_F.
   549  
   550  ## 10. Corrections to rev12
   551  
```

### Candidate items

**A. MG-625** Prompt kit in the product

- Scope: Upgrade the plan, melody and critic prompts to the lab prompt kit: require harmony, a bass track and REGISTERs, loop-length and register-layout rules, 8-16-bar sections, the full error and lint messages in the repair turn, chord tones per beat for the melody role, the avoid list, critic output as MGL diffs citing tool facts, album bible, track list and pairwise judge prompts, and a reasoning budget or no-think plan mode for local Qwen (research EP-23, pilot P1a F-P1-3)
- Acceptance: Prompt text is versioned and tested; mocked runs show the lint report in the repair turn; the 6-brief plan-quality A/B is defined before any benefit is claimed

**B. MG-1106** REV12 Independent port of the baseline composite members

- Scope: an independent recomputation of the 11 weight-profile composite metrics and the 3 fitness-composite metrics that tests/oracles/metric_family lacks: separate author, standard C++ only, under oracle-independence rules R1-R7 (docs/lab/round8/oracle-independence.md). Research supplies the rules, fixtures and golden values (rev12 sections 3.3-3.13); agents copy them and never derive them from a product run. Handle REV12 4 item 4; group G11 (after MG-1105). Start: X06 (after MG-1105 fixes the members it pins). Files: tests/oracles/metric_family/** (new members), tests/oracles/CMakeLists.txt. Shared files: S18. Draft predecessors: MG-1105; research goldens and R7 review. Effort about 6-8 h
- Acceptance: `docs/lab/research-review-audit/rev12-construct-checks.md` (research/paper at 51932a979) section 4 item 4 and the planted cases of sections 3.3-3.13 with research's values; governance.oracle_independence lists the port; the feature's spec names the tests for each

**C. MG-1054** F13-a Finding type, location format and actual-event checks

- Scope: Finding type and location format; actual-event checks (key metadata trap, tempo/meter trap, role/register, form, ambiguous request, intentional chromaticism). Handle F13-a; group G13 (Wave 3). Start: PRE. Files: include/midigenesis/analysis/findings.h, src/analysis/findings.cpp, brief_adherence.cpp, structure_adherence.cpp (F13 single writer), tests/core_standalone/findings_check.cpp. Shared files: none. Draft predecessors: MG-1010, MG-1018, MG-1023, MG-1032, MG-1037
- Acceptance: R8F13-AC01..AC06, R8F21-AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each

**D. MG-1104** REV12 C_F/C_W Distinct composite names and a planted gaming case

- Scope: the two quantities called "composite" get distinct names (owner "Add all three (Recommended)", relayed by the PM). E09/E11's `lab rank --ranker composite` is the 4-metric fitness mean of leap_recovery, gap_fill, chord_tone_ratio and accent_alignment (src/cli/lab_commands.cpp:427-428, src/evolution/ranking.cpp:120-139); E10/E59's is the weight-profile composite (src/analysis/analysis.cpp:637-671). The old CLI name is refused with a pointer to the new names, never silently aliased. Planted gaming case: a repeated single note must not outscore a varied melody (today 0.8333 against 0.5625 on the rev12 fixtures F-rep and F-CT1). Lands only at X06; RC1 reports keep the old names as run. Handle REV12 3.3/5; group G13 (Wave 3). Start: X06. Files: src/evolution/ranking.cpp, src/cli/lab_commands.cpp, src/analysis/analysis.cpp (composite naming only), their tests. Shared files: none. Draft predecessors: MG-1058. Effort about 6 h
- Acceptance: `docs/lab/research-review-audit/rev12-construct-checks.md` (research/paper at 51932a979) sections 3.3 and 5 (risk 1): distinct names in CLI output and reports, refusal of the old name with a pointer, and the F-rep/F-CT1 planted case; the feature's spec names the tests for each

**E. RP-177** New engineering directions from the evidence corpus: survey the counted works plus contrary and red-team evidence against the current product and the frozen Round 6 plan, and propose novel, evidence-backed, agent-completable engineering directions not already in Round 6, with acceptance tests

- Scope: New engineering directions from the evidence corpus: survey the counted works plus contrary and red-team evidence against the current product and the frozen Round 6 plan, and propose novel, evidence-backed, agent-completable engineering directions not already in Round 6, with acceptance tests
- Acceptance: specs/rp-177-engineering-opportunities: docs/lab/eng-support/opportunities.md with >=12 directions, each citing >=2 read sources (work_key + locator), the gap in current code (file:line), a falsifiable acceptance test, a size estimate and a dedup check against docs/lab/round6/ledger-proposal.json; top items handed to engineering as Round 7 backlog proposals; 0 unticked checklist items

**F. MG-1105** REV12 C_W Weight-profile composite on SMF input without silent renormalisation

- Scope: on SMF input the weight-profile composite reports its unknown weight units (8 of 18 on the rev12 fixtures) instead of renormalising silently; flat planned energy no longer yields energy_arc_fit 0.5 at weight 2, and a single-track song no longer yields role_separation 1.0: both are undefined with a reason. Planted cases W-chord, W-arp (section 3.4), RS-3 (3.11) and EA-2/EA-4 (3.12). Lands only at X06; RC1 reports keep the values as run. Handle REV12 3.4/3.11/3.12; group G13 (Wave 3). Start: X06. Files: src/analysis/analysis.cpp (weight loop, energy_arc_fit, role_separation), their tests. Shared files: none (after MG-1104 in the same file). Draft predecessors: MG-1104. Effort about 6-8 h
- Acceptance: `docs/lab/research-review-audit/rev12-construct-checks.md` (research/paper at 51932a979) sections 3.4, 3.11, 3.12 and 5 (risk 3): unknown weight units reported, energy_arc_fit and role_separation undefined with a reason on those inputs; the feature's spec names the tests for each

## M58

### Source passage

`docs/lab/paper/manuscript.md` lines 1318-1325

```
  1318     called only in the RC1 paid lines and the later exploratory studies (Section 6).
  1319  3. **The prose parser** caused the X2 ceiling, mapped 18 of 23 non-default genres to one preset and, in X8, missed keys
  1320     in two phrasing classes; an unrecognised genre name falls back to the default preset without notice.
  1321> 4. **Metrics:** two misassigned, one failed velocity invariance, two were gameable in the earlier metric study, and 71
  1322>    of 110 (gap fill among them) cannot be reached from the command line.
  1323  5. **X4** has one principal, sequential command-line edits and no false-refusal measure, which SeraEdit's R1 manuscript
  1324     reports and we lack; unchanged state after a refusal follows from the design (technical report Section 9.2).
  1325  6. **X5 and X8 roundtrips** use compile, decompile and compile only; MIDI export and re-import was not run.
```

`docs/lab/paper/manuscript.md` lines 1616-1622

```
  1616  2. Run the reruns of Table 10 under a new plan committed before the runs, and extend X6 and X7 to X8's recorded plans
  1617     and to a random floor as outside reference groups.
  1618  3. Score realised (not declared) attributes and the sections and chords a brief requests.
  1619> 4. Add an in-process metric harness for all metrics in the current registry (124 in `docs/metrics/metric-registry.json` on main, 2026-12-10, a count unchanged since fc78084ba of 2026-12-06; 110 at the pin f30c9b8d and in the unpinned inventory), and repeat X1 and X8 across machines and compilers.
  1620  5. Run the deferred tests (crash injection, traffic capture, reference-overlap screening; for traffic, an
  1621     operating-system egress capture of one offline and one declined-consent run is the cheapest test), and check SeraEdit and M6(GPT)3
  1622     against their versions of record.
```

### Candidate items

**A. MG-667** Registry-wide metric report engine and seed variance

- Scope: Own the metric engine behind every registry-wide report: a Qt-free mg_core API that evaluates every registered metric (118 on 1e7fa694; Round 5 mismatch item 13 widens the legacy `midigenesis analyze` output, so this feature builds on that output instead of a 39-metric list) with its family and unknown status, and a seed-variance aggregation that regenerates N seeds for a generator spec and reports per-metric mean, SD and a percentile bootstrap interval. The only new command is `midigenesis_ws studio analyze seeds --spec <generator spec> --n N --json` (R6-061 conventions; file src/cli/studio_analyze_seeds.cpp, collected by the studio_*.cpp glob). `studio analyze --all` is not built here: R6-069 exposes this engine in the studio family (one implementation, no second `analyze --all`); the legacy `midigenesis analyze` stays unchanged
- Acceptance: The engine reports every metric in the registry (count equals registry size); `studio analyze seeds --n 5` output is byte-identical across two runs; unknown values are labelled, never zero; no `analyze --all` code path exists outside this engine; `ctest --preset windows-msvc-release -R "^(core\.r6_registry_report|core\.r6_seed_variance|cli\.r6_studio_analyze_seeds)"` passes

**B. MG-272** Metric localization

- Scope: Return bar/track/phrase slices, supporting note IDs, confidence and diagnostic suggestions.
- Acceptance: Localized fixture identifies planted defect without global mutation.

**C. MG-712** Relation declarations for every registered metric

- Scope: Extend the one MetricCard struct of R6-006 (include/midigenesis/analysis/metric_registry.h; no separate metric_cards.h, review finding N11) with a relation-expectation field and fill it from a data file (src/analysis/metric_relations_data.cpp, one row per metric and relation): for each registered metric (about 110) declare its expected behaviour under each relation of R6-136 (invariant / equivariant with map / known-change with direction / undeclared) with a one-line reason derived from the metric's formula, units and scope in the registry; `undeclared` is allowed and counted, never guessed
- Acceptance: Every registry id has a declaration row for every relation (count equals registry size x relation count); a declaration referencing an unknown id fails; at least the 5 MG-287 metrics carry the tempo and velocity expectations MG-287 already tested; `ctest --preset windows-msvc-release -R "^(core\.r6_metric_relation_declarations)"` passes

## M59

### Source passage

`docs/lab/agents/steering/2026-12-06.md` lines 31-83

```
    31  | 9B | Continue unrelated engineering on an isolated branch | Freeze product and evidence-run inputs on main. Separate future work; use existing lead-controlled branch/worktree scheduling, not shared build outputs, and do not merge build-input changes to main during the frozen evidence window. |
    32  | 10B | Album-level composition as secondary contribution | Report only registered, valid computational album results that support bounded structural claims. No subjective coherence, human preference, or artistic quality claim. If insufficient, present as limitation/future work. |
    33  | 11B | Targeted literature review | Prioritize direct findings, closest competitors, disconfirming work, unresolved objections and citation identity. Avoid growing evidence count for its own sake. Keep scholarly and local experimental evidence in separate columns/records. |
    34> | 12B | Round 7 mechanism-first research | Produce a [separate proposed design](round7-research-design.md), not another broad feature backlog. Prioritize causal ablations, budget-matched comparisons, evaluator independence and reproducibility. Owner decides activation and funding later. |
    35  
    36  ## 3. Central academic argument and claim handling
    37  
    77  
    78  ### Phase E — Prepare Round 7, then seek activation
    79  
    80> Research drafts mechanism-first proposals, independent fixtures and protocols using [round7-research-design.md](round7-research-design.md). Engineering assesses needed seams and verification capabilities, effort and risks without starting a broad implementation round. PM proposes prioritized minimal feature groups with explicit dependencies, evidence gaps and cost scenarios; no IDs assigned here and no ledger writes. After R6 results and v2 review, return to the owner with actual limitations, prioritized research questions, budget choices and proposed activation. Existing results are immutable and Round 7 is a new study, never a replacement or a retroactive reanalysis disguised as confirmation.
    81  
    82  ## 5. Experiment-specific readiness priorities (no changes to protocol)
    83  
```

`docs/lab/agents/steering/round7-research-design.md` lines 1-35

```
     1> # Round 7 research design — proposal only
     2> 
     3> Approved direction 1C/3B/4B/5B/8C/12B, 2026-12-06. This is a planning backlog, not an activated round, preregistration, funding approval, or assignment of new MG/RP IDs. Preserve Round 6 inputs, records, grade rules and results. Finalize after actual evidence pack and Paper v2 review. No participants or human judgments. Independent new fixtures, development-only pilots and sealed evaluation data managed under separately approved custody.
     4  
     5  ## A. Prioritized mechanisms
     6  
    25  
    26  External oracle options (verify licensing and availability before selection): a separate MIDI event parser, independently implemented note-only constraint checker, or established symbolic music toolkit used under a frozen version. Compare oracle outputs to constructed ground truth and human-free analytic expectations; assess shared implementation assumptions. Never declare a metric valid for subjective musical quality merely because it recovers planted properties or separates trivial controls. Prioritize metric disagreement, false positives, ceiling/floor, proxy exploitation and format-loss robustness.
    27  
    28> ## C. Research and engineering deliverables before requesting activation
    29> 
    30> Research: outcome-independent protocol drafts, updated related-work/novelty matrix, claim mapping and counterarguments, fixture-generation plan, independent oracle evaluation plan, candidate sample-size/precision and budget scenarios, and separate reproduction protocol. Preserve the 20-claim outline and distinguish literature from experiments. Engineer: minimal code seams needed for treatment isolation, CLI/schema parity, validated evidence instrumentation, mock/fault tests and independent build support; identify existing capabilities to reuse and acceptance tests. PM: dependencies, critical path, worktree/resource allocation, cost options and owner's activation choices. No preassigned IDs, no ledger modifications in this proposal.
    31> 
    32> Suggested phases (order, not duration): (1) close R6 and audit negative findings; (2) design and review protocols on development data; (3) propose minimal engineering features under normal Spec Kit governance; (4) freeze independent fixtures and analysis; (5) obtain explicit spend/activation approvals; (6) run new experiments; (7) reproduce, report all outcomes and revise manuscript within scope. If resources do not support a powered design, choose a precision-focused exploratory study or defer; never present a small pilot as confirmatory.
    33  
    34  ## D. Publication strategy
    35  
```

### Candidate items

**A. RP-180** Second review wave and fact audit: citation-health data for every cited work from OpenAlex (retractions, versions of record for preprints, citation counts, newest citing works), an independent fact check of every number, citation-attributed finding and code statement in the manuscript, and five new referee lenses (computational creativity and composition practice, programming languages and DSL design, research software and reproducibility, music copyright and licensing, DAW and music-production practice) with forward-citation chasing seeded by the citation-health data; independent verifiers; answers, integration, regrading and manuscript update

- Scope: Second review wave and fact audit: citation-health data for every cited work from OpenAlex (retractions, versions of record for preprints, citation counts, newest citing works), an independent fact check of every number, citation-attributed finding and code statement in the manuscript, and five new referee lenses (computational creativity and composition practice, programming languages and DSL design, research software and reproducibility, music copyright and licensing, DAW and music-production practice) with forward-citation chasing seeded by the citation-health data; independent verifiers; answers, integration, regrading and manuscript update
- Acceptance: specs/rp-180-review-wave-fact-audit: docs/lab/paper/archive/review-wave2/ with citation-health.json/.md covering every work in sources.json (retracted 0 or flagged, preprints with a found version of record listed), fact-check reports covering every manuscript section with each wrong statement fixed or justified, five referee reports, evidence/literature/review-round16-*.json verifications, every new objection answered with a type, claim-strength.md round-2 grades, manuscript 7.1 updated, metered OpenAlex spend within the pass cap, 0 unticked checklist items

**B. RP-190** 400 USD study design v6.5 to an H1-lockable text

- Scope: Close v6.5 from the existing dispositions (b140 F1-F20, b141 gaps 1-5, owner literals b136 incl. L2/L3/L6 of 18:19); recompute ρ, W, U, n_G and fixture domain at N = 3 (144 dispatches) and state N = 4 (192) in Appendix Z. Fix pilot rules G2 and estimand rules G3 in the text. Place the 6 findings-backlog entries that block the study pilot. Origin/state: new (audit RP-190, superseded by RP-D; reuses the number); folds RP-D (R19-07 rubric text, 16, 28, 32; R19-21 deferred per b103) and R19-15, 19 (b84 B2); folds the audit's old RP-195 subject (6 pilot-blocking findings-backlog entries); v6.5 and its dispositions file exist (f8ed5578f); cites done RP-175 (power recheck). bound 2026-12-10 from alloc-research.md (owner 18:05 'Draft and bind tonight'); steer.md 844e3741f.
- Acceptance: Dispositions file `A/b105/part-1-v6.5-dispositions.md` (f8ed5578f) lists every b140 F-id and b141 gap with a section; independent arithmetic re-run matches (n_G ≥ 100 at the stated U edge, g_max); each steer §8 value (≥ 2 of 8; 2..14 of 16; 16U ≤ 40,000,000; 20%; 10 points; 0.10/0.90) appears in v6.5 with the same value and condition, ticked by ST in a value-by-value table; L2, L3, L6 appear verbatim from b136 (18:19 EST), 0 blank owner cells; the 6 findings-backlog entries that block the study pilot (audit RP-195 / b73 §4) are placed, each with a commit; H1 byte range rule (§23a) passes a dry hash; ST PASS

**C. MG-176** Cost and rate budget

- Scope: Track token usage, estimated cost from user-configured pricing, max calls/time and explicit approval over cap.
- Acceptance: 429 retry bounded, no hidden billable retry; unknown prices labeled.

## M60

### Source passage

`docs/lab/paper/argument-nodes/C09.md` lines 1-6

```
     1  ### C09 (RP-126) - Versioned persistence, recoverability and provenance
     2  - **Claim (final):** Transactional, versioned workspace persistence is designed (not measured) to
     3>   recover the last committed state, restore earlier stored score states exactly, isolate drafts until promotion, transfer data-only snapshots; history records workspace changes, not causes.
     4  - **Warrant:** A write-ahead log is designed to recover committed state (R1: Haerder-Reuter, Gray,
     5    principles; OptFS); never-overwriting stores keep earlier states addressable (R2: Gray, Decibel, MOODS; SHARP,
     6    IteraSong in-session only); branches isolate alternatives (R3: Decibel, OrpheusDB, MOODS, SHARP); open-format
```

### Candidate items

**A. MG-764** Diversity-preserving candidate selection

- Scope: Selection keeps a small archive (default 4) of candidates that are both feasible-first and musically distinct instead of one greedy best: candidates are ordered by satisfied hard constraints, then admitted by maximal marginal relevance with musical distance from the one detector library (R6-019 all-voices fingerprints, src/analysis/diversity.cpp Jaccard; no own fingerprint code) rather than RMS distance in objective space; the loop repairs from the archive's best and keeps the others as fallbacks; a guard rejects candidates whose recurrence rises past the ceiling (R6-012) so search cannot buy satisfaction by looping material
- Acceptance: On constructed pools the archive holds distinct candidates (pairwise Jaccard below the stated threshold) and always includes the best feasible one; a planted exploit candidate (constraints met by verbatim looping) is rejected by the guard; greedy mode is a flag for the E29 ablation; `ctest --preset windows-msvc-release -R "^(core\.r6_auto_select_archive|core\.r6_auto_select_guard)"` passes

**B. MG-088** Evolutionary selection

- Scope: Implement rank/elitism/diversity selection with configurable population, generation and seed.
- Acceptance: Preserve elites and diversity on deterministic test landscape.

**C. MG-762** Decision log and promotion guard

- Scope: Every loop step writes one record (schema mg.auto.decision/1) to the workspace before its effect is shown: step kind, iteration, input and output revision hashes, check results per field, located fault, action and its arguments, candidates considered with selection reason, stop evaluation, provider label (offline, mock, replay) and budget used; records are append-only, hash-chained and survive a kill (MG-340 journal style). The log never holds raw transcripts or credentials. A guard proves the loop cannot promote: promotion is reachable only through the person's explicit `promote` (R6-025), and any promote attempted by loop code returns `orch.auto.promotion_refused` and is logged
- Acceptance: Each scripted run yields one record per step in order with an intact hash chain; a replayed log reproduces the draft revisions; a planted loop-side promote call is refused and logged; no record contains a planted secret; `ctest --preset windows-msvc-release -R "^(core\.r6_auto_decision_log|core\.r6_auto_never_promotes|core\.r6_auto_log_chain)"` passes

## M61

### Source passage

`docs/lab/research-review-audit/rev02-source-audit.md` lines 1-40

```
     1> # REV-02: source-level audit of every counted evidence link
     2> 
     3> Research lead, 2026-12-07. Register item REV-02 of the advisory review [../research-review.md](../research-review.md) (sections 3, 8, 10.4 and 10.5). Builds on REV-01 ([rev01-archive-reconciliation.md](rev01-archive-reconciliation.md)), which located the exact bytes of every counted link's source.
     4> 
     5> ## What was done
     6> 
     7> Each of the 392 counted links in `docs/lab/paper/evidence-register.json` was checked against its source document at the cited location: the passage, its method (design, comparator, unit and n) and the source's own limitations. One audit agent per claim (20 agents) worked from one written brief, offline, read-only, on the REV-01 source bytes. For every link it recorded:
     8> - the pages read;
     9> - whether the locator and the numbers are right;
    10> - a finding verdict and an entailment verdict;
    11> - an independent directness rating;
    12> - limitations the register leaves out.
    13> 
    14> It also recorded whether each of the reviewer's section-3 objections for that claim is confirmed.
    15> 
    16> The research lead then checked one verdict per claim at the source. The checked links are listed below. All 20 checks agreed with the auditor.
    17> 
    18> Files:
    19> - [rev02-link-verdicts.csv](rev02-link-verdicts.csv): one row per counted link, with the agent's verdicts, the narrower wording the source supports, missed limitations and a note of at most 80 words. Quotes are at most 14 words.
    20> - [rev01-link-ledger.csv](rev01-link-ledger.csv): the `full_text_read` column now records the pages read for every link.
    21> 
    22> Limits of this audit:
    23> - One AI auditor read each link, with one lead spot-check per claim. This is not an independent double reading, and not a human expert review.
    24> - Verdicts judge the link against its source. They do not judge whether the paper's argument as a whole holds; that is REV-05 and REV-08.
    25> - An auditor skipped a passage in two places: Sturm Sec 5 (C18), and Agnew's appendix and Ritchie's full criteria (C19). Those links rest on the pages that were read.
    26> 
    27> ## Results
    28> 
    29> | Measure | Count of 392 |
    30> |---|---|
    31> | Finding accurate | 357 |
    32> | Finding accurate but overstated (the source says it more narrowly or with conditions) | 35 |
    33> | Finding inaccurate, not found or unreadable | 0 |
    34> | Supports its reason | 134 |
    35> | Supports its reason only in narrower wording | 258 |
    36> | Does not support its reason | 0 |
    37> | Locator partly wrong (page off by one, wrong subsection or table) | 30 |
    38> | A number wrong | 2 (links 257, 352) |
    39> | Directness rating changed from the register's | 50 (nearly all direct → indirect) |
    40> | Rated direct after audit | 196 |
```
[passage cut at 40 lines]

### Candidate items

**A. MG-1053** F44 Documentation count and link checks

- Scope: documentation count (39 passes, 40 fails, no docs-tree/root loophole), moved prose, config exception, links offline, spec absence, native independence. Handle F44; group G12 (Wave 2). Start: PRE (the real count applies after F43). Files: count/link checker (repo_check) on planted roots. Shared files: S1. Draft predecessors: MG-1006
- Acceptance: R8F44-AC01..AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each

**B. MG-779** E15 canary egress test

- Scope: Run E15 through the studio CLI (R6-061): offline runs with canaries, and mock-provider runs on the in-process deterministic mock (R6-032), since the studio CLI is Qt- and network-free and cannot reach a loopback server. Primary: absence of any endpoint, checked out of process and without administrator rights: the runner polls `Get-NetTCPConnection -OwningProcess <pid>` (and UDP endpoints with `Get-NetUDPEndpoint`) for every studio CLI process at a fixed interval and records every endpoint, loopback included; the in-process network counters (MG-292) are a secondary check. Polling can miss very short-lived connections; the interval and this limit are stated in the result. An OS packet capture arm is an optional extension (not part of pass; needs a separate owner decision)
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e15)"` passes; done when the registered analysis of E15 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**C. RP-188** RC1 internal first draft and review (manuscript + technical report)

- Scope: Finish the internal draft now (steer §5 item 5): REV-16 split, line reviews b115/b118/b139, fix logs b123/b142. No RC1 outcome text before T6. Origin/state: new (audit RP-188); folds RP-C (R19-10, 25-27); in progress: b142 log and ms/TR edits uncommitted. bound 2026-12-10 from alloc-research.md (owner 18:05 'Draft and bind tonight'); steer.md 844e3741f.
- Acceptance: Every b139 finding (0 blocker, 5 major, 12 minor) and b133 consistency item dispositioned with commit; a non-writer re-check, committed with file:line citations, finds 0 unsupported and 0 contradicted claims; 0 outcome sentences; RC1 slots are placeholders

**D. RP-192** RC1 internal closeout (CR-28)

- Scope: Receipts 1-4, M-28/M-29, the 20 placeholders, REV-17/A-D, per-entry disclosure register (REV-11), E44-r2 class D final in its own row with no rerun. Separate from any study, registration or publication. Origin/state: new (audit RP-192); folds RP-A (R19-01, 02, 09, 17, 36; b70 row 36 / b76 r19-36 "extend RP-189" superseded); templates b134, b109/b96 inventories ready. bound 2026-12-10 from alloc-research.md (owner 18:05 'Draft and bind tonight'); steer.md 844e3741f.
- Acceptance: One row per registered entry, supplement and lane with status, build id, intended/attempted/evaluable or "unknown"; 0 invented values; every listed disclosure sentence present; non-writer reviewer PASS with citations

**E. MG-1102** REV10 S-2/S-7 O2/O3 locked-material and edit-cost oracle with pinned fixtures G01-G21

- Scope: independent O2/O3 oracle for locked material and edit cost (research handoff S-2 + S-7, owner "Add MG-1102 and 1103 (Recommended)"). Own oracle target (for example `mg_oracle_lock`) registered with `mg_add_oracle_target`; it reads the base SMF, the output SMF and a lock/scope JSON (lock tracks, lock tick ranges, N_scope, scope-check verdicts) and reuses the MG-1037 note-tuple layer source, never product code. O2: lock set L and output O as multisets of note tuples, P as an exact numerator and denominator, D_lock as the two set differences counted by sorted merge; a locked track missing from the output counts all its notes as lost. O3: R_scope, E, E_max = N_base + N_scope and the acceptable flag. Goldens G01-G21 become small SMF fixtures plus one JSON expectations file pinned by sha256 (the manifest digest equals the research S-6 hand-off value); a ctest runs oracle and product on each case and a `--perturb` run per case fills the mutation log. The SMF-level cases G09, G10, G14 and G17 sit in MG-1037's byte fixtures (tests/oracles/fileformat/**) and are read from there. Consumer MG-1045 (KIT-04 independent file/lock/intent checks); it can also serve MG-1059's independent event diff (R8F14-AC01). Handle REV10 S-2/S-7; group G11 (Wave 2). Start: PRE. Files: tests/oracles/lock/** (new), tests/oracles/CMakeLists.txt (target registration and the planted-case count of governance.oracle_independence). Shared files: S18. Draft predecessors: MG-1037; research S-6 hand-computed goldens and the R7 review before implement. Effort about 6 h
- Acceptance: the planted-case table and independence rules R1-R7 of `docs/lab/research-review-audit/rev10-round8-handoff.md` section 3, and section 8 (21 of 21 cases pass on both sides, 21 of 21 perturbed runs fail on both sides with the perturbed field named, fixture manifest sha256 equal to the S-6 value) (handoff on research/paper at 32c168faf); the feature's spec names the tests for each

**F. RP-176** Full re-read audit of every counted evidence link: re-open all 373 hash-verified cached PDFs and check identity, locator, every quoted number, finding, entailment, directness and each manuscript sentence that cites the work; report defects with exact fixes

- Scope: Full re-read audit of every counted evidence link: re-open all 373 hash-verified cached PDFs and check identity, locator, every quoted number, finding, entailment, directness and each manuscript sentence that cites the work; report defects with exact fixes
- Acceptance: specs/rp-176-reread-audit: per-claim audit files docs/lab/paper/archive/reread-audit/reread-CXX.json covering 373/373 counted links (sha256 re-verified, per-link verdict ok/minor/major with exact fix), docs/lab/paper/archive/reread-audit/reread-summary.md, every major defect fixed in evidence/literature/*.json or the manuscript with a wording_log entry, register regenerated, 0 unticked checklist items

## M62

### Source passage

`docs/lab/research-review-audit/agents-1210/a6-r8-1102-1103-1083h-draft.md` lines 1-40

```
     1> # A6 draft: research positions on MG-1102 (product leg, G21d, rulings, R7), MG-1103 fixtures and MG-1083h
     2> 
     3> Status: research agent draft, 2026-12-10 (EST). Doc-only. Nothing was built, run, registered, committed or sent.
     4> Every ruling below is a **proposal for the research lead**. Nothing is a ruling until the lead adopts it.
     5> 
     6> Branches read with `git show` (heads on 2026-12-10):
     7> - `round8/mg-1047-1050-oracles` at e136414c8 (MG-1102, MG-1049, MG-1050);
     8> - `round8/mg-1072-1103-variants` at ac1d5e093 (MG-1103);
     9> - `round8/mg-1083efh-famd` at 70d3b87e2 (MG-1083h).
    10> 
    11> Research inputs:
    12> - `s6-golden-cases.md` (S-6), `goldens-second-pass.md` (A1-A5);
    13> - `rev10-round8-handoff.md` (S-3, S-4, S-10, placements);
    14> - `s9-s11-protocol-clauses.md` (S11-8);
    15> - `r14-brief-authoring.md` (R14, scope-check list);
    16> - `g21d-key-profile.md`, `r8-key-profile-sources.md`;
    17> - `oracle-independence-criteria.md` (dimensions A-D);
    18> - `r8-oracle-protocol-review-2.md`.
    19> 
    20> No product source was read for any expected value. The MG-1103 fixtures were derived from the S-6 rules and the
    21> MG-1102 oracle's written rules only.
    22> 
    23> ---
    24> 
    25> ## 1. MG-1102 product leg: PL-01..PL-05
    26> 
    27> Source: `tests/oracles/lock/product-divergences.json` and the PROTOCOL "Product leg" section (e136414c8).
    28> 
    29> The count checks: 30 (PL-01) + 10 (PL-02) + 9 (PL-03) + 4 (PL-04) + 2 (PL-05) = 55.
    30> 
    31> **SMF 1.0 caveat.** The SMF points below come from research's knowledge of the MMA Standard MIDI File 1.0
    32> specification (RP-001). The spec text was not opened in this session. Points marked **[unverified]** need a reading
    33> of the text before they are cited in the paper.
    34> 
    35> ### Summary table
    36> 
    37> | Group | Field(s) | What the SMF 1.0 spec says | Governing study rule | Proposed class |
    38> |---|---|---|---|---|
    39> | PL-01 | R_scope (30 cases) | Nothing; not an SMF matter | S-6 R-E1 and REV-14 l. 249-250: R_scope = 0 or N_scope | **Product spec defect** (MG-1045 FR-002 redefines the field); no score impact |
    40> | PL-02 | P, D_lock, O, E, round_trip_ok (G10b, G10c) | Any positive 15-bit division is legal; 384 and 960 are valid SMF | S-6 R-P2, R-P3, ruling 3 | **Product defect** against ruling 3 (silent rounding); round_trip_ok also a naming gap |
```
[passage cut at 40 lines]

### Candidate items

**A. MG-1130** MG-1045 amendment: product-side scope checks (S11-8)

- Scope: the product computes `N_base`, `N_scope` and every scope-check verdict (the closed list after the owner's S-12 decision: GM program, key via the independent theory method of MG-1049, and the others of MG-1102 FR-008) on the output's scope-track tuples found by track name; `kit check` stops taking them as inputs (S11-8, left out of MG-1045 by its spec). It must land before any study claim rests on S11-8. research positions a6 (research/paper c2b002b01, rulings-2026-12-10.md section 23; round8/r8-positions-a6 e43339a32), allotted by the lead 2026-12-10 under cycle-time rule 8 (no reopen). Group G10 (Wave 2). Start: PRE. Files: tools/evidence/kit/verify/check.cpp, the kit check inputs, their tests. Shared files: none
- Acceptance: the product-side `N_base`, `N_scope`, `E_max` and scope-check verdicts equal MG-1102's oracle on every product-leg case (0 divergences), with planted failing scope checks detected; MG-1102's "Not compared" list loses those fields; no study claim cites S11-8 before this passes; the feature's spec names the tests for each

**B. MG-1103** REV10 S-10 Negative and positive controls N1-N4 and P1-P3

- Scope: a 0 USD control generator per dev brief (research handoff S-10, owner "Add MG-1102 and 1103 (Recommended)"): N1 the base song as output (R0); N2 each offline-arm output scored against a different brief's base and lock set (fixed derangement seed); N3 offline-arm outputs with k = 1, 2, 5 locked pitches changed by +1; N4 the scope checks run on the base song; P1 the engine's scope-only regeneration with locks; P2 a hand-made acceptable edit for 10 briefs (notes supplied by research); P3 as defined in rev10. N2 and N3 use offline outputs only. Expected values are written by research per brief before the generator runs, never taken from a first run; the generator links no oracle code and the oracle reads only its files. Staging: N1 and N3 first; P1 after MG-1059 (scoped regeneration with locks). MG-1102 is a predecessor because every control value must be reproduced by the O2/O3 oracle as well as the product; MG-1050 because N1 and N4 need the O5 range/density/program/bar-count scope checks (with the MG-1049 key check). Consumer MG-1045 (KIT-04 negative metadata/scope faults). Handle REV10 S-10; group G10 (Wave 2). Start: PRE. Files: tools/evidence/kit/controls (new), its tests and dev-brief expectation files. Shared files: S9. Draft predecessors: MG-1045, MG-1102, MG-1050, MG-1059 (P1 only); research expected values and P2 notes. Effort about 3 h engineering plus 2 h research
- Acceptance: `docs/lab/research-review-audit/rev10-round8-handoff.md` section 11 (handoff on research/paper at 32c168faf): on a dev brief with n = 20 locked notes, N_scope = 12 and 3 scope checks, the N1, N2, N3, N4, P1 and P2 values given there, each reproduced by both product and oracle; the feature's spec names the tests for each

**C. MG-012** Note and track model

- Scope: Typed note, chord, track, clip, instrument, articulation, velocity, channel and stable IDs.
- Acceptance: Validate illegal pitch/velocity/duration, overlap policies and percussion channel mapping.

**D. MG-1131** Native judge for the workspace fault oracle

- Scope: replace tests/scripts/test_workspace_fault_oracle.py with a native, product-free judge: faults are injected by the product's own test-only statement hook at each SQL statement of one commit (research's dated amendment of D2 condition c: allowed when the property is transactional atomicity), and the judge checks the workspace state after each fault with planted partial-state cases; then the Python file, its registration and its census and map rows (pending MG-1083, map MG-1083h) are removed. Not a permanent Python exception (CLAUDE.md names two). research positions a6 (research/paper c2b002b01, rulings-2026-12-10.md section 23; round8/r8-positions-a6 e43339a32), allotted by the lead 2026-12-10 under cycle-time rule 8 (no reopen). Group G19 (Wave 4). Start: PRE. Files: the new native judge, tests/scripts/test_workspace_fault_oracle.py (removed), the census and map rows. Shared files: none
- Acceptance: the native judge gives the same verdict as the Python oracle on every statement fault of the reference commit before the Python is removed; planted partial-state cases are rejected; the judge links no product code; the census and map rows are gone; the feature's spec names the tests for each

**E. MG-829** Locks by track identity, not track name

- Scope: Close RP-178 F2-02 (docs/lab/eng-support/bug-audit/area-2-workspace.md): lockViolations (src/orchestration/state.cpp:337) finds tracks by name, so two tracks with the same name (common after MIDI import) freeze each other and a tempo-only change is refused. Match tracks by their stable track id (add one where the workspace schema lacks it, with a migration that assigns ids in stored order and a migration test); keep the name only for messages, and name the track by name and position in the refusal text. Import keeps duplicate names but gives each track its own id
- Acceptance: in a workspace with two tracks named Piano, locking the second refuses an edit of the second and allows an edit of the first and a tempo-only change; a workspace stored before the change opens with ids assigned in stored order and the same locks in force; existing lock tests still pass; tests named here pass; `ctest --preset windows-msvc-release -R "^(core\.r6_lock_by_track_id|core\.r6_lock_duplicate_names|core\.r6_lock_id_migration)"` passes

**F. MG-1045** F46 KIT-04/05 Independent paired checks and blind listening packet

- Scope: independent paired checks (F11 reader, F13/F14 checks, F33 stats), blind listening packet (key outside the listener folder, ties/neither). Handle F46 KIT-04/05; group G10 (Wave 2). Start: PRE. Files: tools/evidence/kit/verify, packet. Shared files: S9. Draft predecessors: MG-1044, MG-1037, MG-1047. Later-id ordering (kept out of the Dependency line): MG-1047
- Acceptance: R8F37-AC03 + verification (round8-master-plan.md section 6); the feature's spec names the tests for each

**G. MG-1102** REV10 S-2/S-7 O2/O3 locked-material and edit-cost oracle with pinned fixtures G01-G21

- Scope: independent O2/O3 oracle for locked material and edit cost (research handoff S-2 + S-7, owner "Add MG-1102 and 1103 (Recommended)"). Own oracle target (for example `mg_oracle_lock`) registered with `mg_add_oracle_target`; it reads the base SMF, the output SMF and a lock/scope JSON (lock tracks, lock tick ranges, N_scope, scope-check verdicts) and reuses the MG-1037 note-tuple layer source, never product code. O2: lock set L and output O as multisets of note tuples, P as an exact numerator and denominator, D_lock as the two set differences counted by sorted merge; a locked track missing from the output counts all its notes as lost. O3: R_scope, E, E_max = N_base + N_scope and the acceptable flag. Goldens G01-G21 become small SMF fixtures plus one JSON expectations file pinned by sha256 (the manifest digest equals the research S-6 hand-off value); a ctest runs oracle and product on each case and a `--perturb` run per case fills the mutation log. The SMF-level cases G09, G10, G14 and G17 sit in MG-1037's byte fixtures (tests/oracles/fileformat/**) and are read from there. Consumer MG-1045 (KIT-04 independent file/lock/intent checks); it can also serve MG-1059's independent event diff (R8F14-AC01). Handle REV10 S-2/S-7; group G11 (Wave 2). Start: PRE. Files: tests/oracles/lock/** (new), tests/oracles/CMakeLists.txt (target registration and the planted-case count of governance.oracle_independence). Shared files: S18. Draft predecessors: MG-1037; research S-6 hand-computed goldens and the R7 review before implement. Effort about 6 h
- Acceptance: the planted-case table and independence rules R1-R7 of `docs/lab/research-review-audit/rev10-round8-handoff.md` section 3, and section 8 (21 of 21 cases pass on both sides, 21 of 21 perturbed runs fail on both sides with the perturbed field named, fixture manifest sha256 equal to the S-6 value) (handoff on research/paper at 32c168faf); the feature's spec names the tests for each

**H. MG-1132** MG-1102 follow-up: R14 section 2 alignment of the scope-check layer

- Scope: align MG-1102's O5 scope-check layer with R14 section 2 (the open item in MG-1102's PROTOCOL.md), with research's goldens committed first and verbatim before any oracle change; the layer is not used for the USD 400 study until this passes. research positions a6 (research/paper c2b002b01, rulings-2026-12-10.md section 23; round8/r8-positions-a6 e43339a32), allotted by the lead 2026-12-10 under cycle-time rule 8 (no reopen). Group G11 (Wave 2). Start: after research's R14 goldens. Files: tests/oracles/lock/ (scope-check layer, PROTOCOL.md), the goldens. Shared files: none
- Acceptance: research's R14 goldens are committed before the change and the oracle reproduces them exactly; planted misalignments fail; PROTOCOL.md's R14 open item is closed; the feature's spec names the tests for each

**I. MG-1083** F35-B Family D Python tests converted to C++ or CMake

- Scope: family D (138 files) converted: active checks to C++ tests or cmake -P with hand expected values; historical parity to the extended tier and retired with the old side; workspace oracles. Handle F35-B; group G19 (Wave 4). Start: X06. Files: tests/scripts/, tests/r6/{runner,r7,pipeline,process,release}, tests/evidence oracles. Shared files: S7, S11. Draft predecessors: MG-1082, MG-1014
- Acceptance: R8F35-AC02 (round8-master-plan.md section 6); the feature's spec names the tests for each

## M63

### Source passage

`docs/lab/paper/novelty-matrix.md` lines 1-40

```
     1> # RP-025 Closest-work novelty matrix
     2> 
     3> Research lead, 2026-12-03 (second pass the same day, after the adversarial review). Literature is used for comparison
     4> only. No efficacy claim for MidiGenesis is drawn from other systems' papers, and no matched comparison with any of these
     5> systems was run (scope.md).
     6> 
     7> Second-pass changes (adversarial-review.md M6, M7 and Contribution 4):
     8> - SeraEdit is now read from the author's R1 manuscript and source code (Zenodo deposit), not from the abstract alone.
     9> - M6(GPT)3 and MusicAgent are read in full and added as rows.
    10> - The category "an LLM writes code in a music DSL or live-coding language that a deterministic interpreter renders" was
    11>   searched; three works were read in full and added as rows (StruSpec, Decomposer, Okuda and Jo).
    12> - The column "Deterministic compilation of LLM output" is replaced: ABC → MIDI conversion is deterministic too, so the
    13>   column now records the *level* of the LLM output and *who writes the notes* (§3a).
    14> - ComposerX page numbers now refer to the ISMIR 2024 camera-ready (printed pages 669-679).
    15> - §4 is rewritten. Three of the four earlier "not found" combinations are narrowed, with parts withdrawn; N is now 16.
    16> 
    17> Update 2026-12-03 (later, node alignment): statements in §4 about what MidiGenesis does or what prior work shows are
    18> held to the argument nodes (`argument-nodes/C##.md`, Claim (final) and Qualifiers) and marked `<!-- node: C## -->`.
    19> The §1 table and the §3 cells are unchanged.
    20> 
    21> ## 1. Sources and how they were read
    22> 
    23> Identity was checked against the arXiv API (all arXiv items), Crossref and OpenAlex (SeraEdit, M6(GPT)3, StruSpec), the
    24> ACL Anthology record (ChatMusician) and the Zenodo API (ComposerX ISMIR version, SeraEdit deposit, Okuda and Jo). Crossref
    25> has no published record for the other arXiv items (searched by title, 2026-12-03). PDFs and deposits are cached in
    26> `out/paper-cache/` (gitignored). Code and licence status comes from the GitHub API (2026-12-03); "no licence file" means
    27> the API reported none. The model licences on Hugging Face were not checked.
    28> 
    29> | Key | Work | Identity | Read |
    30> |---|---|---|---|
    31> | ComposerX | Deng et al., *ComposerX: Multi-Agent Symbolic Music Composition with LLMs*, Proc. ISMIR 2024, pp. 669-679, Zenodo doi:10.5281/zenodo.14877425 (CC BY 4.0); also arXiv:2404.18081v2 | Zenodo API; arXiv API | **Full text, ISMIR camera-ready (pp. 669-679, with appendix prompts)**. Page numbers below are the ISMIR printed pages. The camera-ready reorders the tables (mapping below) |
    32> | ByteComposer | Liang et al., *ByteComposer: a Human-like Melody Composition Method based on Language Model Agent*, arXiv:2402.17785v2 | arXiv API | **Full text (pp. 1-8)** |
    33> | CoComposer | Xing, Plaat, van Stein, *CoComposer: LLM Multi-agent Collaborative Music Composition*, arXiv:2509.00132v1 | arXiv API | **Full text (pp. 1-9, with appendix prompts)** |
    34> | Libretto | Xu, *Libretto: Giving LLM Agents a Sense of Musical Structure*, arXiv:2606.22708v1 | arXiv API | **Full text (pp. 1-22, with appendix)** |
    35> | SeraEdit | Gao, *SeraEdit: Scoped and validated language-guided MusicXML editing*, SoftwareX 36 (2026) 103158, doi:10.1016/j.softx.2026.103158, CC BY 4.0. Read via Zenodo doi:10.5281/zenodo.23117392 ("SoftwareX R1 source and evidence", 2026-10-03, code MIT) | Crossref, OpenAlex, DOAJ, Zenodo API | **Author R1 manuscript in full (§1-5, code and software metadata) plus source code.** Not the journal version of record (see access log below). The deposit says its manuscript snapshot is the tested preparation stage, so wording may differ from the published version. The published abstract (DOAJ record) matches the R1 abstract word for word. Citations below are R1 section numbers and source paths |
    36> | MuseCoco | Lu et al., *MuseCoco: Generating Symbolic Music from Text*, arXiv:2306.00110v1 | arXiv API | **Full text (main body, pp. 1-10)**. The appendices were not read in full |
    37> | ChatMusician | Yuan et al., *ChatMusician: Understanding and Generating Music Intrinsically with LLMs*, Findings of ACL 2024, pp. 6252-6271, doi:10.18653/v1/2024.findings-acl.373 | ACL Anthology; arXiv:2402.16153 | **Full text (main body, ACL pp. 6252-6260)**. The appendices were not read in full; page numbers are the ACL printed pages |
    38> | IteraSong | Lu et al., *IteraSong: LLM-Guided Iterative Symbolic Music Creation in a Web DAW*, arXiv:2611.29225v1 (AAAI demo format) | arXiv API | **Full text (pp. 1-5)** |
    39> | Text2Score | Bhandari et al., *Text2Score: Generating Sheet Music From Textual Prompts*, arXiv:2605.13431v2 | arXiv API | **Full text (pp. 1-7)** |
    40> | WeaveMuse | Karystinaios, *WeaveMuse: An Open Agentic System for Multimodal Music Understanding and Generation*, arXiv:2509.11183v1 (ISMIR 2025 / LLM4MA) | arXiv API | **Full text (pp. 1-2, 3 pages in total)** |
```
[passage cut at 40 lines]

### Candidate items

**A. RP-179** Peer-review panel pass over all 20 claims: six discipline reviewers (MIR, LLM agents, HCI/co-creativity, evaluation statistics and reproducibility, software systems, ethics/law/creative practice) read the outline and manuscript as venue referees, run metered OpenAlex searches and forward-citation chasing for newer, contrary and supporting work, read the full text, and write objections with evidence; independent verifiers check every new link; the lead answers each objection (defend with evidence, narrow, concede) and records a per-claim strength register

- Scope: Peer-review panel pass over all 20 claims: six discipline reviewers (MIR, LLM agents, HCI/co-creativity, evaluation statistics and reproducibility, software systems, ethics/law/creative practice) read the outline and manuscript as venue referees, run metered OpenAlex searches and forward-citation chasing for newer, contrary and supporting work, read the full text, and write objections with evidence; independent verifiers check every new link; the lead answers each objection (defend with evidence, narrow, concede) and records a per-claim strength register
- Acceptance: specs/rp-179-peer-review-panel: docs/lab/paper/archive/review-wave1/ with six reviewer reports (summary, strengths, objections with severity and evidence, questions, recommendation), oa-calls.jsonl metering every OpenAlex call within the pass cap, candidate links added to evidence/literature/CXX.json only with an independent evidence/literature/review-round15-*.json verdict, claim-strength.md grading every claim before and after with the strongest objection and its answer, counterarguments regenerated by integrate.py, a manuscript section answering the reviewer objections, 0 unticked checklist items

**B. MG-813** E58 recorded-plan re-analysis: recompile drift by cause, constructs, repair funnel and seed variance

- Scope: Run E58 (weight reanalysis) on all accepted recorded plans on the evidence build: recompile each and compare with the recorded midi_sha256, classifying every mismatch by the cause list frozen in E58 before the run (R6-013 CADENCE realisation, R6-015 energy and density fix, export version-1 re-encoding as found by X8, any other engine-version change recorded by R6-003); count the MGL constructs each arm uses against the productions of the R6-166 grammar export; tabulate the repair funnel per arm (requests, repair turns, final status) from the cells; and re-realise each plan with five extra engine seeds to split metric and adherence variance into prompt and engine-seed parts
- Acceptance: Registered descriptive analysis ran; counts and the mismatch-by-cause table recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e58)"` passes; done when the registered analysis of E58 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**C. MG-775** E06 X4b edit-contract experiment

- Scope: Run E06: adjacent (lock-touching) proposals from several principals as the primary population (false refusals of proposals that change no locked note), disjoint proposals as a check (any false refusal fails it) and overlapping proposals; count false refusals and lost accepted changes
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e06)"` passes; done when the registered analysis of E06 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**D. MG-816** E60 X4c stale-base refusal on planted edit cases

- Scope: Run E60 (weight by_construction), the X4 rerun the paper audit (docs/lab/paper/adversarial-review.md) asked for: planted edit cases frozen in cases.json before the run (control, stale-but-non-conflicting, stale-conflicting), randomised class order per workspace, run through `studio do` and the R6-067 edit-op commands; the stale-base refusal rate is reported as the documented property of src/workspace/service.cpp (every change whose base token differs from the branch head is refused as `ws.service.stale`); lock-grain false refusals are E06's, not repeated
- Acceptance: Registered run ended; refusal counts per class recorded with manifest and the documented property stated; `ctest --preset windows-msvc-release -R "^(research\.r6_e60)"` passes; done when the registered analysis of E60 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**E. MG-779** E15 canary egress test

- Scope: Run E15 through the studio CLI (R6-061): offline runs with canaries, and mock-provider runs on the in-process deterministic mock (R6-032), since the studio CLI is Qt- and network-free and cannot reach a loopback server. Primary: absence of any endpoint, checked out of process and without administrator rights: the runner polls `Get-NetTCPConnection -OwningProcess <pid>` (and UDP endpoints with `Get-NetUDPEndpoint`) for every studio CLI process at a fixed interval and records every endpoint, loopback included; the in-process network counters (MG-292) are a secondary check. Polling can miss very short-lived connections; the interval and this limit are stated in the result. An OS packet capture arm is an optional extension (not part of pass; needs a separate owner decision)
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e15)"` passes; done when the registered analysis of E15 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**F. MG-452** Plan editing

- Scope: Edit structured musical brief and plan visually before starting task graph
- Acceptance: Validate and preview; user can reject plan or create alternative

**G. RP-222** Reproduction tracks (R19-11)

- Scope: Windows, WSL and macOS legs at one SHA, labelled exact / tolerance / unavailable; a patched build is never "same-commit". Origin/state: new; folds RP-H (REV-13); cites done RP-033 (Replication). bound 2026-12-10 from alloc-research.md (owner 18:05 'Draft and bind tonight'); steer.md 844e3741f.
- Acceptance: Each leg has SHA, label and log; reproduction labels from MG-1162 used (each leg exactly one of exact / tolerance / unavailable, b148 A2-5)

**H. MG-803** E47 critique counterfactual fault recall

- Scope: Run E47: planted-fault pairs on the deterministic critic, guard-fact, diagnosis-tool and mock arms; no recorded-response arm (stored critiques have no counterfactual pair); optional paid or local LLM critic arm named only as an optional extension (not part of pass; needs a new owner cap)
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e47)"` passes; done when the registered analysis of E47 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**I. MG-1102** REV10 S-2/S-7 O2/O3 locked-material and edit-cost oracle with pinned fixtures G01-G21

- Scope: independent O2/O3 oracle for locked material and edit cost (research handoff S-2 + S-7, owner "Add MG-1102 and 1103 (Recommended)"). Own oracle target (for example `mg_oracle_lock`) registered with `mg_add_oracle_target`; it reads the base SMF, the output SMF and a lock/scope JSON (lock tracks, lock tick ranges, N_scope, scope-check verdicts) and reuses the MG-1037 note-tuple layer source, never product code. O2: lock set L and output O as multisets of note tuples, P as an exact numerator and denominator, D_lock as the two set differences counted by sorted merge; a locked track missing from the output counts all its notes as lost. O3: R_scope, E, E_max = N_base + N_scope and the acceptable flag. Goldens G01-G21 become small SMF fixtures plus one JSON expectations file pinned by sha256 (the manifest digest equals the research S-6 hand-off value); a ctest runs oracle and product on each case and a `--perturb` run per case fills the mutation log. The SMF-level cases G09, G10, G14 and G17 sit in MG-1037's byte fixtures (tests/oracles/fileformat/**) and are read from there. Consumer MG-1045 (KIT-04 independent file/lock/intent checks); it can also serve MG-1059's independent event diff (R8F14-AC01). Handle REV10 S-2/S-7; group G11 (Wave 2). Start: PRE. Files: tests/oracles/lock/** (new), tests/oracles/CMakeLists.txt (target registration and the planted-case count of governance.oracle_independence). Shared files: S18. Draft predecessors: MG-1037; research S-6 hand-computed goldens and the R7 review before implement. Effort about 6 h
- Acceptance: the planted-case table and independence rules R1-R7 of `docs/lab/research-review-audit/rev10-round8-handoff.md` section 3, and section 8 (21 of 21 cases pass on both sides, 21 of 21 perturbed runs fail on both sides with the perturbed field named, fixture manifest sha256 equal to the S-6 value) (handoff on research/paper at 32c168faf); the feature's spec names the tests for each

**J. RP-180** Second review wave and fact audit: citation-health data for every cited work from OpenAlex (retractions, versions of record for preprints, citation counts, newest citing works), an independent fact check of every number, citation-attributed finding and code statement in the manuscript, and five new referee lenses (computational creativity and composition practice, programming languages and DSL design, research software and reproducibility, music copyright and licensing, DAW and music-production practice) with forward-citation chasing seeded by the citation-health data; independent verifiers; answers, integration, regrading and manuscript update

- Scope: Second review wave and fact audit: citation-health data for every cited work from OpenAlex (retractions, versions of record for preprints, citation counts, newest citing works), an independent fact check of every number, citation-attributed finding and code statement in the manuscript, and five new referee lenses (computational creativity and composition practice, programming languages and DSL design, research software and reproducibility, music copyright and licensing, DAW and music-production practice) with forward-citation chasing seeded by the citation-health data; independent verifiers; answers, integration, regrading and manuscript update
- Acceptance: specs/rp-180-review-wave-fact-audit: docs/lab/paper/archive/review-wave2/ with citation-health.json/.md covering every work in sources.json (retracted 0 or flagged, preprints with a found version of record listed), fact-check reports covering every manuscript section with each wrong statement fixed or justified, five referee reports, evidence/literature/review-round16-*.json verifications, every new objection answered with a type, claim-strength.md round-2 grades, manuscript 7.1 updated, metered OpenAlex spend within the pass cap, 0 unticked checklist items

**K. MG-1148** NE5' a: independent endpoint harness and SMF multiset

- Scope: E1 harness + endpoint hash; E2 SMF note multiset through the independent parser (tests/oracles). Never links mg_core product code
- Acceptance: `ne5.independent_multiset` plus a configure-time link check: endpoint target has no mg_core dependency; planted missing-window and empty-track songs fail; multiset equals hand fixtures

**L. RP-176** Full re-read audit of every counted evidence link: re-open all 373 hash-verified cached PDFs and check identity, locator, every quoted number, finding, entailment, directness and each manuscript sentence that cites the work; report defects with exact fixes

- Scope: Full re-read audit of every counted evidence link: re-open all 373 hash-verified cached PDFs and check identity, locator, every quoted number, finding, entailment, directness and each manuscript sentence that cites the work; report defects with exact fixes
- Acceptance: specs/rp-176-reread-audit: per-claim audit files docs/lab/paper/archive/reread-audit/reread-CXX.json covering 373/373 counted links (sha256 re-verified, per-link verdict ok/minor/major with exact fix), docs/lab/paper/archive/reread-audit/reread-summary.md, every major defect fixed in evidence/literature/*.json or the manuscript with a wording_log entry, register regenerated, 0 unticked checklist items

## M64

### Source passage

`docs/lab/paper/counterarguments.md` lines 452-458

```
   452  
   453  ## C14
   454  - **Strongest counterargument:** Strongest (red team RP-151): in MidiGenesis's actual regime - five nearly unrelated objectives, ten candidates per brief, repeated automated briefs - Pareto retention cannot retain distinct trade-offs better than a score: a five-objective front needs hundreds of points (625 at five per axis; Jakob and Blume 2014), dominance kept a median 8 of 10 (X7; Allmendinger et al.), and in training two independent multi-task studies found a single scalarization matched Pareto-seeking optimizers, each arm returning one model judged by averaged metrics (Xin et al. 2022; Kurin et al. 2022). Answer: conceded for this regime. The claim is narrowed to a statement about one fixed weighted sum under few, genuinely conflicting objectives and pools large enough to populate the front; it is not shown for MidiGenesis, whose X7 fails the condition, and a weight sweep or Chebyshev score is an accepted alternative. The theoretical core stands: a fixed weighted sum, even a full sweep, cannot reach unsupported points of a non-convex front, including balanced interior ones (Akhter et al.; Emmerich and Deutz; Hu et al. 2023). Conceded (round 4): with pools of ten nothing has bee [line cut]
   455> - **Reviewer:** Round 6: all round-5 fixes (e9eddfc5) verified in full text and correct; counts unchanged R1 2/1, R2 5/2, R3 4/1, R4 4/0. The code-alignment edit (b58910aa) is accurate on the comparator and the evolve.search caps, but cites the description lines rather than the schema caps, omits the ranking's distance archive and the discovery lab near-duplicate filter, and states the 64-evaluation shortfall without the five-objective qualifier. The node's new Final wording clause treats score-first ordering as failing the condition and is not reflected in revised_claim. C14 can close after the Final wording, revised_claim and gaps fixes; these are wording and code-fact edits to the claim, no reason replaced or materially reworded, so no new red team is needed.
   456  - C14-R1 contrary: Common pitfalls to avoid while using multiobjective optimization in machine learning (Sec 4.2): If objectives have a joint minimizer the Pareto front is a single point and MOO adds nothing. Bearing: Conflict must be checked per objective pair; many MidiGenesis metrics may not conflict.
   457  - C14-R1 contrary: AI Agents That Matter (Sec 2.2, Fig. 1; footnote 2): Simple baselines dominated costly state-of-the-art agents on accuracy and cost, and the plotted frontier is a convex hull. Bearing: Objectives that look competing often fail to conflict in practice; conflict must be checked on real candidates.
   458  - C14-R1 contrary: Diversity-Rewarded CFG Distillation (Fig. 1 right (p. 2)): The proposed models improved on CFG in both quality and diversity at some settings. Bearing: Observed conflict depends on the generator; conflict must be measured on the candidates actually ranked.
```

`docs/lab/paper/counterarguments.md` lines 460-466

```
   460  - C14-R1 contrary: Mix Data or Merge Models? Balancing the Helpfulness, Honesty, and Harmlessness of Large Language Model via Model Merging (Sec 5.2 first paragraph and Fig. 3 (pp. 7-8)): Objective relations were pair-specific: helpful training raised all three dimensions, while honest and harmless training weakened each other. Bearing: Objective relations are pair-specific: for LLM 3H alignment one objective (helpfulness) improved all three while only honesty and harmlessness traded off, so "objectives can conflict" holds per measured pair, not for an objective set in general.
   461  - C14-R1 contrary: Consistency-diversity-realism Pareto fronts of conditional image generative models (Abstract (p. 1); Sec 3.1 "Consistency-realism" paragraph and Fig. 1 (pp. 6-7)): Realism and consistency were relatively strongly positively correlated, while both traded off against diversity; no single model was best, so model choice depends on the application. Bearing: In conditional image generators realism and consistency rose together and only diversity traded off against them, so conflict depends on the pair; set-level metrics across knob settings, like Cideron et al.
   462  - C14-R2 contrary: Common pitfalls to avoid while using multiobjective optimization in machine learning (Sec 2.4 "Brief overview of alternative methods"): Lists scalarizations designed to overcome the weighted sum's non-convex limitation, including the epsilon-constraint, reference point and Chebyshev methods. Bearing: A single score need not be a weighted sum; some scalarizations can reach non-convex Pareto points, so the comparison holds only against weighted sums.
   463> - C14-R2 contrary: What if we increase the number of objectives? Theoretical and empirical implications for many-objective combinatorial optimization (Allmendinger, Jaszkiewicz, Liefooghe, Tammer; Computers & Operations Research 145:105857, 2022) (Sec 3.1 Fig. 1; Sec 3.2 Eq. (1), Figs. 4-5; Sec 5 Conclusions (arXiv 2106.03275 v1 read, cache sha256 cc8ed134bd15ffb482e74f1aa987c0439072c5d8559c24f044784987bcb6b311)): On multi-objective NK landscapes the share of Pareto-optimal solutions grows from under 5% with 2 objectives to about 50% with 7 and over 99% with 20; in random populations of 10, more than 90% are nondominated with 6 or more objectives, so dominance loses selection pressure. Bearing: With many metric objectives nearly every candidate is retained, so Pareto retention degenerates unless objectives are few, aggregated or paired with a strong diversity/preference method.
   464  - C14-R2 contrary: Do Current Multi-Task Optimization Methods in Deep Learning Even Help? (Abstract; Sec 2 (scalarization theorem, informal); Sec 4 (translation and vision experiments)): Across language and vision multi-task problems, specialized multi-objective optimizers did not reach any trade-off point that a sweep of weighted-sum scalarizations could not; tuned scalarization matched or beat them, and in the convex case properly chosen scalarization cannot be outperformed. Bearing: Retaining alternatives does not require Pareto selection: a sweep of weighted sums recovers the same trade-off set with less machinery. Narrowed (RP-091): the guarantee is for the convex case (Sec 2, informal theorem); there a weight sweep can stand in for Pareto selection, but one fixed weighting is not a sweep.
   465  - C14-R2 contrary: Random Hypervolume Scalarizations for Provable Multi-Objective Black Box Optimization (Abstract; Sec 1): Drawing random hypervolume (Chebyshev-type) scalarizations from a suitable distribution provably converges to the whole Pareto frontier with O(sqrt(T))-order hypervolume regret, so scalarization-based search can recover all trade-offs. Bearing: Single-score scalarizations, randomized over weights, retain the full set of trade-offs, so explicit Pareto retention is one option, not a necessity. Narrowed (RP-091): a randomized family of scalarizations is many scores, not one fixed weighting; it supports the concession that other scalarizations can recover trade-offs. Round-3 review nuance: the objective is the hypervolume of the whole set of chosen inputs, so the method still returns and scores a set; it shows randomized scalarizations can drive search to the full front, not that a single score can replace retaining a set.
   466  - C14-R2 contrary: In Defense of the Unitary Scalarization for Deep Multi-Task Learning (Sec 1 contribution bullet (p. 2); Sec 4.1.1-4.1.3, Figs 1-3 (pp. 5-6); Sec 4.2, Fig. 4 (p. 7)): No specialized optimizer consistently or significantly outperformed unitary scalarization with standard regularization on any benchmark; on MT50 one unitary-scalarization run took about 15 hours versus more than a week for PCGrad, MGDA and GradDrop. Bearing: In training, a single unweighted score matched Pareto-seeking multi-task optimizers on five benchmarks (a concurrent independent study alongside Xin et al., both NeurIPS 2022); both arms return one trained model (MGDA seeks one Pareto-stationary point) judged by averaged metrics, so it says nothing about retaining a set of candidates.
```

`docs/lab/paper/counterarguments.md` lines 462-468

```
   462  - C14-R2 contrary: Common pitfalls to avoid while using multiobjective optimization in machine learning (Sec 2.4 "Brief overview of alternative methods"): Lists scalarizations designed to overcome the weighted sum's non-convex limitation, including the epsilon-constraint, reference point and Chebyshev methods. Bearing: A single score need not be a weighted sum; some scalarizations can reach non-convex Pareto points, so the comparison holds only against weighted sums.
   463  - C14-R2 contrary: What if we increase the number of objectives? Theoretical and empirical implications for many-objective combinatorial optimization (Allmendinger, Jaszkiewicz, Liefooghe, Tammer; Computers & Operations Research 145:105857, 2022) (Sec 3.1 Fig. 1; Sec 3.2 Eq. (1), Figs. 4-5; Sec 5 Conclusions (arXiv 2106.03275 v1 read, cache sha256 cc8ed134bd15ffb482e74f1aa987c0439072c5d8559c24f044784987bcb6b311)): On multi-objective NK landscapes the share of Pareto-optimal solutions grows from under 5% with 2 objectives to about 50% with 7 and over 99% with 20; in random populations of 10, more than 90% are nondominated with 6 or more objectives, so dominance loses selection pressure. Bearing: With many metric objectives nearly every candidate is retained, so Pareto retention degenerates unless objectives are few, aggregated or paired with a strong diversity/preference method.
   464  - C14-R2 contrary: Do Current Multi-Task Optimization Methods in Deep Learning Even Help? (Abstract; Sec 2 (scalarization theorem, informal); Sec 4 (translation and vision experiments)): Across language and vision multi-task problems, specialized multi-objective optimizers did not reach any trade-off point that a sweep of weighted-sum scalarizations could not; tuned scalarization matched or beat them, and in the convex case properly chosen scalarization cannot be outperformed. Bearing: Retaining alternatives does not require Pareto selection: a sweep of weighted sums recovers the same trade-off set with less machinery. Narrowed (RP-091): the guarantee is for the convex case (Sec 2, informal theorem); there a weight sweep can stand in for Pareto selection, but one fixed weighting is not a sweep.
   465> - C14-R2 contrary: Random Hypervolume Scalarizations for Provable Multi-Objective Black Box Optimization (Abstract; Sec 1): Drawing random hypervolume (Chebyshev-type) scalarizations from a suitable distribution provably converges to the whole Pareto frontier with O(sqrt(T))-order hypervolume regret, so scalarization-based search can recover all trade-offs. Bearing: Single-score scalarizations, randomized over weights, retain the full set of trade-offs, so explicit Pareto retention is one option, not a necessity. Narrowed (RP-091): a randomized family of scalarizations is many scores, not one fixed weighting; it supports the concession that other scalarizations can recover trade-offs. Round-3 review nuance: the objective is the hypervolume of the whole set of chosen inputs, so the method still returns and scores a set; it shows randomized scalarizations can drive search to the full front, not that a single score can replace retaining a set.
   466  - C14-R2 contrary: In Defense of the Unitary Scalarization for Deep Multi-Task Learning (Sec 1 contribution bullet (p. 2); Sec 4.1.1-4.1.3, Figs 1-3 (pp. 5-6); Sec 4.2, Fig. 4 (p. 7)): No specialized optimizer consistently or significantly outperformed unitary scalarization with standard regularization on any benchmark; on MT50 one unitary-scalarization run took about 15 hours versus more than a week for PCGrad, MGDA and GradDrop. Bearing: In training, a single unweighted score matched Pareto-seeking multi-task optimizers on five benchmarks (a concurrent independent study alongside Xin et al., both NeurIPS 2022); both arms return one trained model (MGDA seeks one Pareto-stationary point) judged by averaged metrics, so it says nothing about retaining a set of candidates.
   467  - C14-R2 contrary: Pareto Optimization or Cascaded Weighted Sum: A Comparison of Concepts (Sec 4.1 "Number of Objectives", Fig. 9 (pp. 179-180); Sec 5 Conclusions (pp. 182-183); Sec 4.3.3 repeated optimization (pp. 181-182)): Approximating a Pareto front needs s^(k-1) support points: for 5 objectives 625 (5 per axis) or 2401 (7 per axis); for repeated, automated tasks with known regions of interest the front is not required and a cascaded weighted sum concentrates effort there; both methods have their place. Bearing: A five-objective front needs on the order of 625 (5 per axis) to 2401 (7 per axis) points to be represented, so a nondominated subset of a ten-candidate pool is a sparse sample, not a retained front; the authors favour a weighted (cascaded) score for repeated automated tasks with known regions of interest. Caveats (round 4): the comparison is conceptual and against a cascaded weighted sum, i.e. a weighted sum combined with epsilon-type constraints, not a plain fixed weighted sum; its advantage is lower optimization cost, which does not apply to ranking a fixed pool of ten; that MidiGenesis briefs have a known area of interest is not shown.
   468  - C14-R2 contrary: Scalarization for Multi-Task and Multi-Domain Learning at Scale (Abstract; Sec 1 key conclusions C2-C4 (p. 2); Sec 5 (pp. 8-10), Table 1 (p. 9), Table 2 (p. 10); Sec 6): Uniform scalarization is on par with costlier optimizers per prior work; tuning the scalarization weights is crucial under strong task imbalance; gradient conflicts occur naturally but are scarcely affected by the weight choice; population-based weight search scales the tuning. In its own comparison (Sec 5, Tables 1-2), PBT-tuned weights beat all MTO methods on DomainNet; on CelebA differences were very narrow, with PB2-tuned weights and CAGrad best and comparable (average 91.28 and 91.27, GradDrop also 91.27; PBT 91.21, below CAGrad and uniform 91.23); Sec 6 concedes scalarization finds only convex parts of the front, though not seen in practice. Bearing: Mixed: a tuned single scalarization suffices in practice at scale (opposes Pareto retention as a necessity), while the weights matter under task imbalance (supports the fixed-weighting caveat).
```

`docs/lab/paper/counterarguments.md` lines 463-469

```
   463  - C14-R2 contrary: What if we increase the number of objectives? Theoretical and empirical implications for many-objective combinatorial optimization (Allmendinger, Jaszkiewicz, Liefooghe, Tammer; Computers & Operations Research 145:105857, 2022) (Sec 3.1 Fig. 1; Sec 3.2 Eq. (1), Figs. 4-5; Sec 5 Conclusions (arXiv 2106.03275 v1 read, cache sha256 cc8ed134bd15ffb482e74f1aa987c0439072c5d8559c24f044784987bcb6b311)): On multi-objective NK landscapes the share of Pareto-optimal solutions grows from under 5% with 2 objectives to about 50% with 7 and over 99% with 20; in random populations of 10, more than 90% are nondominated with 6 or more objectives, so dominance loses selection pressure. Bearing: With many metric objectives nearly every candidate is retained, so Pareto retention degenerates unless objectives are few, aggregated or paired with a strong diversity/preference method.
   464  - C14-R2 contrary: Do Current Multi-Task Optimization Methods in Deep Learning Even Help? (Abstract; Sec 2 (scalarization theorem, informal); Sec 4 (translation and vision experiments)): Across language and vision multi-task problems, specialized multi-objective optimizers did not reach any trade-off point that a sweep of weighted-sum scalarizations could not; tuned scalarization matched or beat them, and in the convex case properly chosen scalarization cannot be outperformed. Bearing: Retaining alternatives does not require Pareto selection: a sweep of weighted sums recovers the same trade-off set with less machinery. Narrowed (RP-091): the guarantee is for the convex case (Sec 2, informal theorem); there a weight sweep can stand in for Pareto selection, but one fixed weighting is not a sweep.
   465  - C14-R2 contrary: Random Hypervolume Scalarizations for Provable Multi-Objective Black Box Optimization (Abstract; Sec 1): Drawing random hypervolume (Chebyshev-type) scalarizations from a suitable distribution provably converges to the whole Pareto frontier with O(sqrt(T))-order hypervolume regret, so scalarization-based search can recover all trade-offs. Bearing: Single-score scalarizations, randomized over weights, retain the full set of trade-offs, so explicit Pareto retention is one option, not a necessity. Narrowed (RP-091): a randomized family of scalarizations is many scores, not one fixed weighting; it supports the concession that other scalarizations can recover trade-offs. Round-3 review nuance: the objective is the hypervolume of the whole set of chosen inputs, so the method still returns and scores a set; it shows randomized scalarizations can drive search to the full front, not that a single score can replace retaining a set.
   466> - C14-R2 contrary: In Defense of the Unitary Scalarization for Deep Multi-Task Learning (Sec 1 contribution bullet (p. 2); Sec 4.1.1-4.1.3, Figs 1-3 (pp. 5-6); Sec 4.2, Fig. 4 (p. 7)): No specialized optimizer consistently or significantly outperformed unitary scalarization with standard regularization on any benchmark; on MT50 one unitary-scalarization run took about 15 hours versus more than a week for PCGrad, MGDA and GradDrop. Bearing: In training, a single unweighted score matched Pareto-seeking multi-task optimizers on five benchmarks (a concurrent independent study alongside Xin et al., both NeurIPS 2022); both arms return one trained model (MGDA seeks one Pareto-stationary point) judged by averaged metrics, so it says nothing about retaining a set of candidates.
   467  - C14-R2 contrary: Pareto Optimization or Cascaded Weighted Sum: A Comparison of Concepts (Sec 4.1 "Number of Objectives", Fig. 9 (pp. 179-180); Sec 5 Conclusions (pp. 182-183); Sec 4.3.3 repeated optimization (pp. 181-182)): Approximating a Pareto front needs s^(k-1) support points: for 5 objectives 625 (5 per axis) or 2401 (7 per axis); for repeated, automated tasks with known regions of interest the front is not required and a cascaded weighted sum concentrates effort there; both methods have their place. Bearing: A five-objective front needs on the order of 625 (5 per axis) to 2401 (7 per axis) points to be represented, so a nondominated subset of a ten-candidate pool is a sparse sample, not a retained front; the authors favour a weighted (cascaded) score for repeated automated tasks with known regions of interest. Caveats (round 4): the comparison is conceptual and against a cascaded weighted sum, i.e. a weighted sum combined with epsilon-type constraints, not a plain fixed weighted sum; its advantage is lower optimization cost, which does not apply to ranking a fixed pool of ten; that MidiGenesis briefs have a known area of interest is not shown.
   468  - C14-R2 contrary: Scalarization for Multi-Task and Multi-Domain Learning at Scale (Abstract; Sec 1 key conclusions C2-C4 (p. 2); Sec 5 (pp. 8-10), Table 1 (p. 9), Table 2 (p. 10); Sec 6): Uniform scalarization is on par with costlier optimizers per prior work; tuning the scalarization weights is crucial under strong task imbalance; gradient conflicts occur naturally but are scarcely affected by the weight choice; population-based weight search scales the tuning. In its own comparison (Sec 5, Tables 1-2), PBT-tuned weights beat all MTO methods on DomainNet; on CelebA differences were very narrow, with PB2-tuned weights and CAGrad best and comparable (average 91.28 and 91.27, GradDrop also 91.27; PBT 91.21, below CAGrad and uniform 91.23); Sec 6 concedes scalarization finds only convex parts of the front, though not seen in practice. Bearing: Mixed: a tuned single scalarization suffices in practice at scale (opposes Pareto retention as a necessity), while the weights matter under task imbalance (supports the fixed-weighting caveat).
   469  - C14-R3 contrary: Quality Diversity (Sec 1 (p. 3)): Some diversity characterizations make finding the best solutions harder. Bearing: Near-duplicate suppression depends on a valid musical similarity measure.
```

### Candidate items

**A. MG-585** Online-offer default policy

- Scope: Owner amendment 2026-12-01: the app offers AI generation first and connects only after the person accepts and consents; visible offline fallback; update constitution, CLAUDE.md, privacy docs and offline probes
- Acceptance: Zero outbound connections before acceptance (probe); fallback always announced; no silent remote-to-remote switch

**B. MG-853** Checks batch: docs check, MGL grammar, release docs and online-offer docs

- Scope: Port these checks to `mg_repo_check` subcommands (one subcommand per script, same options where the tests pass them, same defect wording where a test or a guide matches it) and switch their CTest registrations to the subcommand under the same test names: docs_check.py (the program runs it verifies are executed by a `cmake -P` driver with execute_process; mg_repo_check compares the captured outputs), check_mgl_grammar_doc.py, release_docs_check.py, online_offer_docs_check.py. docs_check's sample regeneration keeps the sample files byte-identical. The Python harnesses under tests/scripts/ that drive the ported checks (the 'via harness' column of docs/lab/process/cleanup-2026-12/scripts-inventory.md) are folded in: a negative case becomes a fixture file plus a `WILL_FAIL` or `PASS_REGULAR_EXPRESSION` test, a multi-step case becomes a `cmake -P` driver; no harness stays in Python. Parity before deletion: before a Python or PowerShell file is deleted, its C++ or CMake replacement is run beside it on the current tree and on every planted negative fixture of its tests, and both verdicts (exit code and the defect lines) are recorded in .autonomy/evidence/<MG>/parity.md; the old file is deleted in the same commit that switches its CTest registration; `ctest --preset windows-msvc-release -N` lists exactly the same test names before and after (the list diff is recorded). Portable rule (owner, docs/lab/process/scripts-consolidation-plan.md): standard C++20 plus CMake and CTest only; no windows.h, COM, .NET, Win32 calls, `cmd` or `powershell` in the new code or its CMake; running programs, timeouts, logs and hashes go through CMake (`execute_process`, `file(SHA256)`, `string(JSON)`) and CTest (`TIMEOUT`, fixtures, `WILL_FAIL`, `PASS_REGULAR_EXPRESSION`, `SKIP_RETURN_CODE`); Qt-free, offline, no download
- Acceptance: every listed CTest name still exists and passes on main, each negative test still fails on its planted defect, the parity record shows identical verdicts for all 4 ported scripts, `git ls-files` no longer lists them or their harnesses, and governance.r6_repo_check_batch_parity passes; tests named here pass; `ctest --preset windows-msvc-release -R "^(docs\.check|docs\.mgl_grammar_complete|docs\.mgl_grammar_complete_negative|governance\.release_docs|governance\.release_docs_negative|docs\.online_offer_policy|governance\.r6_repo_check_batch_parity)"` passes

**C. MG-647** Objective-conflict diagnostic, Chebyshev ranking and unknown policy

- Scope: Before Pareto ranking report pairwise objective conflict (Kendall tau over the pool) and front size; add Chebyshev scalarisation and a weight sweep as selectable rankers; one documented policy for unknown values used by every ranker, with the missingness rate reported
- Acceptance: Known pools give expected tau and fronts; all rankers use one unknown policy; missingness rate printed; `ctest --preset windows-msvc-release -R "^(core\.r6_objective_conflict|core\.r6_chebyshev|core\.r6_unknown_policy)"` passes

## M65

### Source passage

`docs/lab/paper/v2/decision-rules.md` lines 1-40

```
     1> # Paper v2 decision rules (RP-184, preregistered 2026-12-05)
     2> 
     3> Written on 2026-12-05, before any Round 6 registered run and before any output of the evidence pack (R6-090) exists.
     4> These rules turn the pack into Paper v2 claim grades. They are frozen by the sha256 recorded in
     5> `specs/rp-184-paper-v2-prebuild/status.md` (hash of the committed blob). This file is never edited after the freeze;
     6> any departure when the rules are applied is a deviation logged in `docs/lab/paper/v2/deviation-log.md` (rule D-1).
     7> 
     8> Sources (read-only): frozen entries `docs/lab/round6/experiments-r6.md` (42 entries, their Conventions and Index);
     9> evidence-pack schema from `docs/lab/round6/prompts.md` (R6-002 runner, R6-090 pack, R6-127 validated methods, R6-230
    10> evidence build, R6-242 family and claim table, R6-243 reproduce) and the frozen claim-table rules R1-R5 of
    11> `docs/lab/engineering/rounds/round6/claim-table-rules.md` (MG-666); current grades from the round 2 table of
    12> `docs/lab/paper/peer-review/claim-strength.md`; reason status from `docs/lab/paper/assertionoutline.md`.
    13> 
    14> These rules do not replace the R6-002/R6-242 claim-table rules (statuses `newly backed`, `measured: contrary`,
    15> `measured: null`, unchanged); they consume them. A reason can gain a link only where R6-242 says `newly backed`.
    16> 
    17> ## 1. Grades
    18> 
    19> **G-1 Reason grade.** Computed from the reason state (direct links, counted links, conceded flag, design-property
    20> flag, fallen flag, unanswered-objection flag), first matching line wins:
    21> 
    22> | Grade | Condition |
    23> |---|---|
    24> | D | counted links = 0, or a major objection is unanswered (including a fallen reason whose frozen narrowing was not applied, O-4) |
    25> | C | fallen (O-4), or the reason is a design property, or direct links = 0 and the claim rests on design (G-3) |
    26> | B | conceded, or direct links < 2 |
    27> | A | otherwise (at least 2 direct counted links, not conceded, not a design property) |
    28> 
    29> **G-2 Claim grade.** The worst reason grade of its four reasons, then capped by the claim-level flag: cap B where the
    30> claim text carries a claim-level concession or declares its evidence few, unreplicated or preprint-only; cap C where the
    31> claim is declared design rationale or a design proposal. Order A < B < C < D (worse is later).
    32> 
    33> **G-3 Current flags (from the round 2 table and the outline; fixed by this file).**
    34> 
    35> - Conceded reasons (14): C01-R3, C05-R1, C05-R4, C06-R2, C08-R4, C11-R2, C12-R1, C12-R3, C13-R1, C17-R2, C19-R3,
    36>   C20-R1, C20-R3, C20-R4.
    37> - Design-property reason (1): C07-R2.
    38> - Claims resting on design (for the "direct = 0" line of G-1): C07, C09, C10, C11, C18.
    39> - Claim cap B (9): C01, C02, C03, C08, C12, C14, C15, C16, C19. Claim cap C (4): C09, C10, C11, C18. No cap: C04, C05,
    40>   C06, C07, C13, C17, C20.
```
[passage cut at 40 lines]

### Candidate items

**A. MG-822** E39 specification curve over the final confirmatory primaries

- Scope: Run E39 after the R6-230 evidence build and after every experiment feature whose entry has a claim family has recorded its registered run: descriptive specification curves for the final confirmatory primaries, that is every primary in a claim-reason family of the frozen R6-123 registry, over the analysis choices frozen in E39, from stored raw data only; reanalysis, census, check and by_construction entries are not included; weight census (descriptive), no family, no p-value, moves no claim reason
- Acceptance: Registered analysis ran; result recorded (including null or contrary) with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e39)"` passes; done when the registered analysis of E39 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**B. MG-1121** F43-D0 Paper merge by research's map

- Scope: research performs the merge of research-owned text by its map (research map e34ec8af3: 562 -> 19; 527 into topics, 7 records, 28 deleted); engineering only lands it through gates once D1-D6 (MG-1115..MG-1120) are done for the files they block; `v2/equivalence-checklist.md` content goes to engineering's testing volume (MG-1114), not topic 5. Also needs X06 and research's closing verdict (not ledger ids). Owner 2026-12-10 09:26 EST: "researches merge plan, but dont lose the assertion outline". the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e), id D0. Group G22 (Wave 5). Start: X06. Files: docs/lab/paper (research-owned). Shared files: none
- Acceptance: research's final set present (19); `assertionoutline.md` kept whole (20 claims, 80 reasons, every E-line; census of claim ids, reason ids and evidence keys with locators identical before and after; any reshaping refused without a separate owner decision); the 8 records and `deviations.md` byte-unchanged (append-only rows excepted); hash-pinned working files deleted only after X06 plus amendment 11 a, each with a locator row whose `git show <commit>:<path> | sha256sum` matches the recorded pin; the feature's spec names the tests for each

**C. RP-184** Paper v2 pre-build before the R6-090 evidence pack: preregistered claim decision rules, 20x4 regrade worksheet keyed to frozen entries and Holm families, sections 5-7 drafted against the evidence-pack schema with marked placeholders, red-team and fact-check briefs

- Scope: Paper v2 pre-build before the R6-090 evidence pack: preregistered claim decision rules, 20x4 regrade worksheet keyed to frozen entries and Holm families, sections 5-7 drafted against the evidence-pack schema with marked placeholders, red-team and fact-check briefs
- Acceptance: specs/rp-184-paper-v2-prebuild: docs/lab/paper/v2/ with decision rules committed before any Round 6 result exists, a worksheet covering all 80 reasons mapped to frozen entries/families or marked unmoved, section drafts whose every number is a placeholder tied to a schema field, red-team and fact-check briefs; manuscript.md unchanged; 0 unticked checklist items

**D. MG-952** `mg_evidence run` rendering: result.md, the wording guard, the deviation report and the manifest

- Scope: Moves result.md rendering, the null-result wording guard, deviations.md and manifest writing from run_experiment.py into `mg_evidence run`. Equivalence-checklist.md section 5 row(s) O2 (run manifests) and O5 (wording lint). Repository tooling in mg_evidence (tools/evidence; links mg_core only, never Qt, no network connection, git through the existing process helper), canonical JSON with schemas under docs/cli/schema/. The Python it replaces stays as the oracle until the removal group R makes it a thin wrapper
- Acceptance: result.md and deviations.md are byte-identical to run_experiment.py on mock runs and manifests differ only in the 5.3 fields; the wording guard flags the same planted null-result sentences (one per banned wording); rows O2 (run manifests) and O5 (wording lint) with their planted cases; acceptance is research's equivalence-checklist.md section 5: old vs new only on mock or dry-run runs on dev and synthetic data and on dev operator transcripts with planted copies (5.1), never registered mode, the holdout, its backup or the sealed briefs, and the slot agent never runs a registered entry on registered inputs; compared mechanically by `mg_evidence equiv`; rule 5.3: only the manifest and journal fields listed in the path map before merge as code identity may differ, and any other difference returns the group; the row's planted cases give the same verdict and record old and new; path-map rows (old path, new command, commit, test names) and the orchestration section of the equivalence report are delivered and research checks them at merge; tests named here pass; `ctest --preset windows-msvc-release -R "^(evidence\.r7_run_rendering)$"` passes

**E. RP-188** RC1 internal first draft and review (manuscript + technical report)

- Scope: Finish the internal draft now (steer §5 item 5): REV-16 split, line reviews b115/b118/b139, fix logs b123/b142. No RC1 outcome text before T6. Origin/state: new (audit RP-188); folds RP-C (R19-10, 25-27); in progress: b142 log and ms/TR edits uncommitted. bound 2026-12-10 from alloc-research.md (owner 18:05 'Draft and bind tonight'); steer.md 844e3741f.
- Acceptance: Every b139 finding (0 blocker, 5 major, 12 minor) and b133 consistency item dispositioned with commit; a non-writer re-check, committed with file:line citations, finds 0 unsupported and 0 contradicted claims; 0 outcome sentences; RC1 slots are placeholders

**F. MG-1122** F43-D7 Research files outside the paper

- Scope: placeholder for research's second map (rulings 26.6: the other `docs/lab` research folders); scope, readers and acceptance are taken from that map when it lands (a wording note then, no new id); the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e), id D7. Group G22 (Wave 5). Start: after research's second map. Files: from that map. Shared files: none
- Acceptance: to be filled from research's second map; the feature's spec names the tests for each

**G. MG-820** Paper v2 claim table with Holm computed once per family

- Scope: Part (b) of the Paper v2 evidence pack. `family_holm.py` reads every committed result file and, for each claim reason that is the family of at least one entry, applies Holm once over the raw p values of the preregistered members of that family (Holm's m is the preregistered number of members: a member that ended not_run or not_estimable counts with p = 1 and is named; m is never reduced to the members that ran), and applies the round-level rule (Any round-level statement (the frozen round-level threshold: at least six reasons newly backed (RP-175 expects about 6-8 non-trivial primaries to pass)) uses Holm across all registered primaries (m = the number of registered primaries with a claim family); the per-reason families stay as they are), writing family-table.json; individual result files are never rewritten. `claim_table.py` then writes claim-table.md and .json: for every reason C01-R1..C20-R4 of docs/lab/round6/inventory.md, the before status (the inventory row as frozen at the round start), the entries that target it with weight, family, moves, raw p, Holm-adjusted p, support_rule and outcome, and the after status by the rules R6-002 froze in docs/lab/engineering/rounds/round6/claim-table-rules.md before any registered run (newly backed only through a contrast entry whose family is the reason and whose support_rule holds on the adjusted p, with no contrary contrast; any contrary gives `measured: contrary`; census, check, by_construction and reanalysis entries are listed as checks or descriptions and never change a status; a shipped instrument never does). The round-level count of newly backed reasons, decided with Holm across all registered primaries, is printed against the frozen threshold (at least six reasons newly backed (RP-175 expects about 6-8 non-trivial primaries to pass)). Nothing is proposed into or applied to the paper
- Acceptance: On synthetic results: Holm over a three-member family equals the reference implementation; a not_run or not_estimable member is named and counted with p = 1 (m stays the preregistered member count); the round-level count uses Holm across all registered primaries; a contrast support with its rule holding yields `newly backed`, a contrary in the same family yields `measured: contrary`, a reanalysis or check support yields no status change, a build feature with passing tests and no entry yields `untested`; the rules file hash equals the one R6-002 froze; every inventory reason appears once; tests named here pass; `ctest --preset windows-msvc-release -R "^(governance\.r6_family_holm_once|governance\.r6_claim_table_rules|governance\.r6_claim_table_no_instrument_backing|governance\.r6_claim_table_weights)"` passes

## M66

### Source passage

`docs/lab/ep-pilot/BIBLE.md` lines 18-27

```
    18  - Meter: 4/4 throughout. A 3/4 closer was considered and dropped because the motifs are written in 4/4 (see
    19    REPORT.md, "motif reuse across meters").
    20  
    21> ## 3. Harmonic signature
    22> 
    23> **bVI - bVII - I** (in major: Bb - C - D in D major; in minor its natural form VI - VII - i: G - A - Bm). Every
    24> track uses it at least once as a loop ending that resolves onto the tonic at the next downbeat, or in its outro.
    25  
    26  ## 4. Instrument palette (General MIDI) and whole-mix register layout
    27  
```

`docs/lab/ep-pilot/BIBLE.md` lines 44-52

```
    44  THEME TIDE { MOTIF F5 E5 D5 C5 Bb4 C5 D5 E5 D5; RHYTHM 1/4. 1/8 1/4 1/8 1/8 1/4. 1/8 1/4 1/4 }
    45  '''
    46  
    47> - **BEACON** (2 bars, rising call). Harmonic context **I | V** (D | A): strong beats A4, F#5 | E5, A4 are chord tones.
    48> - **TIDE** (2 bars, falling stepwise sigh). Harmonic context **bVI | bVII** (Bb | C): strong beats F5, D5 | C5, E5;
    49>   its last note D5 resolves onto I at the next downbeat. TIDE carries the harmonic signature.
    50  - Each is half a 4-bar loop, so a hook is "motif (2 bars) + own continuation (2 bars)", or the motif augmented x2.
    51  
    52  ### Transformation rules (what MGL 1 supports and what keeps the motifs in key)
```

### Candidate items

**A. MG-630** Cross-track album metrics

- Scope: Measure album motif recurrence across tracks (transposed or inverted) and the energy, tempo and density curves across the track list (research EP-9)
- Acceptance: An album motif reused in at least 2 tracks of a fixture EP is detected; curves match hand-computed values

**B. MG-695** Album checks: palette, signature, arc baseline and order profiles

- Scope: Check the declared album palette and harmonic signature on realised tracks (today album.cpp:266-284 only validates and stores them and album_metrics.cpp never reads them; claims-code item 1, RP-168); arc check reports a shuffled-order baseline distribution; more than one arc template (album.cpp:254 accepts only `classic-v1`) and order profiles selectable (not one hard-coded arc); cross-track duplication screen with a stated threshold
- Acceptance: Palette violations flagged; arc report shows observed vs shuffle percentile; duplication threshold reported; `ctest --preset windows-msvc-release -R "^(core\.r6_album_palette|core\.r6_album_arc_shuffle|core\.r6_album_dup_screen)"` passes

**C. RP-135** Argument C18: A shared album plan can coordinate measurable cross-track constraints while retaining dive

- Scope: Argument C18: A shared album plan can coordinate measurable cross-track constraints while retaining dive
- Acceptance: After the C18 evidence tasks: write the claim's argument in argument-map.md - claim as finally worded, warrant (why the four reasons together entail it), scope qualifiers, the strongest counterargument from counterarguments.md with rebuttal or concession, the experiment results (X1-X7) that bear on it, and its links to other claims (which claims it supports or depends on) in the combined thesis. Independent adversarial check of the node; manuscript sentences updated to match. Every finding of the red team RP-155 (evidence/literature/redteam-C18.json) is answered in the node and in evidence/literature/C18.json (rebuttal with evidence, narrowed wording, concession or dropped reason); the node may not close while a finding is unanswered.

**D. MG-1071** F16-b Imported motif, audition and MGL fold diagnostic

- Scope: imported motif, constraint conflict, audition; opt-in MGL fold diagnostic; `relation` field on melody.vary. Handle F16-b; group G16 (Wave 3). Start: PRE. Files: src/mgl/directives.cpp, src/mcp/melody_tools.cpp. Shared files: S20b. Draft predecessors: MG-1070
- Acceptance: R8F16-AC04, AC05, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each

**E. MG-629** Album layer

- Scope: Add an album object with a bible (motifs, harmonic signature, palette, tempo band, key set) and a track list with arc slots, sequencing by an arc template with key flow as a soft tie-break, stored in the durable workspace and exported as a folder of .mid/.mgl files with a manifest (research EP-8)
- Acceptance: A 4-track fixture album round-trips, sequences deterministically by the arc template, the arc check reports the template match with energy defined as bar-weighted plan ENERGY plus notes per second and mean velocity with a margin, and it exports a manifest; every edit goes through the workspace service

## M67

### Source passage

`docs/lab/research-review-audit/agents-1210b/b85-r6-research-input.md` lines 457-463

```
   457  |---|---|---|---|
   458  | T01 plan exhaustion | "Counter automatic continuation ... bounded explicit option, not proven benefit." | **Accept.** Our acceptance ("exactly 1 continuation") read as automatic. It becomes an opt-in option, off by default, reserved before the send, with zero sends on a refusal. The 1.25 x rule (b40 §4) is labelled a planning heuristic: it is computed from completed plans, so it is biased low (R5 point, I). | Read the MG-1128 feature-test log at the gated revision: a planted 8192 stop gives one failure code; a continuation happens only with the flag on; the spy count is 0 on a reserve shortfall; the plan limit is separate from the cumulative limit (re-check budget.cpp:174, :407-408 at that revision). Evidence: the ctest log plus one mock result.json. |
   459  | T02 truncation | "§70 reports 39 truncated answers, not 39 distinct songs." | **Accept** the count wording (V: register item 10 counts role answers; b81 §2.7 says the after-the-fact figure is truncated sends per cell, an upper bound on roles that fell back). **Counter the owner mapping:** the fix is MG-1141 (allocated; b81), not MG-1128/1079/1134. MG-1079's 4096 is the album bible (crosswalk §3, V). **Accept** the explicit fallback event/role/count (b81 §2.2 already has a `fallback` event, a warning and a GUI notice) and "byte-identical" meaning the unchanged canonical output, with new fields allowed (b81 test T13). | Verify b81 tests T1-T16 at the gated MG-1141 revision, including T8 (a resume counts 1, not 2) and T12 (no automatic resend). Verify the Q11 oracle (b81 §2.5) on planted cells. For lines already run, count truncated sends per cell from the final folder's `wire.jsonl`, never `-segN-copy` (b81 §2.7), reported as process fields with the §70.3 wording. |
   460> | T03 loop limits | "Test early natural exit (not always three sends), malformed final and restart." | **Accept.** Our test planted only `never_ends`. Three cases are added: a natural end at turn 1 (1 send, no final turn), a malformed final turn (a code and 0 further sends) and a restart. No claim about the best N (R5; V: R-1 used 2 iterations, RUL §20.7). | Check spy counts on four mock scripts (never_ends = 3, early_exit = 1, malformed_final = 3 then stop, crash-resume = no resend), from the MG-1101/MG-1133 test logs at the gated revision. |
   461  | T04 full-song | "Mock evidence not actual full-song model completion." | **Accept.** Research writes the hard rubric (Q1-Q10, plus Q11 from b81 §2.5). Draft, commit and export are kept apart. A pass is "a complete F16 song", not a song of commercial length. | Write the oracle fixtures with independently computed verdicts: missing window, out-of-window note, empty track, tail silence at the end of track, a stuck note (note-on with no note-off, kept apart from same-pitch overlap, R5 §4), and controls. Verify that no product code is linked, and that the .mid sha256 equals result.json on a mock run. |
   462  | T05 repair | "Count 0/1/2/never plus 'not attempted' if halt." | **Accept.** A fifth state, `not_attempted`, is added for windows after a halt. The product default (1 repair) stays apart from the study's equal 2 repairs (R5 §4 X3; b74 M6 marks this open, and research proposes 2 in the study, equal across arms, with the product default unchanged). | Verify that a planted five-window mock gives 1/1/1/1/1 across {0, 1, 2, never, not_attempted} under the halt rule, and that the frozen rule is printed in result.json. Research checks the study settings line shows 2 in both arms. |
   463  | T06 native repair | "Only unambiguous hard constraints ... never lock, off by default and off in both study arms." | **Accept.** It matches our requirement and adds two points: ties are refused, and the option is off in both arms. E50 is a motivation only (V: its repairer is mechanical). The owner (R5 suggests MG-1057) is the lead's choice. MG-1057 also appears under T18 as a lock item (V, crosswalk T18). | Provide a planted corpus per hard class with an independently computed minimal edit or refusal code, and the tie cases. Check with the MG-1102 lock oracle (goldens G01-G21) that lock cases change 0 notes. Verify that the study build's settings line shows the option off in both arms. |
```

`docs/lab/research-review-audit/agents-1210b/b85-r6-research-input.md` lines 853-859

```
   853     (`i.code`), without the earlier draft (`full_song_workflow.cpp:178-183, 389, 414-415`). A provider or tool-loop
   854     failure returns an error at once and uses no repair (`:393, 403`); only an unparsable or ingest-rejected answer
   855     is repaired. After the repairs run out, an object answer is passed on and quarantined and the route continues with
   856>    the next window (`:417`). The tool loop allows 8 provider calls per attempt by default (`toolloop.h`
   857     `maxIterations = 8`); no MG-1101 final no-tool turn exists at this pin (no match for it under src/include). The
   858     plan-only variant sends exactly one request per attempt, so the b75 P+ in-attempt check-and-revise turn does not
   859     exist yet.
```

### Candidate items

**A. MG-1101** F39-E Final turn without tools at the tool-loop limit

- Scope: final turn without tools at the tool-loop limit. Today `runToolLoop` (src/ai/toolloop.cpp:66 clamps maxIterations to 1..32; :190 returns `tool.loop_limit`) ends the cell with no final answer. New behaviour: when the limit is hit, send exactly one request with tools withheld. Its worst-case cost (max output tokens at the provider price) is reserved before the request. Its outcome is a valid answer or an invalid outcome with a reason, and it is journaled so a resume never sends it again (never a resend). Tests on a mock provider and transport spy: (1) the limit is hit; (2) exactly one tools-withheld request follows (the spy counts 1, the request has no tool list); (3a) a valid final answer is accepted; (3b) a tool call or malformed reply in the final turn gives an invalid outcome with no further request; (4) a reserve shortfall refuses the final turn before any send; (5) resume after a crash between the final send and its result records uncertain and does not resend. `studio_toolsafety_limits.cpp` scripts never_ends/repeat_call get the new expected sequence. Handle F39-E; group G18 (Wave 4). Start: X06; backlog only, never on the frozen build. Files: src/ai/toolloop.cpp, include/midigenesis/ai/toolloop.h (an option such as finalTurnWithoutTools, default on only for the post-X06 build), src/mcp/studio/studio_toolsafety_limits.cpp, src/cli/studio_toolsafety_inject.cpp (code mapping), toolloop journal hooks. Shared files: none (toolloop.cpp has no other Round 8 writer). Draft predecessors: MG-1079 (reserve), MG-1078 (transport spy)
- Acceptance: R8F39-AC02, AC03 (spec item from the RP-031 A+B research finding; appended id so no row is renumbered) (round8-master-plan.md section 6); the feature's spec names the tests for each

**B. MG-704** Tool-call budget and loop-limit probes

- Scope: `midigenesis_ws studio toolsafety limits --json`: adversarial mock scripts that never end their turn, repeat the same call, fan out more calls per turn than maxToolCallsPerTurn, alternate invalid inputs, exhaust the MG-199 quota buckets, and spend past a role share or the run reservation mid-loop; each run records provider calls, tool calls, terminal code (tool.loop_limit, tool.too_many_calls, tool.invalid_input, quota, budget) and reserved vs counted spend; benign scripts give the false-trip rate
- Acceptance: Every adversarial script terminates within its configured limit with the documented code; counted spend never exceeds the reservation; benign scripts never trip a limit; a planted off-by-one in a test build is caught; `ctest --preset windows-msvc-release -R "^(core\.r6_limit_probe|cli\.r6_toolsafety_limits)"` passes

**C. MG-1098** F41-D Final readiness

- Scope: final readiness (7): drift/lineage reuse, signoffs, owner decision, research protocol handoff. Handle F41-D; group G22 (Wave 5). Start: X06. Files: release_readiness data. Shared files: S1. Draft predecessors: MG-1097, MG-1100, MG-1002. Later-id ordering (kept out of the Dependency line): MG-1100
- Acceptance: R8F45-AC01, AC02, AC06, R8F42-AC03 (round8-master-plan.md section 6); the feature's spec names the tests for each

## M68

### Source passage

`docs/lab/paper/argument-nodes/C02.md` lines 17-23

```
    17    motivates checkable targets, not better MidiGenesis structure.
    18  - **Experiments:** X6 (metric check, not C02 evidence): shuffles lowered motif_recurrence 24/24, phrase_development
    19    19/24. X1: 60/60 identical compiles. X2 (post hoc; mainly C01): structured 24/24 vs prose 6/24 presets.
    20>   No X compares plan-driven with flat generation, measures quality or budget-matches resampling.
    21  - **Edges:** supports C17 (R1, R3: section recurrence, boundaries) and C15 (R2: motif recurrence); relates to C03;
    22    qualified by C13 (metrics are diagnostics).
    23  
```

`docs/lab/paper/argument-nodes/C02.md` lines 58-65

```
    58  - Edges confirmed: C17 and C15 list "supported by C02"; C03 says "relates to C02"; C13 says "qualifies C02"; the C01
    59    edge was dropped from both nodes as non-inferential (edges reconciliation, 2026-12-03; rechecked RP-002 phase 11).
    60  - Weng et al. and Yin 2022 (cached by the red team) were not read and are not used.
    61> - Experiments that would answer the red team: plan-driven vs flat generation with a listening guard; validator
    62>   feedback vs budget-matched resampling with the same validator, in music.
    63  - word trim 2026-12-03 (no content change)
    64  
    65  **Check:** completed: the lead check is the independent review rounds 3-5, latest evidence/literature/review-round5-C02.json
```

`docs/lab/paper/argument-nodes/C17.md` lines 9-19

```
     9  - **Qualifiers:** symbolic music; R1 plan evidence phrase-scale; R2 conceded, two pop corpora, upper bound a design
    10    caution; R3 conformance, not transition quality, boundaries disputed; R4
    11    score-level, tonal tension only (no engine realises our TENSION).
    12> - **Strongest counterargument:** plan-shaped metrics are circular, the plan not shown to help: TOMI's arms
    13>   shared a given section sequence and its LLM without reuse links matched or trailed random schema filling (ILS);
    14>   Museformer scored best on full-song structure without a plan; M6(GPT)3 has no plan ablation. **Response:**
    15>   conceded; narrowed to checkable targets; no LLM judge scores adherence (Suri: judges agreed 24-39%).
    16> - **Experiments:** none tests plans. X2: tempo, declared key, metre at ceiling; duration scored for prose only. X3: `energy`
    17    weak. X6: shuffles lowered motif_recurrence 24/24 (construct check). X1 (72/72, 60/60): repeatable realisation
    18    only. X8: 176 recorded LLM plans copy stated key, hinted tempo (metadata, unchecked). X4, X5, X7 not bearing.
    19  - **Edges:** depends on C01 (plan layer), C03 (engines realise sections; MorpheuS shared); supported by
```

### Candidate items

**A. MG-783** E02 plan ablation suite: brief-level adherence and off-target effects

- Scope: Run E02 through the studio CLI (R6-061: `studio reproduce` R6-009, `studio adherence` R6-007, `studio analyze`): full plan vs flat (primary), THEME stripped and REGISTER off (FOLLOW HARMONY is in 0 of 183 recorded plans and the engine-dependency ablation would need an engine change, so neither is run), on three input strata that are never pooled: the R6-004 songs and briefs (primary; their briefs state section count and order; LLM-written, by a Claude Code agent session), the accepted Claude-written MG-286 plans and the accepted Qwen plans (scored against the frozen R6-220 attribute sidecar of their tuning prompts, which state no sections). Primary: brief-level form adherence of the realised song (segment count and order against the brief's section targets, on a notes-only segmentation of the realised notes by the frozen stdlib script scripts/experiments/e02/analysis.py, which ignores the plan's SECTION statements and tags), full minus flat; the flat plan's declared section count is by_construction; realised key (KeyEvidence::NotesOnly) is an off-target equivalence secondary (TOST, margin 0.05); tempo and metre are by_construction checks; other off-target effects (fields the element does not control) by equivalence test; the element-specific drop is a by_construction manipulation check reported as a check. This folds in the former E16 (recorded-plan perturbation); the plan files are read through the R6-220 loader with mgl_sha256 verified
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e02)"` passes; done when the registered analysis of E02 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**B. MG-749** Explanation consistency across seeds and repeats

- Scope: Measure (a) repeat identity: the same score and options give byte-identical findings and statement maps; (b) across seeds of the same plan: for each slice whose local metric value is unchanged between two seeds (within stated precision), whether its finding flips (flip-without-local-change rate, caused by the song-median normalisation in src/analysis/localization.cpp); (c) for mock commentary across mock seeds, whether the statement map changes when the facts do not; reachable as `midigenesis_ws studio critique consistency` (R6-061 table)
- Acceptance: Repeat identity holds on fixtures; a constructed pair with an unchanged slice and a shifted song median produces the expected flip count; output deterministic; `ctest --preset windows-msvc-release -R "^(core\.r6_critique_consistency|cli\.r6_critique_consistency)"` passes

**C. RP-114** Evidence C20-R1: Because missing, undeclared or unpinned dependencies and environment drift are measured le

- Scope: Evidence C20-R1: Because missing, undeclared or unpinned dependencies and environment drift are measured le
- Acceptance: Raise C20-R1 from 3 to >=3 verified full-text links (target 3), with >=1 direct link if any exists (currently 3 direct); otherwise record the searches that show none. Add an argument note: how the links jointly entail the reason, and the strongest counterevidence answered or conceded. Each new link: identity checked (Crossref/DataCite/arXiv), lawful open-access full text downloaded and cached under out/paper-cache with sha256 and source URL, locator read, own paraphrase, directness and counterevidence recorded; search log and screening updated; independent re-review passes; tools/integrate.py rerun.

**D. MG-787** E29 autonomous loop vs one-shot best-of-N at matched compute (with repair-vs-resample and stop-rule secondaries)

- Scope: Run E29 through the R6-002 runner calling only `midigenesis_ws studio auto run` and `studio auto curve` (R6-096): loop vs best-of-N vs single pass, with the resample (R) and greedy (G) ablations, on the R6-004 briefs (primary stratum) and, as a descriptive stratum, starting from the accepted Claude-written MG-286 plans read through the R6-220 loader. Offline engines only: a mechanism result of the loop, never a model result. Merged here (lead D4): the former E21 (located repair vs resample on single failed-constraint cases, R6-037) and the former E30 (stop rules applied to the full anytime traces, with a 10% rerun census) as secondaries of this one entry, so the same traces are analysed once
- Acceptance: Registered analysis ran; result recorded with manifest; anytime curves, stop-rule table and the failed-constraint case table attached; `ctest --preset windows-msvc-release -R "^(research\.r6_e29_dry_run|research\.r6_e29)"` passes; done when the registered analysis of E29 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

## M69

### Source passage

`docs/lab/paper/protocol.md` lines 1-7

```
     1  # Literature and computational evaluation protocol
     2  
     3  ## Literature search
     4> Use OpenAlex Works search (https://help.openalex.org/api/ and https://help.openalex.org/api/authentication/), Crossref, Semantic Scholar, arXiv, ACL Anthology, ISMIR, ACM and publisher repositories. Probe actual access; never claim a connector is present without testing. Use current documented limits and credentials via environment only; avoid paid calls unless separately approved. Query each reason separately, combine synonyms, search older foundational work and recent work through actual search date; backward and forward citation chaining; look for systematic reviews and disconfirming papers. Record query, source, filters, date, returned count, pagination/truncation, decisions and deduplication in search-log.jsonl and screening.csv. Report search coverage honestly, not as exhaustive if limited.
     5  
     6  Include scholarly peer-reviewed work and clearly marked preprints with accessible evidence; exclude duplicate versions, irrelevant papers, commercial marketing, generated citations, repository tests and opinion-only material. A DOI or OpenAlex ID establishes identity, not support. Resolve identity via DOI/publisher plus index; read full text lawfully and record page/section/figure/table and precise paraphrase; abstract-only stays provisional unless the exact modest finding is fully explicit and independently checked (flag it). Prefer primary studies over reviews for empirical findings. Record population/task, comparison, methodology, effect and uncertainty where reported; qualify indirect transfer to MIDI/LLMs. Two or three distinct works per reason; same study/preprint/conference version counts once. Independent reviewer checks entailment, identity and limitations; cross-check retractions/corrections. Record dissent, not just support. No quote dumping. Cache lawful OA PDFs locally outside tracked paths or verified ignored out/paper-cache; log checksum, URL and access date. Never bypass paywalls.
     7  
```

`docs/lab/paper/search-design.md` lines 1-33

```
     1  # RP-004 Search design (registered 2026-12-03, before screening)
     2  
     3> ## Sources and access
     4> Access was probed in [access-probes.jsonl](access-probes.jsonl):
     5> - **Discovery:** OpenAlex Works (owner key, bearer header), Crossref (DOI identity), arXiv API, ACL Anthology,
     6>   ISMIR proceedings pages, publisher OA pages, web search.
     7> - **Semantic Scholar:** unavailable (429, no key).
     8> - **Citation chaining:** OpenAlex `cites:` and `referenced_works` instead.
     9> 
    10> ## Cutoff and coverage
    11> - Search date 2026-12-03, no lower year bound.
    12> - Foundational work is deliberately included, as is recent work from 2023-2026.
    13> - Coverage is **not** claimed to be exhaustive. It is bounded by the sources above, query budgets (at most 60 OpenAlex
    14>   searches per worker) and lawful full-text access.
    15> 
    16> ## Unit of search
    17> - One query family per reason (C##-R#): the reason's key terms, plus synonyms, plus a domain term (music / symbolic /
    18>   MIDI / LLM / software).
    19> - Each query family is followed by a contrary query ("fails", "does not improve", "limitations", "negative result").
    20> - Backward and forward chaining from each included work, at most one hop per reason unless coverage is thin.
    21> 
    22> ## Inclusion
    23> - Scholarly, peer-reviewed articles, conference papers and book chapters, or clearly marked preprints.
    24> - The work reports a finding that supports or contradicts the specific reason.
    25> - The text that was read is accessible, and the locator is recorded.
    26> 
    27> ## Exclusion
    28> - Duplicate versions (preprint and published count once; the published version is preferred).
    29> - Irrelevant topic, opinion-only pieces, marketing, documentation pages, generated citations.
    30> - This repository's own documents or experiments; these go to experiments.md only.
    31> - Retracted works, checked via Crossref `update-to` / relation fields when the work is a candidate.
    32> 
    33> ## Screening schema
```
[passage cut at 40 lines]

### Candidate items

**A. MG-709** Multiplicity registry with claim-reason families declared before any run

- Scope: Build one registry of every hypothesis test of every Round 6 entry from the frozen experiments-r6.md (lead decision D5, review 3 F4): the registry reads the machine-readable entry fields `methods`, `fallback`, `family`, `moves` and `support_rule`; each inferential contrast entry names `family: Cxx-Rn`, the one claim reason its primary serves, which is also one of its `moves`; every confirmatory primary carries exactly one directional p-value; the registry forms one confirmatory family per claim reason holding every primary of every entry that names that reason; entries record raw p only, and Holm step-down across each whole family is computed once, in R6-090, over the family's final primaries (no outcome is recorded from a partial family, so no recorded outcome can flip); a contrast entry without a family and every census, check, by_construction or reanalysis entry has no p in any family and moves no reason; secondaries form one exploratory family per entry (Benjamini-Hochberg at q 0.05, labelled exploratory, never used to back a reason; E43's per-metric verdicts sit there); adjustments call the package's Holm (R6-002, mirroring paired_stats.h holm) and the package's one Benjamini-Hochberg function, which this feature adds as scripts/experiments/stats.py (paired_stats.h has no BH); nothing else implements either; the registry is frozen with its sha256 beside the entry hashes and checked by the runner; R6-090 computes the adjusted p-values once, after every family member has reported on the frozen evidence build, and a member that did not run counts as p = 1 and is listed; any p-value in a result file without a registry key is refused; adding or moving a test after freeze requires a deviation entry
- Acceptance: Every confirmatory primary appears in exactly one claim-reason family named by its entry's `family` field, which is one of its `moves`; an inferential entry without a family, a family that is not a Cxx-Rn reason id, a family on an entry without an inferential p, and a primary with more than one p are refused at freeze; Holm and BH adjustments match reference values; a planted unregistered p-value and a planted post-freeze family edit are refused; a planted reason family with two entries is adjusted across both, not per entry; an entry result file that writes an adjusted p or an outcome derived from one is refused (only R6-090 writes them); `ctest --preset windows-msvc-release -R "^(governance\.r6_multiplicity_registry|governance\.r6_multiplicity_unregistered_refused|governance\.r6_multiplicity_claim_families)"` passes

**B. RP-179** Peer-review panel pass over all 20 claims: six discipline reviewers (MIR, LLM agents, HCI/co-creativity, evaluation statistics and reproducibility, software systems, ethics/law/creative practice) read the outline and manuscript as venue referees, run metered OpenAlex searches and forward-citation chasing for newer, contrary and supporting work, read the full text, and write objections with evidence; independent verifiers check every new link; the lead answers each objection (defend with evidence, narrow, concede) and records a per-claim strength register

- Scope: Peer-review panel pass over all 20 claims: six discipline reviewers (MIR, LLM agents, HCI/co-creativity, evaluation statistics and reproducibility, software systems, ethics/law/creative practice) read the outline and manuscript as venue referees, run metered OpenAlex searches and forward-citation chasing for newer, contrary and supporting work, read the full text, and write objections with evidence; independent verifiers check every new link; the lead answers each objection (defend with evidence, narrow, concede) and records a per-claim strength register
- Acceptance: specs/rp-179-peer-review-panel: docs/lab/paper/archive/review-wave1/ with six reviewer reports (summary, strengths, objections with severity and evidence, questions, recommendation), oa-calls.jsonl metering every OpenAlex call within the pass cap, candidate links added to evidence/literature/CXX.json only with an independent evidence/literature/review-round15-*.json verdict, claim-strength.md grading every claim before and after with the strongest objection and its answer, counterarguments regenerated by integrate.py, a manuscript section answering the reviewer objections, 0 unticked checklist items

**C. RP-004** Search design

- Scope: Search design
- Acceptance: Register inclusion/exclusion rules, query variants, cutoff, dedup and screening schema.

## M70

### Source passage

`docs/lab/research-review-audit/rulings-2026-12-10.md` lines 278-284

```
   278    - TOST conventions written as the contract; `tost_paired` waits for the exact HL follow-up, before E63 or any primary use.
   279    - MG-1109 FR-005: wording note with the draft's replacement text; MG-1046: per-diagnostic `unit`, `attempts`, `attempts_affected`, arms never pooled.
   280    - Rank-biserial r = (W+ - W-)/(W+ + W-), zeros dropped, zero count reported. The paper cites Kerby 2014 for that form only after the article text is read.
   281> - **a7 Round 8 misc (a7-r8-misc-rulings-draft.md).** MG-1054..1057 D1-D4 agreed with the listed spec and task wording fixes before their gate. MG-1059 FR-009: the `import` and `pipeline` engine sentinels count as "no recorded engine" and get the role default with the origin reported; the refusal stays for real unknown or retired engines. MG-1068 needs no RC1 disclosure; recipe description fixes go to engineering, and the rock/lofi_hiphop/rnb role-pairing failures get a new id. The 12 guide-path replacements and the parity-map path diff land in the same commit as the file moves. OD-R8-15: 24 migrate, 8 keep-then-migrate, 2 keep (E43, E63), with the MG-1084 preconditions.
   282  - **a8 400 USD study (a8-study400-plan.md).** The order to preregistration and the open-row list are research's working plan. R26: option (a), exact HL interval with the level passed explicitly and a planted test against the 0.90 default.
   283    - **N1, Newcombe method.** The 400 USD design names the method by number only (method 10, Newcombe 1998 Table II/III); the words "no continuity correction" are dropped. One golden is a row where methods 8 and 10 differ. T1, T1b and RR also name method 10 as published; before any T1b or RR interval is reported, research re-checks its own method-10 computation against Newcombe's published rows, and a mismatch is corrected and disclosed in the analysis record (the frozen protocols are not edited).
   284    - **N2:** the interval level is a tested parameter (90% for T1/T1b/RR, 95% for the study).
```

### Candidate items

**A. MG-211** Orchestrator role

- Scope: Coordinate instrumental color, range, texture and doubling.
- Acceptance: Role balance and instrument constraints.

**B. MG-361** Role context

- Scope: Build bounded context from durable snapshot, relevant motifs, selected bars and locks; include a curated per-role set of read, analyze and propose MCP musical tools (at most 20 strict tools) offered to Claude and local Qwen through the provider factory tool loop
- Acceptance: Exact scope, minimized payload and stable references; per-role tool set recorded and bounded; no write-to-main, shell, network, file or code tools

## M71

### Source passage

`docs/lab/paper/technical-report.md` lines 2576-2582

```
  2576  |---|---|---|---|
  2577  | MG-496 smoke, MG-494 resume | 2 + 3 (1 outcome unknown, charged at worst case 0.034265) | 0.041 + 0.069 | smoke and durable tool-loop kill/resume |
  2578  | MG-375 reduced (7 provider windows of 140) | 40 | 1.337 | plan_only vs tool_use, effort low: Claude 0 tool calls; Qwen 13 |
  2579> | MG-286 real benchmark arms | 334 | 13.016 | Claude direct MGL 54 ok / 2 failed, Claude + 2 MGL tools 55/0 (86 tool calls); Qwen direct 46/13, Qwen + tools 28/30 (398 requests, 6.5 h). Matched subset of tuning prompts, one sample per cell |
  2580  | MG-375 full 140 windows, effort low | 393 | 14.769 | Claude plan_only 137 merged / 3 quarantined; tool_use 132/2/6 failed, **0 tool calls**. Qwen (66k ctx, 0 USD) plan_only 104 merged / 36 failed, tool_use 70/70 (391 tool calls; failures mostly output cut off by reasoning) |
  2581  | MG-375 full, effort medium, 10 curated tools + draft-check | 627 | 32.480 | plan_only 140/140 merged (9.46 USD); tool_use 140/140 merged, 520 tool calls (21.72 USD, 2.3x); 83 of 101 metrics differ; one run per variant |
  2582  | MG-607 connect + AI song | 1 models request + 23 | 0.530 | Claude: 22 role calls, 35 tool calls, 1 proposal applied, **20 bars** for a 60 s brief, 7 tracks. Qwen: 10 requests, 0 tool calls, 2 proposals applied, 30 bars, 5 tracks; 7,524 of 8,208 output tokens reasoning |
```

### Candidate items

**A. MG-669** Originality screen as a product command

- Scope: Run the near-literal screen (the existing screenOriginality, default threshold 0.35) from `midigenesis_ws studio screen --json` (R6-061 conventions; no `midigenesis` alias in Round 6), MCP and GUI export; gives screenOriginality (src/analysis/analysis.cpp:623) its product caller (claims-code item 8, RP-168); reports detector name and version, threshold, compared sources with their declared provenance label (stored, not discarded), and states that it is a near-literal screen, not an overlap-risk assessment
- Acceptance: Report always contains detector, version, threshold and source labels; identical input yields a hit, transposed input is reported per the documented rule; `ctest --preset windows-msvc-release -R "^(core\.r6_screen|cli\.r6_studio_screen|mcp\.r6_screen)"` passes

**B. MG-893** MG-732 parity follow-ups: export originality screen and audit disagreement rows

- Scope: The divergences the MG-732 parity report (docs/lab/reference/cli/parity-report.md) lists for engineering: (1) `studio export --originality-screen`: the studio window sets BundleOptions.originalityScreen while `studio export --format package` uses the default options; the CLI gains the option so the same bundle (originality_screen.json listed in manifest.json) is produced headless, and cli.r6_parity_golden compares every bundle file with the option on; (2) consent stored twice: split into MG-896 (lead decision 2026-12-06, cycle-time rule 7), not part of this feature; (3) the 11 rows of "Studio action audit rows the parity map disagrees with": each is resolved by correcting the audit coverage map (tests/cli/studio/audit/coverage-map.json) or the parity map, or kept with a recorded reason, so the section lists only rows with a reason. Existing CLI outputs stay byte-identical without the new option
- Acceptance: `studio export --format package --originality-screen` produces originality_screen.json listed in manifest.json and every bundle file equals the studio window's bundle; the parity report lists 0 unexplained audit disagreement rows; existing parity and audit tests pass; tests named here pass; `ctest --preset windows-msvc-release -R "^(governance\.r6_cli_parity|cli\.r6_parity_execute|cli\.r6_parity_golden|cli\.r6_studio_export_originality)$"` passes

**C. MG-668** Adherence instrument in the studio CLI and MCP

- Scope: Ship `midigenesis_ws studio adherence --brief <json> --plan <mgl> --score <file> --json` (R6-061 conventions; no `midigenesis` alias in Round 6: `midigenesis` keeps only its legacy commands and links exactly mg_core) and MCP `evaluate_adherence`: plan vs brief (tempo, metre, key, length, sections), score vs plan per field, realised-key estimate as a separate non-circular check, chord fit per track; per-field pass/fail plus margin. Both wrap the existing public mg_core API: promptAdherence (include/midigenesis/analysis/analysis.h) and evaluateStructureAdherence (include/midigenesis/analysis/structure_adherence.h); Round 5 (c6c4fc05, mismatch item 11) already made brief adherence reachable from the CLI and MCP (`evaluate.adherence`, MCP tool count 76) and announces a plan TEMPO/METER that diverges from the brief, so this feature extends that route with the studio command, per-field margins and the score-vs-plan check, and adds no second MCP tool when the existing one can carry the new fields. The realised-key check calls the existing `estimateKey(composition, KeyEvidence::NotesOnly)` (include/midigenesis/analysis/analysis.h, on main since b95cdac8, already used by src/analysis/structure_adherence.cpp), so no key estimator is built here; the default `KeyEvidence::NotesAndFinalChord` value (bass weighted 2.0 plus a 1.25 boost on the last chord-map root, so it reads the chord map) is reported beside it as `shipped`
- Acceptance: Planted mismatches (tempo, key, section count, chord) are each reported on the right field; the realised-key check uses KeyEvidence::NotesOnly, never the declared field and never the chord-root boost (changing only the chord map leaves it unchanged); the shipped estimate is shown separately and labelled; `ctest --preset windows-msvc-release -R "^(cli\.r6_studio_adherence|mcp\.r6_evaluate_adherence|core\.r6_adherence_planted)"` passes

**D. MG-193** Evolution tools

- Scope: Expose candidate generation, ranking, mutation, recombination and bounded search.
- Acceptance: Budget caps, lineage and deterministic replay.

## M72

### Source passage

`docs/lab/research-review-audit/h2-h3-power-check.md` lines 12-51

```
    12  675f67f5fa2cb1ad9e4124f7ea0bfa78bfdf89c0cd8c382402d73492d476c827) and comparison `cmp.py`, in the session
    13  scratchpad, not committed.
    14  
    15> Model, as option3-400-proposal.md 2.3 (b) and discordance-yield.md sections 2 and 3.1-3.2 define it:
    16> - Per brief: N_base uniform integer 200-800, N_scope uniform integer 8-64, shared by all arms of the brief.
    17> - A pair is discordant with probability d, else tied (difference 0). Discordant: with probability
    18>   q = (1 + gap / d) / 2 S has E = 0 and the other arm fails; otherwise the other arm has E = 0 and S fails.
    19> - H2 (W - S): d / gap 0.10 / 0.08 (low), 0.30 / 0.10 (central), 0.50 / 0.25 (high); q = 0.90, 0.67, 0.75.
    20> - H3 (S-nolock - S): d / gap 0.05 / 0.02, 0.25 / 0.08, 0.40 / 0.20; q = 0.70, 0.66, 0.75.
    21> - A failing cell's E (section 4.2 of the protocol): scope failure E = N_scope; lock drift alone E uniform 2-32;
    22>   no output E = E_max = N_base + N_scope.
    23> - Failure mixes (scope / drift / no output): same 0.5 / 0.3 / 0.2 in both arms; S refusal-heavy S 0.5 / 0 / 0.5,
    24>   other arm 0.4 / 0.5 / 0.1; other arm fails large S 0.8 / 0 / 0.2, other arm 0.3 / 0.3 / 0.4.
    25> 
    26> Test, as protocol section 11 and the source state it:
    27> - Wilcoxon signed-rank on per-brief differences, zeros dropped, midranks for tied |differences|.
    28> - Exact null distribution (enumerated over doubled midranks) for m <= 25 non-zero pairs; above that the normal
    29>   approximation with the tie-corrected variance, no continuity correction. Two-sided p = 2 x the smaller tail.
    30> - "Power" = rejection in S's favour. Wrong-direction rejections are counted apart.
    31> - Holm m = 2: the smaller p is tested at 0.025, the other at 0.05 if the first rejects. Rejection is decided on the
    32>   two-sided p; direction is read after.
    33> - H2 alone (sealed rule): H2 at two-sided 0.025. This equals the Holm step-1 single-test power.
    34> 
    35> Joint model for the family. The source simulates H2 and H3 separately and defines no joint model. Two couplings
    36> are run:
    37> - **independent**: H2 and H3 pairs drawn independently per brief (shares only N_base and N_scope);
    38> - **shared S**: S fails on 40% of briefs, with one S failure E used in both pairs; the other arm's state is drawn
    39>   given S so that each pair's d and q are exactly the source's. This adds the positive correlation a shared S arm
    40>   brings.
    41> Single-test power does not depend on the coupling; family power does, a little.
    42> 
    43> Runs: 5,000 replicates per cell (Monte Carlo SE at most 0.0071), n in {60, 100, 110, 120, 150}, every case and mix
    44> under both couplings. Seed: base 20261209; each scenario's stream is `random.Random("20261209-<case>-<mix>-<coupling>")`,
    45> run through n = 60, 100, 110, 120, 150 in that order.
    46  
    47  ## 2. Agreement with the cited figures
    48  
    49  Single-test power at two-sided 0.025, mine (independent coupling) against the source (2,000 reps), n = 60 / 100 /
    50  110 / 150. z uses both Monte Carlo errors.
    51  
```
[passage cut at 40 lines]

### Candidate items

**A. MG-010** Withdrawn feature

- Scope: Withdrawn by owner decision.
- Acceptance: Withdrawn by owner decision.

**B. MG-1057** F13-c Repair inside protected scope refused

- Scope: repair inside protected scope refused, or a scope change asked; original kept. Handle F13-c; group G13 (Wave 3). Start: PRE. Files: findings repair path. Shared files: none. Draft predecessors: MG-1054, MG-1059. Later-id ordering (kept out of the Dependency line): MG-1059
- Acceptance: R8F21-AC04 (round8-master-plan.md section 6); the feature's spec names the tests for each

