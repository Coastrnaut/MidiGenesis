# Implementation Plan: Section selectors (MG-3765)

**Branch**: `feat/mg-3748-3752-cli-chart-ux` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free core resolver `chart::resolveSection(names, selector)` in chart_writer turns `NAME`, `KIND[N]` or `KIND[last]`
into a 1-based section number, or refuses with `chart.extract.section`. extractChart accepts `section_selector` as an
alternative to `section` and returns the number in its request. The CLI passes a non-numeric `--section` as
`section_selector` (chart-extract, chart-morph `--lane`), and `--fit-parent` resolves it with the same function. The MCP
chart.extract schema gets an optional `section_selector`; the pinned tool catalog, census and free-text field list follow.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core chart (doc.sections names) | **Testing**:
`tests/cli/section_selectors.cmake` (`cli.section_selectors`), `mcp.chart_cli_parity` (MCP selector case)
**Constraints**: core stays Qt-free; numbered calls unchanged; chart.extract.section already maps to exit 2 (MG-3749)

## Constitution Check

- Qt-free core: the resolver is plain C++ in src/mgl. PASS.
- MCP tools stay typed and bounded: `section_selector` is a bounded string (maxLength 64). PASS.
- Spec folder through Spec Kit. PASS.

## Project Structure

```text
include/midigenesis/mgl/chart_writer.h   # resolveSection
src/mgl/chart_writer.cpp                 # resolver; extractChart section_selector
src/cli/main.cpp                         # --section forms in chart-extract, chart-morph, --fit-parent; usage text
src/mcp/tools/mgl_tools.cpp              # chart.extract section_selector
tests/cli/section_selectors.cmake, tests/cli/CMakeLists.txt
tests/mcp/chart_cli_parity_check.cpp     # selector parity case
tests/fixtures/mcp/interop/tools.catalog.txt, tests/cli/studio/toolsafety/census.golden.json,
tests/ai/boundary/free-text-fields.tsv, tests/resources/generated/mcp/tool-catalog.md   # regenerated pins
```
