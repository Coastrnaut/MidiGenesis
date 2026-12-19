# Feature Specification: No-op chart edits keep the file; cross-lane register overlap note (MG-3752)

**Feature Branch**: `feat/mg-3748-3752-cli-chart-ux`

**Created**: 2026-12-19

**Status**: Draft

**Input**: User description: "chart-write with a zero transpose (or any no-op edit) leaves the file byte-identical, and an edit that creates a cross-lane overlap prints a note naming it." Source: Music suggestion MS-22, CLI test-drive FINDINGS F#10 (a) and (b). AC-1: transpose 0 on a planted chart leaves its sha256 unchanged. AC-2: a planted edit creating a cross-lane overlap prints a note naming lanes and bar.

## Clarifications

### Session 2026-12-19

- Q: Which notes count for a lane's range in a bar? → A: The notes whose onset falls in that bar (as exported), so a held note counts in the bar it starts.
- Q: Is a no-op judged by notes only, or also by text? → A: By notes: no note added and none removed; the edit's other fields (`replaced`, `note_count`, lane, section) stay in the result.
- Q: Does the edit trace of a no-op stay? → A: Yes, with its `after_sha256` set to the parent's SHA-256, so a trace never names bytes that were not written.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A no-op edit changes nothing (Priority: P1)

Today `chart-write ... --transpose 0 --out NEW` reports no note change but writes a long TAKE line into the chart, so the file grows (F#10 a). After this feature, an edit that changes no note writes the parent's bytes unchanged.

**Why this priority**: A no-op must be safe to run; a rewritten chart breaks byte-identity checks and review diffs.

**Independent Test**: Run `chart-write` with `--transpose 0` on the planted chart and compare the SHA-256 of the output with the parent's (AC-1).

**Acceptance Scenarios**:

1. **Given** the planted funk chart and an extract of BASS section 3, **When** `chart-write REQ --base CHART --transpose 0 --out NEW` runs, **Then** NEW has the parent's SHA-256, the result says `"unchanged": true`, and `source_sha256` equals the parent's SHA-256.
2. **Given** the same extract with no edit at all, **When** chart-write runs, **Then** the result is the same no-op.
3. **Given** a real edit (`--transpose -12 --note-indices 1`), **When** chart-write runs, **Then** it writes as before (no `unchanged`).

### User Story 2 - Told when an edit moves a lane into another lane's register (Priority: P2)

Today `--transpose 12` on the bass in section 2 puts it into the guitar, clavinet and electric piano registers in the same bars, with exit 0 and no warning (F#10 b). After this feature the command prints a note naming the lanes and the first bar, and the result lists them.

**Independent Test**: Transpose BASS section 2 up an octave on the planted chart and read stderr (AC-2).

**Acceptance Scenarios**:

1. **Given** BASS section 2 of the planted chart, **When** `chart-write ... --transpose 12 --out NEW` runs, **Then** it exits 0, writes NEW, and stderr has a `note:` line naming BASS, at least one other lane code and a bar number; the result has `register_overlaps` with the same lanes and bars.
2. **Given** an edit that creates no new overlap (`--transpose -12 --note-indices 1` on section 3), **When** it runs, **Then** no note is printed and `register_overlaps` is absent.

### Edge Cases

- Overlaps that the parent already had in a bar are not reported (only new ones).
- Drum lanes are never compared.
- The note never changes the exit code or the written file.
- chart-morph uses the same no-op rule and the same overlap note.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When an edit by chart-write or chart-morph adds and removes no note, the command MUST return the parent bytes: `--out` writes them unchanged, `source` (when printed) is the parent, `source_sha256` is the parent's SHA-256, and the result has `"unchanged": true`.
- **FR-002**: An edit that changes notes MUST behave as before.
- **FR-003**: After an edit that changes notes, for each other pitched (non-drum) lane and each bar, the command MUST compare the lowest and highest pitch played in that bar by the edited lane and by the other lane; where the two ranges share a pitch after the edit and did not before, it is a new register overlap.
- **FR-004**: For new register overlaps the command MUST print one stderr line per other lane: `note: after this edit LANE shares its register with OTHER in bar B` (and `and N more bars` when there are more), and add `register_overlaps`: a list of `{lane, with, bars}` (bars 1-based, ascending) to the result.
- **FR-005**: The note MUST NOT change the exit code or the written chart.

### Key Entities

- **Register overlap**: (edited lane code, other lane code, bar) where the two lanes' pitch ranges in that bar share a pitch.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `--transpose 0` on the planted chart gives an output whose SHA-256 equals the parent's (AC-1).
- **SC-002**: BASS section 2 `--transpose 12` on the planted chart prints at least one note naming BASS, another lane and a bar (AC-2).
- **SC-003**: The existing chart-write tests keep passing.

## Assumptions

- "Lane" means the dialect lane code (BASS, CLAV, ...); bars are counted from 1 in the exported song.
- Planted inputs only: `tests/fixtures/chart/funk-002.mgchart`.
- The F#10 (c) and (d) cases were found fine and are out of scope.
