# Tasks: Motif discovery that finds untagged repeats and leaves ostinatos out

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/melody-motifs.md](contracts/melody-motifs.md)

**Tests**: requested by the acceptance (`backlog.cap_0234.ac01_untagged_motif_found_ostinato_not`).

## Phase 1: Setup

- [X] T001 Register `backlog.cap_0234.ac01_untagged_motif_found_ostinato_not` (`mg_core_tests song_measure_check motifs`, PASS_REGULAR_EXPRESSION "song_measure_check motifs: OK") in `tests/analysis/CMakeLists.txt`

## Phase 2: User Story 1 - Find the motifs a song really repeats (P1)

**Independent test**: an untagged five-note figure twice far apart is one motif with 2 places; a four-note pattern six
times back to back is one ostinato and no motif.

- [X] T002 [US1] Add the `motifs` case to `tests/analysis/song_measure_check.cpp`: the planted song above; a transposed second statement gives no motif; an A A pair is a motif; a tagged copy gives `tagged: true`; a three-note part gives nothing; drums are not searched
- [X] T003 [US1] Add `discoverMotifs()` and `motifDiscoveryJson()` in `include/midigenesis/analysis/motif_discovery.h` and `src/analysis/motif_discovery.cpp` (figures of 4..8 melody-line notes keyed by pitches, onset offsets and durations; ostinato runs of 3 or more first; longest first; covered notes not counted again; schema `mg.studio.melody_motifs/1`)
- [X] T004 [US1] Add `studio melody motifs` to `src/cli/studio/studio_song_measure.cpp` (params `branch`, `track`; `studio.usage.track` exit 2; read-only; examples exit 0 and one unknown parameter exit 2)

## Phase 3: Polish

- [X] T005 Regenerate the generated references (`cmake/regen_generated.cmake`)
- [X] T006 Build Release and run the feature test and the studio catalogue suites

## Dependencies

T003 before T004; T002 is written with T003 and run after the build.

## Implementation strategy

One story; the command is a thin layer over the core function.

- Deferred (not a task of this branch): the `tests/test-audit.tsv` row comes from the lead's census regeneration (`mg_repo_check test-audit --write` on the release census); owner rule 2026-12-19, minimal builds and own tests, leaves it to the gate.

## Converge 2026-12-19

Assessed the code against spec, plan and tasks after the targeted build: no unbuilt work; nothing appended.
