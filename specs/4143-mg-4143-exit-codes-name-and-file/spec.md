# Feature Specification: Exit 2 for an unknown name, 4 for a file that cannot be parsed (MG-4143)

**Feature Branch**: `fix/cli-chart-faults`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Fault from the re-check of passed features (C:/GIT/MidiGenesis-tmp/rechecks/MG-3749.md, gaps G1-G3),
predecessor MG-3749. "Every listed command uses 2 for an unknown name and 4 for a file it cannot parse." Ledger
acceptance: AC-1 each route in the report exits 2 and names the value [planted: today's code]; AC-2 a text file gives 4
and a missing file 3 for all five occurrences forms, and chart-extract gives 4 for a file that is no chart; AC-3
straddle, stale hash and wrong approval stay 5; AC-4 scripts of ours that read these codes are updated.

## Fault confirmed

Read on fb5dd0b012 (with main merged at ef8d378849). The program's usage line promises "2 bad argument (unknown
option, value or name)" and "4 input not understood" (src/cli/main.cpp:232), but:

- `analyze FILE --melody-track nosuch` exits 5 (src/cli/main.cpp:973-980).
- `chart-write REQ --notes-from-midi F --track nosuch` exits 5 (src/cli/main.cpp:2612-2618).
- `chart-morph REQ --base CHART --strategy nosuch` exits 5: the writer gives `chart.morph.strategy`
  (src/mgl/chart_writer.cpp:559-562) and chart-write/chart-morph pass every writer refusal on as 5
  (src/cli/main.cpp:2638) instead of through the code table (src/cli/main.cpp:201-206).
- A chart-write or chart-morph request with dialect `jazz`, or a chart-write request with lane `NOPE`, exits 5
  (src/mgl/chart_writer.cpp:952, 955, the same line 2638), and the message does not name the value; chart-replace with
  dialect `jazz` exits 5 (src/mgl/chart_writer.cpp:1458), while an unknown lane in a chart-replace request exits 2.
- `occurrences` gives one code, "io", for a missing file and for a file that is not JSON (src/cli/main.cpp:2862-2866),
  and every caller exits 3 (2897, 2911, 2925, 2961, 2963, 2988, 2990); `occurrences join --trace` does the same
  itself (3016).
- `chart-extract` on a text file that is no chart exits 5 with `chart.extract.base` (src/mgl/chart_writer.cpp:421-424),
  where `chart lint` and `chart check` give 4 for it (src/cli/chart_identity_cli.cpp:54-57, 123).

The fault is real; batch P did not touch these lines.

## Clarifications

### Session 2026-12-22

Autonomous run (lead brief): answered with the recommended defaults.

- Q: Which names move to exit 2? → A: Only a name that matches nothing: no track with that exact name
  (`--melody-track`, `--track`), no strategy with that id in the catalog (`morph.strategy`), a dialect that is not funk
  or industrial (chart-write, chart-morph and chart-replace requests), a lane code the dialect does not have
  (chart-write and chart-morph requests). The message names the value as typed.
- Q: What about a name that exists but cannot be used (a drum track or a track without notes as the melody, a strategy
  that is disabled or is not an existing-part performance strategy, a seed out of range)? → A: Unchanged, exit 5: the
  name is right and a rule refuses it.
- Q: Two tracks with the same name, or no `--track` while the MIDI file has several sounding tracks? → A: Unchanged,
  exit 5 with today's message; the name exists, and the second case is outside the re-check's routes.
- Q: What is "a file that is no chart" for chart-extract? → A: An empty file, a file where the reader stops on a line it
  cannot read at all, or a file with neither a `PAT` nor a `SECTION` line. It exits 4 with the code
  `chart.extract.unreadable`. A chart that has sections but fails the strict check, has no END OF SONG line, or is
  asked for a section past its end keeps exit 5 (`chart.extract.base`, kept on purpose by MG-3765).
- Q: Which occurrences inputs are "files it cannot parse"? → A: The JSON inputs: `--sidecar`, `--anchors`, `--lock`,
  `--join`, `--before`, `--after` and `--trace`. Empty or not JSON exits 4; missing or unreadable exits 3. A JSON file
  of the wrong kind (for example not an `mg.export.occurrences/1` sidecar) and the MIDI inputs (`--midi`,
  `--before-midi`, `--after-midi`) keep their present codes.
- Q: Does the MCP server change? → A: The chart tools share the writer, so `chart.extract` gives
  `chart.extract.unreadable` and `chart.morph` gives the new unknown-strategy code `chart.morph.strategy_name` for the
  same inputs, with the same messages as the command line. No tool schema changes.
- Q: Does `midi-export --lineage-sidecar` (a lineage file that is not JSON exits 3, src/cli/main.cpp:2809) change? → A:
  No. midi-export is not a listed command of MG-3749; it is reported to the lead as an open point.
- Q: Is a morph strategy that is empty or not a string (`"strategy": 5`) an unknown name or a rule refusal? → A: An
  unknown name: it matches no catalog id, so it exits 2 with `chart.morph.strategy_name` and the message shows the value
  as written in the request.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A typing mistake in a name reads as a bad argument (Priority: P1)

A batch script calls the chart commands and must decide whether to fix its own call or try another edit. After this
fix, a name that matches nothing exits 2 and the message names the value, on every route of the re-check.

**Why this priority**: A script that reads 5 for a typing mistake tries another edit, which cannot succeed.

**Independent Test**: Run each route with a name that matches nothing (planted fixture funk-002 and a MIDI file exported
from it) and check exit 2, the value in the message, no file written. Planted fault: today's code, which exits 5 on
each route.

**Acceptance Scenarios**:

1. **Given** the MIDI export of funk-002, **When** `analyze A.mid --melody-track nosuch` runs, **Then** it exits 2,
   prints `nosuch` in the message and no result (AC-1). Planted fault: today's exit 5.
2. **Given** the same MIDI file and a KICK request, **When** `chart-write REQ --notes-from-midi A.mid --track nosuch`
   runs, **Then** it exits 2 and names `nosuch` (AC-1). Planted fault: today's exit 5.
3. **Given** a BASS section 3 extraction of funk-002, **When** `chart-morph REQ --base funk-002 --strategy nosuch`
   runs, **Then** it exits 2 with `[chart.morph.strategy_name]` and names `nosuch` (AC-1). Planted fault: today's
   `chart.morph.strategy` with exit 5.
4. **Given** that extraction with dialect `jazz`, **When** chart-write and chart-morph read it, **Then** each exits 2 and
   names `jazz`; **Given** a chart-replace request with dialect `jazz`, **Then** it exits 2 and names `jazz` (AC-1).
   Planted fault: today's exit 5 without the value.
5. **Given** that extraction with lane `NOPE`, **When** chart-write and chart-morph read it, **Then** each exits 2, names
   `NOPE` and lists the funk lane codes (AC-1). Planted fault: today's exit 5 (chart-write: "Unknown lane in this
   dialect" without the value).
6. **Given** each of the routes above, **When** it is refused, **Then** no output file is written.

---

### User Story 2 - A file that cannot be parsed reads as 4, a missing file as 3 (Priority: P1)

A script that gets 3 looks for a missing file; one that gets 4 looks at the file's content. After this fix the five
occurrences forms and chart-extract tell the two apart.

**Why this priority**: The report's second gap; the codes are the documented contract.

**Independent Test**: For each occurrences form, give one JSON input as a text file (then as a missing path) and check
4 (then 3). Run chart-extract on a text file. Planted fault: today's code, which exits 3 for the text file and 5 for
chart-extract.

**Acceptance Scenarios**:

1. **Given** a text file `not.json`, **When** `occurrences join --trace`, `occurrences join --by-position`,
   `occurrences lock`, `occurrences lock-check` and `occurrences list` read it as one of their JSON inputs, **Then**
   each exits 4 and names the option (AC-2). Planted fault: today's exit 3.
2. **Given** a path that does not exist, **When** the same five forms read it, **Then** each exits 3 (AC-2).
3. **Given** a text file that is no chart and an empty file, **When** `chart-extract FILE --dialect funk --section 1
   --lane BASS` runs, **Then** it exits 4 with `[chart.extract.unreadable]` (AC-2). Planted fault: today's
   `chart.extract.base` with exit 5 (and exit 2 for the empty file).
4. **Given** a chart that has sections but no END OF SONG line, **When** chart-extract reads it, **Then** it still exits
   5 with `chart.extract.base` (AC-2).

---

### User Story 3 - Rule refusals stay 5 (Priority: P1)

The rules that refuse a well-formed, correctly named call keep exit 5, so scripts that try another edit on 5 still do.

**Why this priority**: The fix must not move the refusals the other way.

**Independent Test**: Run the planted straddle, stale hash and wrong approval and check exit 5 with their codes.
Planted fault: a code table that maps every chart refusal to 2.

**Acceptance Scenarios**:

1. **Given** funk-002, **When** `chart-extract --section 1 --lane CLAV` runs without `--boundary-policy preserve`,
   **Then** it exits 5 with `[chart.extract.straddle]` (AC-3).
2. **Given** funk-002, **When** chart-extract is given a wrong `--source-sha256`, **Then** it exits 5 with
   `[chart.extract.stale]`; **When** chart-morph reads a request whose `source_sha256` is stale, **Then** it exits 5
   (AC-3).
3. **Given** a morph preview, **When** `--approve-sha256` names another hash, **Then** chart-morph exits 5 and writes
   nothing (AC-3).
4. **Given** the drum track `01 Kick`, **When** `analyze --melody-track "01 Kick"` runs, **Then** it still exits 5.

---

### User Story 4 - Our own scripts and tests read the new codes (Priority: P2)

**Why this priority**: AC-4; a reader that branches on the old codes would misread the new ones.

**Independent Test**: Search the repository's scripts and tests for readers of these routes' codes; update each one
that branches on them, and record the search.

**Acceptance Scenarios**:

1. **Given** the review scripts, **When** a chart command fails, **Then** they read 2, 4 and 5 alike as a caller error
   (scripts/experiments/review/chart_review.py:104), so they need no change; the search is recorded in research.md.
2. **Given** the test that expects 5 for the melody names `14 Electric Piano` and `missing`
   (tests/cli/chart_midi_analysis.cmake:72-74), **When** it runs, **Then** it expects 2 for those two and 5 for
   `01 Kick` and `26 Vibes` (AC-4).

### Edge Cases

- `--melody-track ""` (empty) names nothing: exit 2.
- A morph strategy that is empty or not a string matches no catalog id: exit 2 with `chart.morph.strategy_name`.
- A track name that differs only in case (`14 Electric Piano` for `14 Electric piano`) matches nothing: exit 2.
- A chart-write request without a `dialect` field exits 2 ("Specify funk or industrial"), the same code as an unknown
  dialect.
- An occurrences JSON input that is an empty file is not JSON: exit 4.
- A directory given as a JSON input cannot be read: exit 3.
- The chart-morph lane form (`chart-morph CHART --dialect --section --lane`) on a text file exits 4, as chart-extract.
- A successful call prints and writes the same bytes as today (the byte corpus of tests/cli/cli_faults_bytes.cmake).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A name that matches nothing MUST exit 2 with a message that contains the value as typed, on these routes:
  `analyze --melody-track`, `chart-write --notes-from-midi --track`, the morph strategy id (`chart-morph --strategy`
  or `morph.strategy`), the request dialect of chart-write, chart-morph and chart-replace, and the request lane of
  chart-write and chart-morph.
- **FR-002**: chart-write and chart-morph MUST send every writer refusal through the one code table, so a code marked
  as a bad argument exits 2 and the rest exit 5.
- **FR-003**: The occurrences forms join (`--trace`), join `--by-position`, lock, lock-check and list MUST exit 4 when a
  JSON input is empty or not JSON, naming the option, and 3 when it is missing or unreadable.
- **FR-004**: chart-extract (and the chart-morph lane form, which extracts the same way) MUST exit 4 with
  `chart.extract.unreadable` for an empty file, a file whose reading stops on a line it cannot read at all, or a file
  with neither a PAT nor a SECTION line.
- **FR-005**: The straddle (`chart.extract.straddle`), stale hash (`chart.extract.stale`, a stale morph request) and
  wrong approval (`--approve-sha256`) refusals, a name that exists but is refused by a rule, and the chart rule
  problems of `chart.extract.base` MUST keep exit 5.
- **FR-006**: The repository's scripts and tests that read these routes' exit codes MUST be updated to the new codes.
- **FR-007**: Every call that succeeds MUST print and write the same bytes as before.

### Key Entities

- **Code table**: the command line's one mapping from a refusal code to exit 2 (bad argument), 4 (input not understood)
  or 5 (refused by a rule).
- **Route**: one command with one input that names something (a track, a strategy, a dialect, a lane) or one file input.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 8 of 8 name routes (melody track, MIDI track, strategy, chart-write dialect, chart-morph dialect,
  chart-replace dialect, chart-write lane, chart-morph lane) exit 2 and name the value (AC-1).
- **SC-002**: 5 of 5 occurrences forms exit 4 for a text file and 3 for a missing file, and chart-extract exits 4 for a
  text file and for an empty file (AC-2).
- **SC-003**: 3 of 3 planted rule refusals (straddle, stale hash, wrong approval) exit 5 (AC-3).
- **SC-004**: Every repository reader of these codes found by the search is updated or recorded as reading them alike
  (AC-4).
- **SC-005**: The 26 rows of the byte corpus are unchanged.

## Assumptions

- Planted inputs only: the committed fixtures under `tests/fixtures/chart/`, a MIDI file exported from them, and text
  files written by the test.
- The tests run the shipped `midigenesis` program, the user's way; the MCP checks run `midigenesis_mcp` over stdio.
- The MGL schema and grammar, `theory::instrumentForTrack`, frozen hashes and docs/lab/paper/deviations.md do not change.
- Commands outside MG-3749's list (midi-export, generate, validate) keep their codes.
