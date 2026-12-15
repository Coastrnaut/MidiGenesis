---
description: "Task list for MG-3594 MG Chart format preview (diff only)"
---

# Tasks: MG Chart format preview (diff only)

**Input**: specs/3594-mg-3594-chart-format-preview/ (spec.md, plan.md, data-model.md, contracts/format-preview.md)

**Prerequisites**: MG-3594 bound in the ledger (`mg_ledger bind MG-3594`; reserved, not yet in the ledger), and F1
chart_check (MG-3593) merged: T005 onward use its diagnostic type and blocking answer. Tests are written first and fail
without the implementation (constitution V).

**Serialisation**: `tests/mgl/CMakeLists.txt` is also edited by F1, wave 1/4 and other F tests; T003 merges one at a
time, after the latest of those lands.

## Phase 1: Setup

- [X] T001 Declare `FormatChange`, `FormatPreview`, `previewFormat(text, dialect)` and `toJson` in include/midigenesis/mgl/chart_format.h with the fields of data-model.md (kind one of `normalisation | variant | kept | proposal`; reason one of `mark_ignored_by_builder | expansion_changed`; schema `mg.chart.format/1`, rules `mgchart-format/1`)
- [X] T002 Add src/mgl/chart_format.cpp (stub returning `refused`); mg_core picks it up through the module glob in src/CMakeLists.txt, so re-run `cmake --preset` (regeneration is suppressed); mg_core stays Qt-free
- [X] T003 Register `core.chart_format` (program chart_format_check, fixtures dir `${MG_FIXTURE_DIR}/chart`, pass string `chart_format_check: OK`, TIMEOUT 300) in tests/mgl/CMakeLists.txt beside core.chart_reader (serialised edit, see above)

## Phase 2: Foundational (tests first)

- [X] T004 Write tests/mgl/chart_format_check.cpp with inline fixtures: funk bracket chord, mark after length, bracketed-chord proposal `[A4 C5] 4\`, funk drum `O`, trailing and inner spaces, a canonical control, CRLF and comment lines, an F1-blocking chart, empty text and invalid UTF-8; plus the two files in tests/fixtures/chart. Assert input bytes and SHA-256 unchanged after every call (FR-002)

## Phase 3: User Story 1 - See the canonical form as a diff (P1, MVP)

**Independent test**: T004's US1 cases pass: two variant changes on the expected lines and spans, `verdict` identical, idempotent second pass.

- [X] T005 [US1] In src/mgl/chart_format.cpp, read with `readChart`, call F1 chart_check and return its diagnostics with `verdict: refused` when it reports a blocking problem (FR-009); refuse `chart.format.nothing` and `chart.format.encoding` (Edge Cases)
- [X] T006 [US1] In src/mgl/chart_format.cpp, find the five rules of FR-004's table inside `statementSpan` only (funk rules only for the funk dialect; header title excluded from `text.inner_space`; comment lines, fences, blank lines and line endings never touched) and build the formatted text by replacing those byte spans
- [X] T007 [US1] In src/mgl/chart_format.cpp, prove equality: canonical MG-3572 listing of `writeSmf` plus `toComposition` event IDs in order for source and formatted text (FR-005); compute both SHA-256 values and the unified diff; sort changes by line then column

## Phase 4: User Story 2 - A change that would alter the music is a proposal (P1)

**Independent test**: the `[A4 C5] 4\` case yields one proposal (`mark_ignored_by_builder`) and an unchanged line; a planted failing rewrite is demoted with `expansion_changed`.

- [X] T008 [US2] In src/mgl/chart_format.cpp, classify the bracketed-chord mark-after-length case as a proposal with an `effect` sentence, and when the joint proof fails, prove each change alone, demote failing ones to `expansion_changed` and re-prove the rest (plan decision 2)

## Phase 5: User Story 3 - Both dialects and every surface agree (P2)

**Independent test**: one industrial and one funk fixture give byte-identical JSON through core, CLI and MCP.

- [ ] T009 [P] [US3] Add `studio chart format <file.mgchart> <industrial|funk>` to src/cli/studio/studio_chart.cpp: print `toJson` on stdout, exit 0 for `identical` and `refused`, existing `studio.usage.chart`, `studio.io.chart`, `studio.refused.chart.holdout_path` codes, no write option; add a CLI case to the existing studio chart tests
- [ ] T010 [P] [US3] Register the read-only MCP tool `chart.format_preview` (inputs `{text, dialect}` or `{project_id}` through `chartSourceOf`, exactly one form, no path) in src/mcp/tools/mgl_tools.cpp or F1's chart tool file, regenerate the MCP tools/list golden in the same commit, add an MCP case; add the composer role entry in src/orchestration/roles/role_tools.cpp only if F1's chart binding stays at or under 16 tools, else leave it to the role-swap change
- [ ] T011 [US3] Add a parity case comparing core, CLI and MCP JSON byte for byte on the five rule fixtures (SC-005)

## Phase 6: Polish

- [ ] T012 Corpus run over the MG-3574 manifest: 0 expansion mismatches, 0 changes on the second pass, refused charts counted per dialect, slowest chart time under 1 s reported (SC-001, SC-002, SC-006); record the numbers in the feature evidence, not in a new doc
- [ ] T013 Run the targeted tests (`^core\.chart_`, the studio chart and MCP suites, and `agent-ninja-product` since tests/ and CMake change) after the final `git merge` of the base branch

## Dependencies

T001-T003 -> T004 -> T005 -> T006 -> T007 (US1) -> T008 (US2) -> T009, T010 in parallel -> T011 -> T012 -> T013.
MG-3593 must be merged before T005. T003 waits for any open edit of tests/mgl/CMakeLists.txt.

## Implementation strategy

MVP = US1 (T001-T007). US2 completes the owner's no-silent-fix rule and is required before merge. US3 adds the surfaces.
