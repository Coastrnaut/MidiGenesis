# Tasks: an empty BAR line written twice at a cut counts once (MG-4208)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in this folder
**Tests**: requested (AC-1..AC-3); tests are written first and must fail before the code.

## Phase 1: Setup

- [x] T001 Superseded, not carried out: the branch it names is merged, so its start can't be confirmed any more. T010 replaces it: the damage table was compared row by row with MG-4182's and no "wrong" count rose (ticked there with its reader and log). (closed as superseded, on the outside read: C:/GIT/MidiGenesis-tmp/closeout/reads-night-2.md, sha256 c006fc11b3, section 14)

## Phase 2: User Story 1 - a bar line written twice with nothing under the first is not held (P1)

**Goal**: AC-1 and AC-2. **Independent test**: core.factory_run on made-up two-piece replies.

- [X] T002 [US1] Add made-up cases in tests/core_standalone/factory_run_check.cpp: the seam leaves `BAR 3` alone and the next line is `BAR 3` with notes; taken, and the seam's note names the empty `BAR` line counted once (AC-1) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.factory_run #554 passed (factory_run_check.cpp:1804-1813; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T003 [US1] Add cases in tests/core_standalone/factory_run_check.cpp: blank lines between the two lines, and a `#` comment under the first; both taken and marked **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.factory_run #554 passed (factory_run_check.cpp:1810; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [x] T004 (gate 38, run 20261231T112840Z at 61ca852466: core.factory_run Passed; independent reader: yes, factory_run_check.cpp:3474, :3477/:3486, :3493-3498, read at 61ca852466, C:/GIT/MidiGenesis-tmp/closeout/reads-night-2-fixed-g38.md, sha256 79f3ca3148, section 34.2) [US1] (as built: the empty `BAR 3` after `BAR 1` is held as "stands twice at the seam, after 1 bar", the words of MG-4250's bar rule 3, row "a bar too few before them") Add held cases in tests/core_standalone/factory_run_check.cpp: an overlay line (`SWELL`) under the first; note lines under both ("repeats a bar or goes back", AC-2); `BAR 1` then empty `BAR 3` then `BAR 3` ("a bar may be missing")
- [X] T005 [US1] Add a case in tests/core_standalone/factory_run_check.cpp: three `BAR 3` lines in a row, the first two empty; held (MG-4250's stricter answer); skip when MG-4250's tests already cover it **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.factory_run #554 passed ("three times", factory_run_check.cpp:1967; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T006 [US1] Implement in src/ai/factory/factory_join.cpp barProblem: track the last empty `BAR` line of the pattern (cleared by any other non-blank, non-`#` line and by `PAT`, `SECTION`, `END`); a judged `BAR` with the same number right after it is checked against the bar before the empty line, and the empty line's number goes into an optional counted-once list **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.factory_run #554 and core.factory_seam_damage #557 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T007 [US1] Implement in src/ai/factory/factory_join.cpp joinContinued: the final bar check passes the list; each counted line adds "; an empty BAR line (line N) was written twice at the cut and counted once" to the `note` of the seam with the largest line not above it, and to `reason` for an `inside_line` seam; the reading decision's call passes no list **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.factory_run #554 and core.factory_seam_damage #557 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T008 [US1] Add one sentence on the empty `BAR` line to the bar-rule paragraph of docs/cli/README.md (write `BAR` in backticks) **Result**: by reading, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): docs/cli/README.md:1072 has the sentence

## Phase 3: User Story 2 - the rule makes no more wrong songs (P1)

**Goal**: AC-3, SC-003, SC-004. **Independent test**: core.factory_seam_damage table and a planted fault.

- [X] T009 [US2] Build mg_core_tests in the slot (build token, -j 5, --target mg_core_tests) and run `ctest -R "^core\.factory_(run|seam_damage)$"`; log in C:/GIT/MidiGenesis-tmp/mg4182-logs **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.factory_run #554 and core.factory_seam_damage #557 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [x] T010 (independent reader: yes, compared with 5a4c65af3e of MG-4182: no row changed, three rows added, each with 0 wrong; C:/GIT/MidiGenesis-tmp/closeout/reads-nightB4.md, block 4, kept as reads-nightB4-fixed-1230b.md, sha256 b6de9111fb, read at cd0451833d; gate 32 there, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: core.factory_seam_damage no. 672 Passed) [US2] Compare the damage table of tests/core_standalone/factory_seam_damage_check.cpp with MG-4182's (README of build-proto-1996e5c352); no "wrong" count may rise
- [ ] T011 [US2] Plant the fault "every repeated `BAR` taken" in src/ai/factory/factory_join.cpp, run core.factory_run, record that the AC-2 case fails, revert and rebuild

## Phase 4: Polish

- [ ] T012 Replay the 87 continued songs of 2026-12-22 plus w391:001 and w740:001 outside the repository (scratchpad r4182 tool): w2063:001 taken and marked with research's MIDI; no other outcome or MIDI changes except those of MG-4209
- [ ] T013 Report the replay counts and the damage table to the lead; no song text in any committed file

## Amendment (2026-12-22 night, one rule with MG-4250)

T003, T004 and T006 are MG-4250's (8e8624e272): its tests and its `barProblem` are kept, not written twice. T002 adds only
the mark's check to a taken case; T007 writes the out-list at MG-4250's `twice = bar;` line. T011's planted fault is run on
MG-4250's function.

## Dependencies

T001 → T002..T005 (tests first, must fail) → T006 → T007 → T008 → T009 → T010, T011 → T012 → T013.
MG-4209 edits the same function on this branch; its commits come after T008 or before T002, never in between.

## Parallel opportunities

T002..T005 are one file and run in order; T008 may be written beside T006/T007.

## Implementation strategy

MVP is US1 (T002..T008); US2 proves it does no harm. Writing only now: T009..T013 wait for the build.

## Phase 5: Convergence

- [x] T014 (gate 38, run 20261231T112840Z at 61ca852466: core.factory_run Passed; independent reader: yes, factory_run_check.cpp:3493-3498, read at 61ca852466, C:/GIT/MidiGenesis-tmp/closeout/reads-night-2-fixed-g38.md, sha256 79f3ca3148, section 34.2) Add held cases to tests/core_standalone/factory_run_check.cpp where the first of two equal `BAR` lines at the seam has an overlay or setting line under it (`SWELL`, `CC`) and no note line: held with "repeats a bar or goes back" per FR-003 (partial)
- [x] T015 (independent reader: yes, same comparison as T010; the test pins each row, so any rise is red; C:/GIT/MidiGenesis-tmp/closeout/reads-nightB4.md, block 4, kept as reads-nightB4-fixed-1230b.md, sha256 b6de9111fb, read at cd0451833d; gate 32 there, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: core.factory_seam_damage no. 672 Passed) Compare the damage table of core.factory_seam_damage (tests/core_standalone/factory_seam_damage_check.cpp kExpected) row by row with MG-4182's table and make the test fail when any "wrong" count is above MG-4182's (today it pins this rule's own counts only) per FR-006, SC-003 (partial)
- [ ] T016 Run the replay of w2063:001 and of the 87 continued songs of 2026-12-22 plus w391:001 and w740:001 outside the repository (T012) and record the counts and the MIDI comparison with research's file per SC-001, SC-002 (missing)
