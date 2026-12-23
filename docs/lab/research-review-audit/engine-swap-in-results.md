# Did a swapped engine slip into a result of ours? (group R64, 2026-12-23)

Status: finished 2026-12-23, 03:02 EST. The method (up to "Planted statements") was committed before the verdicts. Reading only: no product
program, build, test or provider was run. Proposals only; no paper was edited.

## Question

When an engine cannot write a part in a section (for example because the part's REGISTER is under an octave), the program lets another
engine write it and gives the warning `mgl.compile.engine_fallback`. Some tools drop that warning (`false-success-mcp.md`, fault 1).
Does a result in our papers rest on a part that was written by another engine than the one named?

## Method

1. **Code.** Read the fallback and its callers at the papers' pin `f30c9b8d` and at the frozen build `3190b5597e`, from `git archive`.
   Words in the two texts are not enough: for each caller, read whether the option is on, and where the warning goes.
2. **Studies.** For each experiment that names, counts, compares, ranks or searches engines or seeds: find the build it used. The commit that
   brought the fallback decides: `git merge-base --is-ancestor` tells whether the build has it.
3. **Could it happen?** Compare the registers and section lengths used with `docs/lab/reference/catalog/engine-limits.md`.
4. **Record.** Look for a count of swapped parts or for the warning in the record that the result page names. A file outside
   `docs/lab` is opened only when a result page names it exactly. No search through a result folder.
5. **Verdict**, one of three:
   - NOT AFFECTED: the build has no fallback, or the path turns it off, or no engine writes notes in the study, or the record shows zero, or the
     registers and lengths used cannot cause it.
   - AFFECTED: the record or the inputs show a swapped part inside a number that is said to belong to the named engine.
   - CANNOT BE TOLD: the build has the fallback, the inputs allow it, and the record says nothing. What is missing is written down.
   A sentence about whole songs or whole programs ("the offline program") is not affected by a swap only because it happened:
   the swap is part of that program. It is affected when the sentence names engines.

A small script reads plans and lists the parts whose register or section length is below the measured limit of their engine. The limits
were measured in one key and with one chord row, so "above the limit" is strong evidence and no proof.

**Planted statements** (the method must sort them correctly):

- P1, true: "The fallback is younger than the papers' pin: a study on the pin cannot hold a swapped part."
- P2, false: "Every experiment on the frozen build kept a count of swapped parts in its record."
- For the script: a made-up plan with `bass_walking` in C2..G2 must be listed; the same plan with C2..C4 must not.

P1 was already likely when this was written: the word search showed the function at `3190b5597e` and not at `f30c9b8d`.

# Results

## Answer

- **No sentence in the papers was found that rests on a swapped part.** Two sentences need better words, because they mention the
  fallback for a build that has none (proposal 1) or describe a later build wrongly (proposal 2).
- **X1 to X8 (translation fidelity) cannot be affected.** The pin has no fallback. There an engine that cannot write its part stops the compile.
- **The 24 main songs as written are clean on the frozen build:** 0 of 1,490 parts swapped at five seeds, by a count kept in a run record.
- **The accepted paid plans are clean:** 0 warnings in 1,640 songs whose compiler logs were kept.
- **One run was hit hard, but no paper uses it:** in E44-r2 the "contrast" engine family has 255 of 1,490 parts (17%) from another engine.
- For some later seed studies the number of swaps cannot be told. Their sentences do not name an engine.

Planted statements: P1 came out true, P2 false (only E44 kept a count among the entries read), and the script sorted 4 of 4 planted cases correctly.

## 1. When does the swap happen, and who tells?

**Pin `f30c9b8d` (2026-12-02 22:57 EST): never.** `src/mgl/compiler.cpp:267-271` gives the error `mgl.compile.engine_failed`;
`src/generators/song.cpp:244-245` returns an error too. The fallback came with `7717a548f0` (2026-12-03 07:46 EST), which is not in the pin's history.

**Frozen build `3190b5597e`: on by default** (`include/midigenesis/mgl/compiler.h:39`). `gen::runWithFallback`
(`src/generators/engine_limits.cpp:81-110`) tries a short list of simple engines for the role after the first engine returns an error; if all
fail, the section stays silent. Causes: a register too narrow, a section too short, or an unlucky seed or chord row
(`gen.bad_range`, `*.infeasible`). By `engine-limits.md`, 117 engines need 2 to 8 bars and 72 need more than 12 semitones.
RP-342 saw one plan swap at 16 of 60 seeds (`rp342-replay-from-cause.md:127-131`), so the limits do not cover every case.

Callers: `src/mgl/compiler.cpp:417` (plans) and `src/generators/song.cpp:267` (genre presets). In the second, the report still names the engine
that was asked for (`rep.engines`); the swap is only in `rep.fallbacks` and `rep.notes`.

| What happens to the swap | Paths at `3190b5597e` (under `src/` unless named) |
| --- | --- |
| Turned off: the engine error stays | `evolution/comparative_benchmark.cpp:116, 337` (the paid benchmark arms and their checking tool), `mgl/register_plan.cpp:210` |
| No fallback: the engine is called directly | `cli/studio_bench.cpp:259` (engine timings), `cli/main.cpp:555`, `evolution/evolution.cpp:150`, `mgl/lint.cpp:539`, `tests/r6/metamorphic/engines/engines_check.cpp:65` (E41) |
| Reported | `cli/mgl_cli.cpp` (`mgl compile`), `cli/main.cpp:203` (`generate`), `workspace/legacy_import.cpp:206` (`studio --input`), `cli/studio_reproduce.cpp:221` (E44's count), `cli/studio_validity.cpp:401`, `analysis/seam_table.cpp:209` |
| Only a number of warnings, not which | `mcp/authoring_tools.cpp:131, 167` |
| **Dropped** (only errors are read) | `mgl/transaction.cpp`; `workspace/plan_bridge.cpp:73-91` (plan and song commands, main window); `cli/studio_auto.cpp:384` (best of n); `cli/studio_album_export.cpp:318` (listed seeds); `cli/studio_bench.cpp:177-183, 200`; `cli/studio_lab.cpp:542`; `analysis/brief_adherence.cpp:656`; `mcp/workspace.cpp:185`; `orchestration/autonomy_loop.cpp:89, 741`; `orchestration/revision_arms.cpp:127, 183`; `orchestration/specialist_util.cpp:98, 103` (trial runs of the roles); `orchestration/state.cpp:562, 569`; `evolution/evolution.cpp:31` (search over seeds and presets); `evolution/comparative_benchmark.cpp:257, 261` (offline arms); `evolution/lab_commands.cpp:146`; `export/package.cpp:566`; `ai/ai.cpp:854`; `gui/composer_session.cpp:54` |
| Dropped in a test tool | `tests/tools/real_validation.cpp:3033, 3774-3790` (writing paid plans to MIDI) |

The 20 roles share `specialist_util.cpp`; I did not read each role by itself. `orchestration/workbench.cpp:171` was seen, not followed.

**The paid arms differ in what they accept.** The benchmark arms (A, B, D) refuse a plan whose engine fails. The song arm (C) checks the plan with
`mgl::checkPlan` (`mgl/editor.cpp:334`), which runs no engine, and with the lint, whose register rule is an error (`mgl/lint.cpp:275`). A plan with too few bars
for its engine could so pass in C and fail in A. It did not matter: see row 5.

## 2. Results, most important first

"Scan" is `engine-swap/scan64.py`: parts below a measured limit / parts with an engine.

| # | Result and place | What was read | Verdict |
| --- | --- | --- | --- |
| 1 | **X8**, 183 model plans, same bytes on another build (`manuscript.md:864`, `technical-report.md:1237`) | Code of the pin and of the two recording builds `d1a4b24a`, `cb7a4656`; `x8_run.py:112`; `x8-results.md:31` | **NOT AFFECTED.** No build involved has the fallback. "No engine-fallback line" is empty evidence: that program cannot print one. Proposal 1 |
| 2 | **X1 to X7** (`manuscript.md` Sections 5.1 to 5.7) | Code of the pin | **NOT AFFECTED.** Same reason |
| 3 | **Metric audit on the 24 main songs**: E02, E03, E09, E11, E17, E29, E47, E59, E64 (`manuscript.md` Section 6.2) | E44-r2's `realisations.json`, family "primary": 0 of 1,490 parts swapped at seeds 20261203 to 07; scan 0/298; E17's changed plans: scan 0/415, and 120 runs without the line (`e17-transition-variants/README.md:53`) | **NOT AFFECTED.** At other seeds this is inferred from the limits. Their own records keep no list of warnings, so zero hits there prove nothing |
| 4 | **E41**: 7 engine components fail the transposition relation (`manuscript.md:1095, 1106-1109`) | `engines_check.cpp:65` | **NOT AFFECTED.** The test calls the named engine directly |
| 5 | **Paid comparisons**: T1, T1b, T2, RR-1 to RR-5, P3 (`manuscript.md` Section 6, Slot G) | Compiler logs of 1,640 songs (12 groups, seeds 1 to 5, XC-13): 0 fallback lines, other warnings present. `cell-inventory.tsv`, 3,086 cells: 0 end in `engine_failed` in T1, T1b, RR-1, P3. T2's arm A: none of its 17 failures is an engine failure | **NOT AFFECTED**, neither the songs of these 12 groups nor the acceptance counts. The benchmark arms compile with the fallback off; songs of the groups without a kept log were not counted. In all, 5 cells end in `engine_failed`: R-2 1 of 66, R-5 1 of 300, RP-031 direct 1 of 420, local model 2 of 59 |
| 6 | **P019** "an engine precondition can still fail at compile" (`manuscript.md:328, 435`; `technical-report.md:374`) | Code of both builds | **NOT AFFECTED at the pin; wrong for later builds** in normal use. Proposal 2 |
| 7 | **Lab sweep**, 5 of 7 lead engines largely ignore the chord (`manuscript.md:344-347`, `technical-report.md:409-417`) | Report committed 2026-12-02 21:27 EST, before the fallback; it lists engine errors as errors | **NOT AFFECTED.** The report does not name its build |
| 8 | **RP-601**, two engines compared at one seed (`manuscript.md:401-404`) | Scan of the 13 main-song parts with each engine put in: 0 below a limit. The `album-3` arpeggio was not scanned; arpeggio engines need 1 bar and 1 semitone | **NOT AFFECTED** by its inputs. The page does not give the warning count |
| 9 | **RP-729**, seed against theme and engine (`manuscript.md:2206`, `technical-report.md:2787`) | Part A: 299 engines, one track, 16 bars; its page says no plan was refused, which is no proof on this build. Part B: scan of the form without a theme 0/492; the versions with other engines were not scanned | **CANNOT BE TOLD** in full. The papers cite only seed results of plans as written, which are not affected. Missing: a count of the fallback line in the warnings the run stored |
| 10 | **RP-355, RP-217**, many seeds of paid plans (`manuscript.md:915-930`) | Builds `d68d11025a`, `49b6103a98` have the fallback; the pages say nothing about it | **CANNOT BE TOLD** how many swaps. The sentences speak of plans, seeds and the program, so they stand. Missing: the count |
| 11 | **Sentence engines** after MG-621 (`technical-report.md:2381-2660`) | The build is known only by a file hash. The songs give the lead two octaves; the engine needs 11 semitones; scan of the songs 0/191 | **CANNOT BE TOLD** strictly; a swap is very unlikely. Missing: whether that build had the fallback, or the warnings |
| 12 | **E10**, search against adherence (`manuscript.md:1146`) | `e10.cpp:136-176`: songs from presets, through a path that drops the swap. Preset file: 28 of 98 engine names need more than 1 bar or more than 12 semitones | Swaps **CANNOT BE TOLD**; the sentence names no engine and stands |
| 13 | **E04**, 146 of 168 engine-made songs flagged (`manuscript.md:1142`) | The sentence only; I did not trace the build of these songs | The sentence means "made by the program", so it stands. Swaps **CANNOT BE TOLD** |
| 14 | **E46** timings | The plan's registers are above the limits; engine timings call the engine directly | **NOT AFFECTED** |
| 15 | **E65**, "0 silent preset fallbacks" (`manuscript.md`, Section 6.2 table) | It counts genre presets, not engines | **NOT AFFECTED**; easy to misread. Proposal 3 |
| 16 | **RP-502**, one-bar sections | `rp502-combined-settings.md:92`: swaps in album-2 and album-4 | Swaps happened and are already reported |
| 17 | **E44**, engine families (no figure in the papers) | `C:/GIT/MidiGenesis-out/rc1/offline/E44-r2/E-44/realisations.json`, 480 rows | **AFFECTED if ever used:** see below |

**E44's "contrast" family.** 90 of its 120 songs hold swapped parts, from 18 of the 24 plans: `at_broken_contrary` was replaced by `comp_block`
175 times and `af_ground_bass` by `bass_root_fifth` 80 times. "Primary" and "alternate" have none. A sentence that uses this
family must say: "In the contrast family 255 of 1,490 parts (17%) were written by the fallback engine, not by the engine named."

Other scans, all 0 below a limit: lab songs 0/191 and 0/144, EP pilot 0/95, corpus songs 0/189, exercises 0/17, genres 0/142, album reuse 0/596.

## 3. Proposed sentences (for the owner of the papers)

1. `manuscript.md:864`. Old: "All 183 plans remained valid and compiled with no engine-fallback line; ..." New: "All 183 plans remained valid and
   compiled; the pinned build has no engine fallback, so an engine that cannot write its part would have stopped the compile, and none did; ..."
   `technical-report.md:1237`. Old: "(warnings and notes, no errors; no plan printed an engine-fallback line)". New: "(warnings and notes, no errors; the pinned build has no
   engine fallback)". `paper/exp/x8-plan.md:74` says the same wrong thing; it is a past plan, so add a dated note rather than change it.
2. `manuscript.md:328`, after "prompt P019)": "since 2026-12-03 the compiler by default lets a simple engine of the same role write such a part and gives a
   warning, which several tools do not pass on". A matching row in Table T2 (`technical-report.md`, Section 4), which does not name this change:
   "Engine that cannot write its part | compile error at the pin | `7717a548f0`: another engine writes the part, warning `mgl.compile.engine_fallback` | none: no X1-X8 number changes".
3. E65's row: "0 silent **genre-preset** fallbacks (engine swaps were not counted)".
4. For later studies: compare or count engines only with the fallback off, or write the number of swapped parts beside the result.

## 4. Not read, not checked

- No program was run. The limits hold for one key and one chord row; a part above them can still swap at an unlucky seed.
- The scan does not see tracks without a REGISTER, which use the instrument's range. Drums have 60 semitones, enough; others were only listed.
- Stored warnings of RP-729, RP-601, RP-355 and RP-217 in the work folders: their pages do not name one exact file. A search there would close rows 9 and 10.
- RP-604's engine changes and RP-768's plans were read as text, not scanned. The paper sentences that use RP-604 were not checked for this question.
- Entries not run are not discussed. Listening, quality and other faults of the tools are outside this page.
- `docs/lab/paper/mgchart-manuscript.md`: a word search only; it reports no engine result.
