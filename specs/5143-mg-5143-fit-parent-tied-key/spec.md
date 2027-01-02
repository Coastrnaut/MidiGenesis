# Feature Specification: --fit-parent refuses on a tied or missing key

**Feature Branch**: `feat/small-s1-music-language`

**Created**: 2027-01-01

**Status**: Draft

**Input**: MG-5143. "--fit-parent doesn't refuse on a tied or missing key."

## The problem

`preview` and `generate` with `--fit-parent CHART` make notes that fit one section of a chart. If the chart has no `KEY` line, the key is
estimated from its notes. When two or more keys fit equally well, the program silently takes the first in its list; when nothing can be
estimated it takes C major. The new part is then written in a key nobody chose.

## Clarifications

### Session 2027-01-01 (defaults, reversible)

- Q: May `--key` settle a tie? → A: No; `--fit-parent` takes the key from the parent and already refuses `--key`. A `KEY` line in the chart settles it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No key is invented (Priority: P1)

A person who fits a part to a chart gets the chart's key, or is told that it has none that can be known.

**Why this priority**: it is the whole feature.

**Independent Test**: run `preview` with a chart without `KEY` whose notes are C, E and G sharp in equal lengths, and with one that has only drums.

**Acceptance Scenarios**:

1. **Given** a chart without `KEY` in which C major, E major and A flat major fit equally well, **When** it is a fit parent, **Then** the command refuses, names the three keys and writes no file.
2. **Given** a chart without `KEY` and without a pitched note, **When** it is a fit parent, **Then** the command refuses, says that the key cannot be estimated, and writes no file.
3. **Given** a chart without `KEY` whose notes fit one key best, **When** it is a fit parent, **Then** the result is the same as before.
4. **Given** the tied chart with a `KEY` line added, **When** it is a fit parent, **Then** the command works with that key.

### Edge Cases

- `generate` refuses in the same words as `preview`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the parent chart declares no key and the best key of the estimate is tied, the command MUST refuse, name the tied keys and say what helps.
- **FR-002**: When the parent chart declares no key and none can be estimated, the command MUST refuse and say why and what helps.
- **FR-003**: A refusal MUST write no file and end with the exit code of the other `--fit-parent` refusals.
- **FR-004**: With a declared key, or an estimate without a tie, notes, files and messages MUST stay as they are.

### New sentences

- "the parent chart has no KEY line, and C major, E major and Ab major fit its notes equally well; add a KEY line to the chart"
- "the parent chart has no KEY line, and its key cannot be estimated (no pitched note sounds); add a KEY line to the chart"

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Both refusals occur for `preview` and `generate`, and no file is there afterwards.
- **SC-002**: The bytes of the fixture chart's fitted results are as before.

## Assumptions

- "Tied" is what the program's key estimate already calls tied; no new threshold.
- No risk area, so no planted fault (decision 494). "Planted tie" in the ledger means the made-up chart above.
