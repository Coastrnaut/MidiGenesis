# Tasks: MGL lint shows each problem once; decompile writes whole tempos (MG-1723)

**Input**: spec.md, plan.md, contracts/cli-validate-lint.md, data-model.md

## Phase 1: Setup

- [X] T001 Add planted plans tests/fixtures/mgl/mg1723/grammar_2.mgl (the grammar guide's second example), tests/fixtures/mgl/mg1723/tempo_112.mgl (TEMPO 112) and tests/fixtures/mgl/mg1723/flat_theme.mgl (KEY F_MAJOR, a MOTIF writing Bb4 on a strong beat over a chord without B flat)

## Phase 2: Foundational

(none: the stories touch different files)

## Phase 3: User Story 1 - One line per problem and one summary (P1)

**Independent test**: `backlog.cap_0264.ac01_lint_summary_counts_match`

- [X] T002 [US1] In src/cli/mgl_cli.cpp cmdValidate, text `--lint` path: collect validation diagnostics, drop exact duplicates (severity, code, line, column, message) and the ones a paired lint rule (`lint.directive.no_effect` for `mgl.compile.no_effect`, `lint.theme.loop_length` for `mgl.compile.theme_loop`) repeats on the same line; print validation lines to standard error, then lint findings, skipped lines and flag lines; end with one `lint FILE errors=E warnings=W notes=N` line counting the printed problems; no `ok` line; exit codes unchanged; parse failure path unchanged
- [X] T003 [US1] Add tests/cli/mgl_lint_summary_mg1723.cmake mode `summary`: runs `mgl validate --lint` on grammar_2.mgl and examples/morning_canon.mgl, counts error/warning/note problem lines on both streams, asserts exactly one summary line, that it is last, and that its counts match; asserts the CADENCE problem appears once; register `backlog.cap_0264.ac01_lint_summary_counts_match` in tests/mgl/CMakeLists.txt

## Phase 4: User Story 2 - Whole tempos and written note names (P2)

**Independent test**: `backlog.cap_0264.ac02_decompile_whole_tempo`

- [X] T004 [P] [US2] In src/mgl/decompiler.cpp tempo loop: pick the first of 0..3 decimal places whose rounded BPM gives the same `TempoChange::microsFromBpm` as the file; else the existing `mgl.decompile.unrepresentable` path
- [X] T005 [P] [US2] In src/mgl/lint.cpp strong-beat rule: when the theme is a plain written motif (no interval motif, no transform) use the written MOTIF token of note k as its name; otherwise the existing sharp name
- [X] T006 [US2] Extend tests/cli/mgl_lint_summary_mg1723.cmake mode `tempo`: compile tempo_112.mgl, decompile the MIDI, require `TEMPO 112` and refuse `TEMPO 112.`; the same `tempo` mode then lints flat_theme.mgl, require `Bb4` and refuse `A#4`; register `backlog.cap_0264.ac02_decompile_whole_tempo` (tempo mode, which includes the flat check) in tests/mgl/CMakeLists.txt

## Phase 5: Polish

- [X] T007 Update docs/mgl/README.md (validate --lint: one summary line) and the S2 mg-verify block in docs/guides/ai-composer.md
- [X] T008 Add rows to the "Recorded behaviour changes" table of docs/mgl/grammar/versioning.md (lint summary, decompile tempo, lint flat names) with a version-corpus note
- [ ] T009 Build midigenesis and run `backlog.cap_0264`, `mgl.cli`, decompile round-trip and docs mg-verify tests through the token

## Dependencies

T001 before T003 and T006; T002 before T003; T004 and T005 before T006; T007-T008 after T002-T005; T009 last.
Parallel: T004 and T005 (different files). MVP: User Story 1.

## Phase 5: Convergence

- [ ] T010 Extend the `tempo` mode of tests/cli/mgl_lint_summary_mg1723.cmake with a 72 BPM plan written at run time that must decompile to `TEMPO 72` per SC-002 (partial)
