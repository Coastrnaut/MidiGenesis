# Tasks: Section selectors (MG-3765)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/section-selectors.md

## Phase 1: Setup

- [ ] T001 Record the before state (`--section refrain[last]` refused as not an integer; no MCP selector) in specs/3765-mg-3765-section-selectors/research.md

## Phase 2: Foundational

- [ ] T002 Add `Result<int> resolveSection(const std::vector<std::string>& names, std::string_view selector)` to include/midigenesis/mgl/chart_writer.h and src/mgl/chart_writer.cpp: forms NAME, KIND[N], KIND[last] (case-insensitive; kind = lower-cased name up to the first space or digit); refusals `chart.extract.section` "section selector S: <reason>; the chart's sections: 1 Intro, ..." (FR-001, FR-003)

## Phase 3: User Story 1 - Pick a section by kind and occurrence (P1)

- [ ] T003 [US1] In extractChart (src/mgl/chart_writer.cpp) accept `section_selector` (string, at most 64 characters) instead of `section`, exactly one of the two, else `chart.extract.request`; resolve after the build and put the number in the request (FR-002, FR-004)
- [ ] T004 [US1] In src/cli/main.cpp chart-extract and chart-morph `--lane`: a `--section` value that is not an integer is passed as `section_selector`; `--fit-parent` resolves it with resolveSection; usage lines show `--section N|NAME|KIND[N]|KIND[last]` (FR-001)
- [ ] T005 [US1] In src/mcp/tools/mgl_tools.cpp add `section_selector` {"type":"string","minLength":1,"maxLength":64} to chart.extract, drop `section` from required, mention the forms in the description; regenerate tests/fixtures/mcp/interop/tools.catalog.txt, tests/cli/studio/toolsafety/census.golden.json, tests/resources/generated/mcp/tool-catalog.md and add the field to tests/ai/boundary/free-text-fields.tsv (FR-002)
- [ ] T006 [US1] Write tests/cli/section_selectors.cmake (AC-1: refrain[last], refrain[2], verse[1], bridge equal sections 9, 5, 2, 6; chart-morph and --fit-parent preview take a selector) and register cli.section_selectors in tests/cli/CMakeLists.txt; add an MCP selector case to tests/mcp/chart_cli_parity_check.cpp

## Phase 4: User Story 2 - A wrong selector is a bad argument (P1)

- [ ] T007 [US2] In tests/cli/section_selectors.cmake, AC-2: refrain[5], chorus[last], refrain (ambiguous), refrain[0], refrain[x] exit 2 with chart.extract.section and the section list; `--section 99` keeps its old exit code (FR-003, FR-005)

## Phase 5: Polish

- [ ] T008 Run cli.section_selectors, mcp.chart_cli_parity, the MCP catalog, census and boundary tests, cli.fit*, cli.preview_fit and the chart CLI tests; fix failures

## Dependencies

T001 → T002 → T003 → T004/T005 → T006 → T007 → T008.
