# Tasks: Research scripts keep every song as MIDI (RP-185)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/keep-songs.md, quickstart.md
**Tests**: one throwaway offline test (`out/rp185/`, gitignored), per FR-012.

## Phase 1: Setup

- [X] T001 Write the throwaway keeper test out/rp185/test_keep.py (layout, header `file,kind,experiment,arm,unit,seed,model,sha256,command`, sha256, `_2` names, `-2` run folders, 4 threads x 25 songs, missing song gives no row, set_aside on file and folder)

## Phase 2: Foundational

- [X] T002 Add the shared module docs/lab/keep_songs.py (`Songs`, `Songs.keep`, `set_aside`) per contracts/keep-songs.md; standard library only; runs with `python -I`
- [X] T003 Run out/rp185/test_keep.py against docs/lab/keep_songs.py until it prints ok

## Phase 3: User Story 1 - Listen to any song a research run made (P1)

Goal: every in-scope script keeps its songs. Independent test: quickstart step 3 plus reading each diff.

- [X] T004 [P] [US1] Keep songs (before the temporary copy is removed) in docs/lab/cookbook/sweep.py, including the per-preset `base` role probe
- [X] T005 [P] [US1] Keep pair songs with their .mgproj before the project is removed in docs/lab/cookbook/listening_pairs.py
- [X] T006 [P] [US1] Keep every `--out` .mid of the probe steps in docs/lab/eng-support/tools/rp169_probe.py
- [X] T007 [P] [US1] Keep songs in docs/lab/paper/exp/x3_run.py and docs/lab/paper/exp/posthoc_x3_levels.py
- [X] T008 [P] [US1] Keep plan, rerun, roundtrip and proxy songs in docs/lab/paper/exp/x8_run.py
- [X] T009 [P] [US1] Keep prose/structured/rerun and mgl a/b songs in docs/lab/paper/exp/x12_run.py
- [X] T010 [P] [US1] Keep X5 roundtrip, X6 perturbed projects (kind source) and newly generated X7 songs in docs/lab/paper/exp/x567_run.py
- [X] T011 [P] [US1] Keep sweep and probe songs in docs/lab/params/sweep.py
- [X] T012 [P] [US1] Keep songs in docs/lab/songs/build.py and docs/lab/songs2/build.py
- [X] T013 [P] [US1] Keep songs in docs/lab/ep-pilot/build.py
- [X] T014 [P] [US1] Keep compiled songs and variant projects (kind source) in docs/lab/mg621-sentence/sentence_lab.py, compiled reference songs in docs/lab/mg621-sentence/reference_recurrence.py
- [X] T015 [P] [US1] Keep the extracted song in docs/lab/p1/extract.py

## Phase 4: User Story 2 - A rerun never destroys an earlier run (P1)

Goal: no deletion of earlier logs, work folders or committed files. Independent test: T003 (`-2`, `_2`) plus T017.

- [X] T016 [US2] Replace the deletion of earlier jsonl logs with `set_aside` in docs/lab/paper/exp/x8_run.py
- [X] T017 [US2] Replace `shutil.rmtree(WORK)` with `set_aside(WORK)` in docs/lab/eng-support/tools/rp169_probe.py
- [X] T018 [US2] Stop copying into the committed docs/lab/ep-pilot/midi/ folder in docs/lab/ep-pilot/build.py (committed files untouched)

## Phase 5: User Story 3 - Existing results and reports stay valid (P2)

- [X] T019 [US3] `python -I -m py_compile` every changed script; read each diff to confirm working output paths and content are unchanged (FR-007)
- [X] T020 [US3] Run docs/lab/mg621-sentence/reference_recurrence.py twice (explicit Release exe, out/rp185/refrec-1 and -2) and compare kept hashes with the working files and the first run's files after the second; `git status` shows no committed file changed (quickstart step 3)

## Phase 6: Polish

- [X] T021 Run `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8` if a configured Release tree is available, else record why not, in specs/rp-185-keep-song-midi/status.md
- [X] T022 Write specs/rp-185-keep-song-midi/status.md (scripts changed, verification, decisions)

## Dependencies

T001 -> T002 -> T003 -> (T004..T015 in parallel) ; T016..T018 after T002 ; T019..T020 after US1/US2 ; T021..T022 last.

## Parallel example

T004, T005, T007, T009, T011, T012, T015 touch disjoint files and can run together.

## Implementation strategy

MVP = Phase 2 + US1 (songs kept); then US2 (destructive steps); then verification.

## Phase 7: Convergence

- [ ] T023 Keep each pair song right after generation, before rendering, in docs/lab/cookbook/listening_pairs.py, so a failed render cannot skip keeping per FR-001 (partial)
