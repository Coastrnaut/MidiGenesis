# Feature Specification: Lane codes everywhere, --hook by pattern or bar range, occurrences list (MG-3748)

**Feature Branch**: `feat/mg-3748-3752-cli-chart-ux`

**Created**: 2026-12-19

**Status**: Draft

**Input**: User description: "MG-3748: lane codes accepted everywhere; --hook by name or bar range; occurrence selectors; occurrences list --lane. AC-1 each listed command accepts a planted lane code. AC-2 --hook NAME and --hook BAR..BAR select the same planted occurrence. AC-3 occurrences list --lane L lists only that lane." Source: Music suggestion MS-19 (owner decision 306), CLI test-drive finding F#6 (music-testdrive/cli-f720663c14/FINDINGS.md).

## Clarifications

### Session 2026-12-19

Autonomous run (lead brief): each question was answered with the recommended default and recorded here.

- Q: Which bar does a note belong to when it is held across a bar line? → A: The bar of its onset only.
- Q: In what order does `occurrences list` print rows? → A: Sidecar row order (file order of the export), unchanged.
- Q: Is a selector letter case significant (pattern names, `last`)? → A: Pattern names are case-sensitive as written in the chart; `last` is lower case; lane codes are matched exactly, then case-insensitively as a fallback when unique.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Name a lane by its chart code in every chart command (Priority: P1)

A songwriter edits a chart with `chart-extract`, `chart-morph` and `chart-write` using lane codes such as `BASS` or `GTS`. Today `occurrences lock` refuses those codes and only accepts the MIDI track name ("12 Lead guitar"), so the writer has to look the name up. After this feature every listed command accepts the lane code (and still accepts the exact track name).

**Why this priority**: Without it the lock step cannot be written from what the writer already knows.

**Independent Test**: Export the planted chart with an occurrence sidecar, then run each listed command with the lane code `CLAV`; every run succeeds and names the same lane.

**Acceptance Scenarios**:

1. **Given** the planted funk chart and its sidecar, **When** `occurrences lock --lead CLAV --hook <id>` runs, **Then** it exits 0 and the lock names the lead lane "13 Clavinet" (the track the code stands for).
2. **Given** the same sidecar, **When** `occurrences lock --lead "13 Clavinet" ...` runs, **Then** the lock is byte-identical to the one made with the code.
3. **Given** the planted chart, **When** `chart-extract` and `chart-morph` run with `--lane CLAV`, **Then** both exit 0 (they already accept codes; the test guards it).
4. **Given** a lane that is neither a code of the sidecar's dialect nor a track name in the sidecar, **When** `occurrences lock --lead NOPE` runs, **Then** it exits with the bad-argument code 2, writes nothing, and the message lists the lane codes present in the sidecar.

---

### User Story 2 - Pick hook notes by pattern occurrence or by bars (Priority: P1)

The writer knows the hook as a pattern name (`clavEnd`) or as bars (68..68), not as hashed logical ids. `--hook` now accepts, as comma-separated items: a logical id (as today), a pattern name `NAME` (every note of that pattern in the lead lane), an occurrence selector `NAME[K]` or `NAME[last]` (the K-th placement pass of the pattern in song order), or a bar range `A..B` (1-based, inclusive; needs `--midi` with the export the sidecar describes).

**Why this priority**: This is the core of finding F#6: the ids had to be dug out of a 1 MB sidecar.

**Independent Test**: Make two locks on the planted chart, one with `--hook clavEnd[last]` and one with `--hook 68..68 --midi export.mid`; their `hooks` lists are equal.

**Acceptance Scenarios**:

1. **Given** the planted sidecar and its MIDI, **When** a lock is made with `--hook NAME[last]` and another with `--hook A..B --midi FILE` covering the same placement's bars, **Then** both locks list exactly the same logical ids.
2. **Given** a pattern name that has no note in the lead lane, **When** the lock runs, **Then** it exits 2 naming the selector and writes nothing.
3. **Given** a bar range without `--midi`, or a `--midi` file whose SHA-256 differs from the sidecar's `midi_sha256`, **When** the lock runs, **Then** it exits 2 with a message naming the missing or mismatching file.
4. **Given** `NAME[K]` with K larger than the number of placement passes, **When** the lock runs, **Then** it exits 2 and the message states how many passes the pattern has.

---

### User Story 3 - List the occurrences of one lane (Priority: P2)

`occurrences list --sidecar FILE [--lane CODE|NAME] [--midi FILE]` prints one short line per note of the lane: logical id, lane, the `NAME[K]` selector that picks it and, with `--midi`, its 1-based bar. A last line gives the count.

**Why this priority**: It replaces reading the sidecar by hand, but the lock works without it.

**Independent Test**: List the planted sidecar with `--lane BASS`; every line names the bass track and the count equals the number of bass rows in the sidecar.

**Acceptance Scenarios**:

1. **Given** the planted sidecar, **When** `occurrences list --sidecar S --lane BASS` runs, **Then** every listed line names lane "08 Electric bass, finger and slap" (the BASS track) and no other lane, and the count line equals the sidecar's BASS row count.
2. **Given** no `--lane`, **When** the list runs, **Then** all rows are listed.
3. **Given** an unknown lane, **When** the list runs, **Then** it exits 2 listing the sidecar's lane codes.

### Edge Cases

- A note held across a bar line belongs to the bar of its onset.
- A sidecar row with no logical id (an untraced note) is listed with `-` as id and is never selected by `--hook`.
- A derived note (from a layer or derivation) belongs to the pattern and placement of its root written event.
- A pattern used by two lanes: `--hook NAME` selects only the lead lane's notes.
- A selector item that matches a logical id of the sidecar is always read as that id.
- Duplicate items, or two items selecting the same note, are refused as today ("named twice").

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `occurrences lock --lead` and `occurrences list --lane` MUST accept a lane code of the sidecar's dialect or an exact track name present in the sidecar; a code resolves to its track name before use (exact match first, then a unique case-insensitive match), so a lock made with the code is byte-identical to one made with the name.
- **FR-002**: `chart-extract --lane`, `chart-morph --lane` and the `--fit-parent ... --lane` options of `generate` and `preview` MUST keep accepting lane codes (listed commands of AC-1).
- **FR-003**: An unknown lane MUST be refused with exit code 2 (bad argument), with the valid lane codes in the message, and nothing written.
- **FR-004**: `--hook` MUST accept comma-separated items, each a logical id, `NAME`, `NAME[K]` (K >= 1), `NAME[last]` or `A..B` (1 <= A <= B), expanded to the logical ids of the lead lane's notes they select, in the order the lock already uses (sorted, unique).
- **FR-005**: A placement pass of a pattern MUST be one (placement, repeat) pair of the written root event, ordered in song order by section, statement, position and repeat number.
- **FR-006**: A bar range MUST need `--midi FILE.mid` whose SHA-256 equals the sidecar's `midi_sha256`; a note's bar is the 1-based bar of its onset in that file's meter.
- **FR-007**: An item that selects no note of the lead lane, an out-of-range K, a malformed range, a missing or mismatching `--midi` MUST exit 2 with a message naming the item, and write nothing.
- **FR-008**: `occurrences list` MUST print one line per selected row: `logical_id<TAB>lane<TAB>NAME[K]<TAB>bar` (`-` for a missing value; bar only with `--midi`), in sidecar row order, then a final line `N notes`; no line longer than 4096 bytes.
- **FR-009**: Existing lock files, the lock schema and `occurrences lock-check` MUST stay unchanged; logical-id-only invocations give the same bytes as before.
- **FR-010**: The usage of `occurrences` MUST document the new forms.

### Key Entities

- **Occurrence sidecar**: the existing `mg.export.occurrences/1` file; rows carry lane (track name), occurrence key, MIDI id and logical id; the file names its dialect and MIDI SHA-256.
- **Hook selector**: an item of `--hook`, as listed in FR-004.
- **Placement pass**: one pass of a pattern at one placement in the song (FR-005).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every command listed in FR-001/FR-002 accepts the planted lane code `CLAV` (or `BASS`) with exit 0 (AC-1).
- **SC-002**: On the planted chart, `--hook NAME[last]` and `--hook A..B` produce locks with identical hook lists (AC-2).
- **SC-003**: `occurrences list --lane BASS` lists only BASS rows and its count equals the sidecar's BASS row count (AC-3).
- **SC-004**: A writer can make a hook lock without opening the sidecar file: one list command and one lock command.

## Assumptions

- Lane codes are the dialect's codes (funk or industrial) named by the sidecar's `dialect` field.
- Bars are counted from the exported MIDI's own meter; the chart's sections are not consulted.
- Tests use only the committed synthetic fixture `tests/fixtures/chart/funk-002.mgchart` (planted inputs, no delivered songs).
- The anchors file of `chart check --identity` keeps its own lane names; it is out of scope here.
- Exit code 2 for bad arguments follows MG-3749 in the same group.
