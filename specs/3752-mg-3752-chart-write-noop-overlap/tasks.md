# Tasks: No-op chart edits keep the file; register overlap note (MG-3752)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/chart-write-noop-overlap.md

## Phase 1: Setup

- [x] T001 Record the before state (transpose 0 changes the SHA-256; +12 on BASS section 2 prints nothing) in specs/3752-mg-3752-chart-write-noop-overlap/research.md

## Phase 2: User Story 1 - A no-op edit changes nothing (P1)

**Independent test**: `--transpose 0` output has the parent's SHA-256.

- [x] T002 [US1] In src/cli/main.cpp cmdChartWrite, when the result's `added` and `removed` are empty, set `source` to the parent bytes, `source_sha256` to the parent's SHA-256, the edit trace's `after_sha256` to the parent's SHA-256, and `"unchanged": true` (FR-001), before the approval check and the `--out` write
- [x] T003 [US1] In tests/cli/write_noop_overlap.cmake, AC-1: `--transpose 0` and the unedited extract write a file with the parent's SHA-256 and `unchanged` true; `--transpose -12 --note-indices 1` still changes the file (FR-002)

## Phase 3: User Story 2 - Register overlap note (P2)

**Independent test**: BASS section 2 `--transpose 12` prints a `note:` naming BASS, another lane and a bar.

- [x] T004 [US2] In src/cli/main.cpp add registerOverlaps(parent, child, dialect, lane): compile both with chart::compileChart and toComposition, per bar by onset compute each pitched lane's [min, max] pitch, and list for each other non-drum lane the 1-based bars where the edited lane's range shares a pitch after the edit and not before (FR-003)
- [x] T005 [US2] In cmdChartWrite, for an edit that changes notes, print one stderr line per other lane `note: after this edit LANE shares its register with OTHER in bar B[ and N more bars]` and add `register_overlaps: [{lane, with, bars}]` only when non-empty; exit code and written file unchanged (FR-004, FR-005)
- [x] T006 [US2] In tests/cli/write_noop_overlap.cmake, AC-2: BASS section 2 `--transpose 12` exits 0 with the note and the field; section 3 `--transpose -12 --note-indices 1` has empty stderr and no field; register `cli.write_noop_overlap` in tests/cli/CMakeLists.txt

## Phase 4: Polish

- [x] T007 Run cli.write_noop_overlap, cli.chart_write, cli.chart_morph*, cli.help_output, mcp.chart_cli_parity and the other chart CLI tests; fix failures

## Dependencies

T001 → T002 → T003; T004 → T005 → T006; T007 last. US1 and US2 touch the same function, so they run in order.
