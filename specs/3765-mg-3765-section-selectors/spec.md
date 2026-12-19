# Feature Specification: Section selectors such as refrain[last] and refrain[2] (MG-3765)

**Feature Branch**: `feat/mg-3748-3752-cli-chart-ux`

**Created**: 2026-12-19

**Status**: Draft

**Input**: User description: "Section selectors accept chorus[last], chorus[2] and similar across the CLI and MCP." Source: Music suggestion MS-36 (P3; writing test-drive S11: the last chorus can only be addressed by its number or a separately named section). AC-1: chorus[last] and chorus[N] select the planted sections. AC-2: an index out of range is a bad-argument error.

## Clarifications

### Session 2026-12-19

- Q: Is the kind word matched case-insensitively? → A: Yes; `Refrain[LAST]` and `refrain[last]` are the same, and `last` is matched in any case.
- Q: Does a section number past the end change its exit code? → A: No; numbers keep today's behaviour (FR-005); only selectors use `chart.extract.section`.
- Q: Does MCP chart.extract accept both `section` and `section_selector` at once? → A: No; exactly one of them, otherwise `chart.extract.request`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Pick a section by its kind and occurrence (Priority: P1)

A writer wants "the last refrain" or "the second verse" of a chart without counting sections. Today the chart commands take only a 1-based section number. After this feature `--section refrain[last]`, `--section verse[2]` or `--section Bridge` select the section, wherever it sits in the form.

**Independent Test**: On the planted funk chart (sections Intro, Verse 1, Refrain 1, Verse 2, Refrain 2, Bridge, Breakdown, Refrain 3, Refrain 4, Out), extract BASS with the selectors and compare with the numbered extract (AC-1).

**Acceptance Scenarios**:

1. **Given** the planted chart, **When** `chart-extract CHART --dialect funk --section refrain[last] --lane BASS --boundary-policy preserve` runs, **Then** the result equals the extract of `--section 9` (section "Refrain 4").
2. **Given** the same chart, **When** `--section refrain[2]` is used, **Then** it selects section 5 ("Refrain 2"); `--section verse[1]` selects section 2.
3. **Given** the same chart, **When** `--section bridge` (a whole name, any letter case) is used, **Then** it selects section 6.
4. **Given** the MCP tool chart.extract, **When** it gets `section_selector: "refrain[last]"` instead of `section`, **Then** it returns the same request as `section: 9`.
5. **Given** chart-morph with `--section refrain[last] --lane BASS` and `generate/preview --fit-parent CHART --section refrain[last]`, **Then** they act on section 9.

### User Story 2 - A wrong selector is a bad argument (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the planted chart, **When** `--section refrain[5]` (there are 4 refrains) runs, **Then** the command exits 2 with `[chart.extract.section]` naming the selector, the 4 matches and the chart's sections.
2. **Given** `--section chorus[last]` on a chart with no section of that kind, **Then** exit 2 with the same code and the list of sections.
3. **Given** a malformed selector (`refrain[0]`, `refrain[x]`, `refrain[`), **Then** exit 2 with the selector form in the message.

### Edge Cases

- A section number keeps working exactly as before, including its existing refusal for a number past the end.
- The kind of a section is its name in lower case up to the first space or digit ("Refrain 3" → refrain, "Verse 1" → verse, "Breakdown" → breakdown).
- A bare word that is both a whole name and a kind ("bridge") selects the whole name when exactly one section has it; a bare kind with several sections ("refrain") is a bad argument that lists them and suggests `refrain[last]` or `refrain[N]`.
- The extract result keeps the numeric `section`, so later chart-write and chart-replace steps are unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The section argument of chart-extract, chart-morph (`--lane` form) and `--fit-parent` MUST accept a section number, a section name (case-insensitive), `KIND[N]` (the N-th section of that kind, 1-based) or `KIND[last]`.
- **FR-002**: The MCP tool chart.extract MUST accept an optional `section_selector` string with the same forms, as an alternative to `section` (exactly one of the two).
- **FR-003**: A selector that matches no section, an index past the number of matches, a bare kind that matches several sections, or a malformed selector MUST be refused with code `chart.extract.section` (CLI exit 2, bad argument), naming the selector and listing the chart's sections by number and name.
- **FR-004**: The resolved request MUST carry the section number, so its output is identical to the numbered call.
- **FR-005**: Numbered calls MUST behave as before.

### Key Entities

- **Section selector**: text `NAME`, `KIND[N]` or `KIND[last]`; resolves to one 1-based section number.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `refrain[last]`, `refrain[2]`, `verse[1]` and `bridge` give byte-identical extracts to sections 9, 5, 2 and 6 of the planted chart (AC-1).
- **SC-002**: `refrain[5]` and `chorus[last]` exit 2 with `chart.extract.section` (AC-2).
- **SC-003**: The MCP chart.extract call with `section_selector` returns the same request as the numbered call.

## Assumptions

- The ledger scope "across the CLI and MCP" is met by the chart commands that take a section and by MCP chart.extract (chart.morph and chart.write take an extracted request, which carries the number).
- The MGL `IN CHORUS#last` syntax proposed in S11 is a separate language change and out of scope.
- Planted chart only: `tests/fixtures/chart/funk-002.mgchart`.
