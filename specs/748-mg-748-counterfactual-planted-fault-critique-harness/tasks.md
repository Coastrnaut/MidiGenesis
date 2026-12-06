# Tasks: Counterfactual planted-fault critique harness (MG-748, R6-161)

**Input**: spec.md, plan.md (D1-D9), data-model.md, contracts/critique-counterfactual.md, research.md, quickstart.md
**Tests**: requested (test-first): `core.r6_critique_counterfactual`, `cli.r6_critique_counterfactual`

## Phase 1: Setup

- [X] T001 Add `tests/r6/critique/counterfactual/mapping.json` (the frozen table of plan D3: six classes with expected metric ids and guard facts, guard bands stepwise_share [0.30, 0.90], strong_beat_chord_tones min 0.5, register_overlap max 0.5) and a README in tests/r6/critique/counterfactual/README.md; LF is already pinned by .gitattributes

## Phase 2: Foundational (tests first)

- [X] T002 Write the hand-built answer key `tests/r6/critique/counterfactual/answer-key.json`: scoring cases (labels, faulted and original findings, expected mentioned, persisted, baseline to 6 decimals, points_away), covering overlap at the widened edge, another track, an all-track finding, no counted findings (baseline 0), a whole-song track finding (baseline 1) and a persisted case
- [X] T003 Write `tests/r6/critique/counterfactual/counterfactual_check.cpp` (core.r6_critique_counterfactual): answer key scored exactly; embedded table equals mapping.json bytes and its sha256; a changed table refused before any arm; every class and size planted twice byte-identical with label class, size, track, bars and >= 2 edits inside the window on the labelled track, no locked note edited; skip reasons (too_short, no_bass, no_chords); mock arm label `mock`, cost 0; register in tests/core/CMakeLists.txt

## Phase 3: User Story 1 - Score a critic by planted faults (P1)

**Goal**: plant, run arms, score pairs. **Independent test**: core.r6_critique_counterfactual.

- [X] T004 [US1] Declare classes, sizes, `CritiqueFaultRequest`, `CritiqueFaultResult` and `plantCritiqueFault` in include/midigenesis/analysis/critique_faults.h (schema `midigenesis.r6.critique_fault_labels.v1`, version 1)
- [X] T005 [US1] Implement the six classes of plan D1 with labels of plan D2 in src/analysis/critique_faults.cpp (RandomStream substream `critique_fault.<class>.<size>`, integer arithmetic, locked notes and tracks never edited, skip codes too_short, no_bass, no_chords, no_track, no_eligible_window)
- [X] T006 [US1] Declare mapping, findings, `scorePair`, arms and `runCounterfactual` in include/midigenesis/orchestration/critique_counterfactual.h
- [X] T007 [US1] Implement the embedded mapping and hash check, `scorePair` (plan D6), the six arms (plan D4) and summaries (plan D7) in src/orchestration/critique_counterfactual.cpp
- [X] T008 [US1] Build and run core.r6_critique_counterfactual until green

## Phase 4: User Story 2 - Studio command line (P1)

**Goal**: `studio critique counterfactual`. **Independent test**: cli.r6_critique_counterfactual.

- [X] T009 [US2] Write tests/r6/critique/counterfactual/r6_critique_counterfactual.cmake (exit 0, outcome scored, mapping_sha256 equals the committed table hash, one pair per class and size requested, byte-identical twice, `incomplete` with a skipped size on a short song, usage exits 2 for unknown class/size/arm and no song, changed mapping exit 5, missing mapping file exit 3) and register cli.r6_critique_counterfactual in tests/cli/CMakeLists.txt
- [X] T010 [US2] Implement src/cli/studio_critique_counterfactual.cpp (contract, catalog, examples), declare and register it in src/cli/studio_core.h and src/cli/studio_commands.cpp, map --classes, --sizes, --arms, --mapping in src/cli/studio_core.cpp
- [X] T011 [US2] Update any generated command census or catalog golden through its update path (tests/cli/studio/toolsafety, audit coverage map, CLI reference) if the new command makes them stale

## Phase 5: Polish

- [X] T012 Count check: `ctest -N -R "^(core\.r6_critique_counterfactual|cli\.r6_critique_counterfactual)$"` gives Total Tests: 2
- [X] T013 Evidence under .autonomy/evidence/MG-748/ (test logs, mapping sha256, answer-key result)

## Dependencies

T001 -> T002 -> T003 -> T004..T008 (US1) -> T009..T011 (US2) -> T012..T013. US2 depends on US1 (the command serialises the harness).

## Parallel opportunities

T001 and T002 touch different files [P-able]; T004 and T006 headers can be written side by side.

## Implementation strategy

MVP = US1 (the core harness is what E47 rests on); US2 then exposes it through the studio CLI.

## Phase 6: Convergence

- [ ] T014 Name the `result` member as byte-identical across runs in spec.md FR-007, SC-003 and US2 scenario 2 (the envelope revision id of the song import is per run; cli.r6_critique_counterfactual already compares `result`) per FR-007 (partial)
