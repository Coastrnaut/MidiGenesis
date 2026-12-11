# Tasks: Plain identifiers in the rest of src/ (MG-1190)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/help-text-rules.md](contracts/help-text-rules.md), [quickstart.md](quickstart.md)

**Prerequisites**: MG-1189 merged (rules, other-meaning list, kept-line format); MG-1184/MG-1185 merged. Builds and tests run through the build and test tokens at below-normal priority; GUI tests with `QT_QPA_PLATFORM=offscreen` and a timeout.

## Phase 1: Setup

- [ ] T001 Capture evidence/ctest-before.txt (Release preset, test-name lines sorted), evidence/summary-before.txt (inventory `--summary`) and evidence/commands-before.txt (catalog page command and option columns, `midigenesis --help` command list, MCP tool names; sorted, one name per line) in specs/1190-mg-1190-plain-identifiers-in-the-rest-of-src/evidence/
- [ ] T002 Re-check research R1 on the implementation base: any command, option or tool name with a round word goes to evidence/renames.tsv (FR-004 alias path)

## Phase 2: Foundational

- [ ] T003 Add `round4(` to docs/lab/history-words/engineering-other-meanings.txt
- [ ] T004 Write evidence/kept-lines.tsv (`path line reason owner`; reasons `persisted`, `test-name`, `dated-path`, `other-meaning`, `plan-id`) from research R2, including help strings copied into committed expected outputs

## Phase 3: User Story 1 - Plain comments, help text and names (P1)

**Goal**: comments and help text without round words; names unchanged.
**Independent test**: area live lines = kept-lines rows not `other-meaning`; commands-before = commands-after; test list identical.

- [ ] T005 [US1] Reword comments and help text in src/cli (with src/cli/studio and its CMake file) by MG-1189's comment-rules and contracts/help-text-rules.md; one commit
- [ ] T006 [US1] Reword comments in src/orchestration (round4 untouched); one commit
- [ ] T007 [US1] Reword comments in the other area folders (src/ai, arrange, cli_ws, composer, gui, mcp, mgl, pianoroll, platform, qt, shell, timeline, visualhost, workspace, workspace_qt, src/CMakeLists.txt); one commit
- [ ] T008 [US1] Apply any entry of evidence/renames.tsv: plain name plus old name kept as an alias that prints the same output (FR-004); skip when empty
- [ ] T009 [US1] Regenerate docs/lab/reference/cli/command-catalog.md with its documented command; build Release with no new warning

## Phase 4: User Story 2 - Saved files, schema ids and outputs unchanged (P1)

**Goal**: persisted bytes unchanged.
**Independent test**: golden, catalog, schema and old-project load tests pass; only the catalog page changed among expected files.

- [ ] T010 [US2] Run targeted tests `cli.`, `mcp.`, studio and GUI tests (offscreen, timeout) and `^(governance|docs)\.` (catalog check included); `git status` shows no expected or golden file changed except docs/lab/reference/cli/command-catalog.md

## Phase 5: Polish

- [ ] T011 Capture evidence/ctest-after.txt, evidence/commands-after.txt and evidence/summary-after.txt; compare with the before files
- [ ] T012 Lower the `src` row of docs/lab/history-words/engineering-ratchet.tsv with `--lower-ratchet`; `governance.no_round_wording` passes
- [ ] T013 Run quickstart.md steps 1-5 and record the results in evidence/records.md

## Dependencies

T001-T004 first. T005, T006, T007 touch disjoint folders (any order, separate commits). T008 then T009. T010 after T009. Polish last.

## Parallel examples

T005, T006 and T007 can be prepared together; their commits stay separate for review.

## Implementation strategy

One change for both stories; US2 proves US1 changed no persisted bytes.
