# Tasks: Parallel fifths and unresolved leading tones are reported only where they are (MG-4190)

**Input**: specs/4190-mg-4190-voice-findings-crossed-and-repeated/ (spec, plan, research, data-model, contracts, quickstart)
**Planted faults (lead 2026-12-23)**: no plant switch is in the product code. Each fault is a patch,
C:/GIT/MidiGenesis-tmp/spec-handover/planted-4190-<name>.patch, applied to a clean checkout for the planted run and reverted afterwards.

**Tests**: required (each AC on the person's way, each with a planted fault as a patch).

## Phase 1: Setup

- [x] T001 (replaced, not run: research's note of 2026-12-25 in the ledger replaces it by the comparison of the committed expectations, see T020's note; independent reader C:/GIT/MidiGenesis-tmp/closeout/reads-night-2.md section 31; accepted by the lead 2026-12-31) Before any change, run the existing voice and theory tests on a clean build and save their output (core.r6_theory_voice_consistency, the theory CLI tests of tests/r6/theory/cli, voice_details_check, semantic_merge_check) as the before-state for FR-008 and SC-003

## Phase 2: Foundational (counted places in the report)

- [x] T002 include/midigenesis/theory/checkers.h: `struct CountedPlace { MetricFinding finding; std::string mark; }` (mark one of "crossed_parts", "repeated_then_resolved", "repeated") and `std::vector<CountedPlace> counted;` in MetricReport, after findings; comment: every counted place is counted by the version-1 formula; (findings + counted) / observations == raw (gate 4c review 2026-12-25: CountedPlace at include/midigenesis/theory/checkers.h:142-149; backlog.mg_4190.ac04_values_kept passed in gate 4c)
- [x] T003 src/theory/checkers_voice.cpp reportToJson(MetricReport): after "findings", write "counted" only when non-empty, each as metricFindingToJson(finding) with schema "mg.theory.metric_counted/1" and "mark" (contracts/metric-report.md); nothing else changes (gate 4c review 2026-12-25: src/theory/checkers_voice.cpp:1044-1048 writes counted with mg.theory.metric_counted/1 only when non-empty; backlog.mg_4190.ac01_theory_check and ac02_theory_check passed in gate 4c)
- [x] T004 src/analysis/metric_voice_findings.cpp: sort `counted` as findings are sorted (tick, rule id, voices, tracks) (gate 4c review 2026-12-25: src/analysis/metric_voice_findings.cpp:271 sorts counted; backlog.mg_4190.ac04_values_kept passed in gate 4c)

## Phase 3: User Story 1 - crossed parts are not called parallel fifths (P1)

**Goal**: a crossed rank pair that is not parallel by part becomes a counted place "crossed_parts".
**Independent test**: the theory check of the planted two-track song gives 0 parallel-fifths findings and 1 counted place.

- [x] T005 [US1] src/analysis/metric_voice_findings.cpp parallel loop: for a pair that the v1 rule counts as parallel, find the single track sounding each of x[i], x[j], y[i], y[j] (tracksSounding); when x[i] and y[j] are sounded by one track P and x[j] and y[i] by another track Q (P != Q, each pitch by exactly one track), judge by part with the v2 rule (both parts move the same way and (Q - P) mod 12 is 0 or 7 at both onsets); not parallel by part: push to `counted` with mark "crossed_parts" (same rule id, place, tracks, witness plus "crossed": true); otherwise a finding as today (FR-002, FR-003, research R1-R2). Planted fault planted-4190-cross.patch: skip the check (the present reading) (gate 4c review 2026-12-25: metric_voice_findings.cpp:121-124 crossed_parts; backlog.mg_4190.ac01_crossed_parts and ac03_true_parallels passed in gate 4c)
- [X] T006 [P] [US1] tests/r6/theory/voice/mg4190_findings_check.cpp (mg_core_tests, MG_TEST_MAIN): synthetic songs built in code: (a) C4 to A4 against G4 to D4 (two tracks): 0 parallel-fifths findings, 1 counted "crossed_parts" naming both tracks; (b) C4 to D4 against G4 to A4: 1 finding as today; (c) a crossing still parallel by part (an octave through a crossing): a finding; (d) one track holding both pitches of (a): a finding as today; observations equal on all four with and without the change (computed from computeVoiceMetrics raw values); register backlog.mg_4190.ac01_crossed_parts and backlog.mg_4190.ac03_true_parallels in tests/core/CMakeLists.txt -> done: backlog.mg_4190.ac01_crossed_parts and backlog.mg_4190.ac03_true_parallels passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [X] T007 [US1] tests/cli/ws_provider/test_mg4190_theory_check_cli.cpp (mg_qt_tests, in process through wscli::run, QTemporaryDir): write song (a) as a song file (.mgproj, saveProject), run `studio theory check --input FILE --rules metric.voice.parallel_fifths --json`: rule outcome "clean", `families.metric.findings` empty, `families.metric.counted` one entry with mark "crossed_parts"; the text output (without --json) holds `counted` and `crossed_parts` (FR-010); song (b): outcome "findings" (AC-3 on the person's way); register backlog.mg_4190.ac01_theory_check in tests/cli/CMakeLists.txt -> done: backlog.mg_4190.ac01_theory_check passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)

## Phase 4: User Story 2 - a repeated leading tone that resolves (P1)

**Goal**: a leading tone followed by the same pitch is a counted place, not a finding.
**Independent test**: B4, B4, C5 in C major gives 0 unresolved-leading-tone findings.

- [x] T008 [US2] src/analysis/metric_voice_findings.cpp tendency loop: when p is the leading tone and line[i+1].pitch == line[i].pitch, still `++tend`, and push to `counted` with mark "repeated_then_resolved" when the first line note after the run with another pitch is one semitone above, else "repeated" (also when the run ends the line); the last note of the run is judged as today (FR-004, research R3). Planted fault planted-4190-repeat.patch: judge by the next note only (the present reading) (gate 4c review 2026-12-25: metric_voice_findings.cpp:230 repeated_then_resolved/repeated; backlog.mg_4190.ac02_repeated_leading_tone and ac03_unresolved_leading_tone passed in gate 4c)
- [X] T009 [P] [US2] same core check file: (e) B4, B4, C5: 0 findings, 1 counted "repeated_then_resolved"; (f) B4, B4, A4: 1 finding at the second B4 and 1 counted "repeated"; (g) B4, C5 and B4, A4 as today; (h) B4 B4 B4 C5: 2 counted, 0 findings; (i) B4 then B5 (another octave): as today; register backlog.mg_4190.ac02_repeated_leading_tone -> done: backlog.mg_4190.ac02_repeated_leading_tone passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [X] T010 [US2] same CLI test file: B4, B4, C5 as a song file (.mgproj) in C major, `--rules metric.voice.unresolved_leading_tone --json`: outcome "clean", one counted "repeated_then_resolved"; register backlog.mg_4190.ac02_theory_check -> done: backlog.mg_4190.ac02_theory_check passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)

## Phase 5: User Story 3 - recorded values stay the same (P1)

**Goal**: no metric value or observation changes; outputs without these cases are byte-identical.

- [x] T011 [US3] tests/r6/theory/voice/voice_consistency_check.cpp: the invariant counts findings plus counted places per metric; the baseline tests/r6/theory/voice/voice_metrics_baseline.json is not rewritten. Planted fault planted-4190-drop.patch (metric_voice_findings.cpp): counted places are dropped (not kept); the check fails (AC-4) (gate 4c review 2026-12-25: tests/r6/theory/voice/voice_consistency_check.cpp:7, :81-82 count findings plus counted places; core.r6_theory_voice_consistency passed in gate 4c)
- [X] T012 [US3] core check (same file as T006): song (b) (no counted places) gives reportToJson without a "counted" key and equal to the reading written by the T001 build for the same song (FR-007); every song of voice_consistency_check keeps its observation counts from the T001 before-state; register backlog.mg_4190.ac04_values_kept -> done: backlog.mg_4190.ac04_values_kept passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [x] T013 (gate 37, run 20261231T091106Z at 68740bde79, test-product.log: core.r6_theory_voice_consistency no. 154, core.voice_details no. 166, core.r6_semantic_merge no. 177 Passed; the list of changed expectations is replaced by research's comparison of 2026-12-25: none changed for MG-4190; independent reader C:/GIT/MidiGenesis-tmp/closeout/reads-night-2.md section 31; accepted by the lead 2026-12-31) [US3] Run the theory CLI tests and the readers' tests of the plan table; list every golden or expectation that changes, with song, rule and place, in the commit (regenerate goldens only with the test's UPDATE=1 writer); stop and report if a hash-frozen fixture would change (research R4)

## Phase 6: Polish

- [x] T014 docs/cli/README.md: the theory check row names the `counted` list (the text output prints the result document); src/cli/studio/studio_theory.cpp drops counted places of rules not selected by --rules, as it drops findings (gate 4c review 2026-12-25: docs/cli/README.md:4045 names the counted list; src/cli/studio/studio_theory.cpp:291-293 drops counted places of unselected rules; backlog.mg_4190.ac01_theory_check passed in gate 4c)
- [x] T015 (gate 32, run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: backlog.mg_4190.* no. 153 to 156 and 4461 to 4465 and cli.r6_theory_check no. 4171 Passed; the four patches red in C:/GIT/MidiGenesis-tmp/spec-handover/g6-plants-run-2026-12-24, cross round1-test.log, held round 3, repeat round 4, drop round 9; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB4.md, block 4, kept as reads-nightB4-fixed-1230b.md, sha256 b6de9111fb) Build only the targets (mg_core_tests mg_qt_tests midigenesis_ws), run `^backlog\.mg_4190\.` and the plan table's tests; apply each patch once (planted-4190-cross, -held, -repeat, -drop) and record the failing tests

## Phase 7: Reader II (2026-12-23)

- [x] T016 [US1] src/analysis/metric_voice_findings.cpp crossedNotParallel: a pair in which one part holds its pitch is not parallel by part (US1 scenario 5, FR-002). Core check: a held G4 against D5 to C4, a held C5 against C4 to C6, a held D5 (one long note) against G4 to A5: 0 findings, 1 counted "crossed_parts" each, values kept (ac04). Planted fault planted-4190-held.patch: ac01_crossed_parts and ac01_held_note fail (gate 4c review 2026-12-25: crossedNotParallel at metric_voice_findings.cpp:49; backlog.mg_4190.ac01_held_note and ac01_crossed_parts passed in gate 4c (the plant part is T019))
- [X] T017 [US1] [US2] tests/cli/ws_provider/test_mg4190_theory_check_cli.cpp: the scenarios that had only a core check (the octave through a crossing; B4 B4 A4; B4 A4; B4 C5) and the held note through the theory check; register backlog.mg_4190.ac01_held_note, .ac03_octave_through_crossing and .ac03_unresolved_leading_tone -> done: backlog.mg_4190.ac01_held_note, backlog.mg_4190.ac03_octave_through_crossing and backlog.mg_4190.ac03_unresolved_leading_tone passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [X] T018 Run cli.r6_theory_check: its goldens stay (read 2026-12-23: every parallel of main-01, main-03 and main-06 with a pitch kept lies in one track, so FR-003 leaves it a finding) -> done: cli.r6_theory_check passed, its goldens unchanged (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)

## Dependencies

T001 first; T002 -> T003, T004 -> T005, T008; T005 -> T006, T007; T008 -> T009, T010; T005 and T008 -> T011, T012 -> T013; T014 any time after T003; T016 -> T017, T018; all -> T015.
US1 and US2 touch different loops of one file: do them in order, not in parallel.

## Parallel Example

T006 and T009 (one test file, written after T005/T008) can be drafted beside T014.

## Implementation Strategy

US1 first (the reported fault with the planted song), then US2, then US3's invariant and the readers' run; one build.

## Phase 8: Convergence

- [x] T019 Apply each planted fault once (crossing not told apart, held note taken for a parallel, repeat judged by the next note, counted places dropped) to src/analysis/metric_voice_findings.cpp, record which backlog.mg_4190.* tests fail with a log path, and commit the patches or their text where quickstart.md names them (no planted-4190-*.patch file exists in the tree) per SC-005, FR-009, US1/AC4, US2/AC4 (partial)
- [x] T020 (replaced, not run: done by comparing the committed expectations, research's note of 2026-12-25 in the ledger; independent reader C:/GIT/MidiGenesis-tmp/closeout/reads-night-2.md section 31; accepted by the lead 2026-12-31) Replace T001's "before any change" baseline, which can no longer be taken (the change is on main since 336579c95f), by running the T001 tests on the commit before the MG-4190 merge in a gate worktree, so that T013 can list every changed golden, per plan: reader table (partial)
  Note for T001, T013 and T020 (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB4.md, sha256 96d7854de8, read at cd0451833d; boxes left open for a re-read): Done by comparing the committed expectations before the code (1b9fc760c9) and after it, without a run: no golden and no baseline value changed for MG-4190; voice_consistency_check.cpp and voice_details_check.cpp now count findings plus counted places.

- T001, T013 and T020 (2026-12-30): done by comparing the committed expectations before the code (1b9fc760c9) and after it, without a run:
  no golden and no baseline value changed for MG-4190; voice_consistency_check.cpp and voice_details_check.cpp now count findings plus counted
  places. The one golden that differs today, main-01.check.json, was changed by 04c86df69d (MG-4191).

## Gate 4c review (2026-12-25)

- T001, T013, T015 and T020 stay open: no before-change baseline and no list of changed goldens (T020 replaces the baseline), and converge.md still finds no recorded planted-fault run (SC-005) although T019 is ticked. Checklist CHK015 (reader II) left as judged.
