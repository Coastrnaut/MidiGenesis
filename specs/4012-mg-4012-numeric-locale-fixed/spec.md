# Feature Specification: Numbers are read the same on systems that use a decimal comma

**Feature Branch**: `feat/mg-4479-4635-lock-ref-write-order`

**Created**: 2026-12-26

**Status**: Draft

**Input**: User description: "MG-4012. On Linux and macOS with a decimal comma, the programs that make a Qt application object
read '92.5' as 92 and a spending cap of 1.90 as 1. Read every amount and cap independently of the locale and refuse text
that isn't read to its end. Look for other locale-dependent reads of money, tokens or limits. Add an acceptance point for the
cap. The comma-locale test says Skipped by name when the locale is missing. Sentences: research JPEND XSS.md (the lead's
brief named XYY.md; the MG-4012 rows are in XSS.md and XSS.tsv)."

## Background

On Linux and macOS, Qt takes over the system's number format when a program makes its application object. A German or
French system writes 92.5 as "92,5", so the C library's number readers then stop at the point: "92.5" is read as 92.
src has no call that sets the number format back (4fd72c77b9). Programs that make an application object: midigenesis_ws
(src/cli_ws/main.cpp:44, :54), its MCP server (src/cli_ws/mcp_main.cpp:86), the studio (src/gui/main.cpp:19), the visual
host (src/visualhost/main.cpp:134) and the paid tool real_validation (tests/tools/real_validation_main.cpp:12). The plain
`midigenesis` program has no Qt object and is not affected, so a test through it proves nothing. Windows is not affected and
its output stays byte for byte the same.

Worked numbers (research, by hand): 92.5 BPM is 648649 microseconds per quarter note, 92 is 652174. With a cap of 10 and a
worst case per cell of 1.90, five cells may be sent (5 x 1.90 = 9.50; a sixth would make 11.40). Pinned as 1, ten cells may
be sent, which can cost 19.00, and the plan prints the 1 without a warning. A worst case of 0.50 is read as 0 and refused
with the wrong reason.

Locale-dependent reads of money, tokens and limits (search of strtod, stod, stof and atof in src, tools and tests/tools at
4fd72c77b9):

| Place | What it reads | Program | Today |
|-------|---------------|---------|-------|
| src/ai/factory/factory_run.cpp:568 | factory cap and worst case per cell (USD-eq) | midigenesis_ws, midigenesis | wrong under a comma (1.90 → 1) |
| src/cli/factory_batch_cli.cpp:97 | percent limits of a factory batch | midigenesis_ws, midigenesis | refused under a comma (read to the end is checked) |
| src/cli_ws/ws_cli.cpp:2394, :2424 | --tempo | midigenesis_ws | wrong (92.5 → 92) |
| src/ai/ai.cpp:486, :502, :1060-1061 | tempo and length in a prompt's text | midigenesis_ws, studio | wrong |
| src/cli/lifecycle_cli.cpp:153-155, :185-186 | engineer, elapsed and QA hours; --budget, --reserve (seconds) | midigenesis | not affected by the locale; trailing text kept quietly ("1.5x" → 1.5) |
| src/orchestration/review_stdio.cpp:312 | a number's range check in a review reply | the program that runs the review | wrong when in a Qt program |
| tools/evidence/spend_stream.cpp:185 | --cap-usd | mg_evidence (no Qt) | not affected; read to the end is checked |
| tools/evidence/lane_switch.cpp:264 | weekly usage percent | mg_evidence (no Qt) | not affected; read to the end is checked |
| tools/evidence/poll/poll_main.cpp:440, :482 | wait limits in seconds | mg_evidence (no Qt) | not affected; trailing text kept quietly |

Token counts: no token count or token limit is read with these readers (they use whole-number readers or the JSON reader,
which is locale-free already).

## Clarifications

### Session 2026-12-26

- Q: Is setting the number format back enough, or must amounts and caps also be read without the locale? → A: Both. The call fixes every reader in the Qt programs; amounts, caps and limits are in addition read by a plain-decimal reader that never looks at the locale, so a later locale change or a new program without the call cannot change money (lead's instruction).
- Q: Is a comma accepted as the decimal sign in an amount ("1,90")? → A: No. It is refused with the option's message, the same on every system; nothing is guessed.
- Q: Which reads move to the plain-decimal reader? → A: The money, cap and limit rows of the Background table: factory cap and worst case, factory batch percents, lifecycle budget and reserve, poll waits, spend-stream cap and the lane-switch percent. Other numbers (tempo, length, scores) are fixed by the call.
- Q: What does the test do when no comma locale is installed? → A: It prints "not run: no comma locale" and returns CTest's skip code, so CTest lists it as Skipped by name. The Linux CI job sets a variable that turns a skip into a failure there.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A spending cap is pinned as written (Priority: P1)

A person on a German Linux system plans a factory batch with a cap of 10 and a worst case per cell of 1.90.

**Why this priority**: a cap read too low lets twice the planned money go out.

**Independent Test**: under an installed comma locale, `midigenesis_ws factory plan` with those options, then read the
pinned numbers in run.json.

**Acceptance Scenarios**:

1. **Given** a comma locale, **When** the person plans with `--cap-usd-eq 10 --cell-worst-usd-eq 1.90`, **Then** run.json
   pins 10 and 1.9, and the plan allows 5 cells. [planted: the reader that follows the locale; the pinned worst case reads 1]
2. **Given** a comma locale, **When** the worst case is 0.50, **Then** it is accepted as 0.5. [planted: the same]
3. **Given** any locale, **When** an amount or cap is not read to its last character ("1.90x", "1,90", "1.9.0", " 1.9"),
   **Then** the plan is refused with the option's existing message and nothing is pinned. [planted: the end not checked]
4. **Given** a run.json pinned earlier, **When** it is read again under a comma locale, **Then** its numbers are unchanged.

---

### User Story 2 - A decimal tempo keeps its decimals (Priority: P1)

**Independent Test**: under a comma locale, `midigenesis_ws compose --tempo 92.5`, and a brief whose prompt text says
"92.5 bpm"; read the tempo stored in the song.

**Acceptance Scenarios**:

1. **Given** a comma locale, **When** `midigenesis_ws compose --tempo 92.5` runs, **Then** the song stores 648649
   microseconds per quarter note, not 652174. [planted: the call removed]
2. **Given** a comma locale, **When** a brief's prompt text says "92.5 bpm", **Then** the same. (The JSON field `tempo` is
   read safely already, so a test that puts 92.5 there proves nothing.) [planted: the call removed]

---

### User Story 3 - Every program with an application object fixes the number format (Priority: P2)

**Acceptance Scenarios**:

1. **Given** the five places in src and tests/tools/real_validation_main.cpp, **When** the source check reads them, **Then**
   each calls the shared function on the line after the application object is made. [planted: the call before the object,
   which Qt then overrides; a new program without it]
2. **Given** a comma locale, **When** a tempo above the composer's limit is named, **Then** the line prints "210.5 BPM", not
   "210,5 BPM"; MGL and MusicXML bytes are compared as a guard only (they are written safely already). [planted: the locale
   set again after the call]
3. **Given** a comma locale, **When** the programs run, **Then** the interface language and other locale settings are
   unchanged: only the number format is set. [planted: all locale settings set]
4. **Given** one fixed plan, **When** it is compiled under the comma locale and under the C locale, **Then** the MIDI hash is
   the same (Linux and macOS). [planted: the call removed; the tempo reads 92]

### Edge Cases

- No comma locale installed: the test prints "not run: no comma locale" and CTest reports it as Skipped by name; it never
  passes. In the Linux CI job, which makes de_DE.UTF-8 in a step of its own before the tests, a skip is a failure.
- If every system skips, the result is reported as not run.
- On Windows the test sets a comma locale inside its own process for the shared readers (the C library there follows it);
  the Qt programs are not affected on Windows and their output stays byte for byte the same.
- `--tempo` at src/cli_ws/ws_cli.cpp:2394 (a brief's override) keeps ignoring a value it cannot read, as today; :2424
  refuses with its existing message.
- On Windows the in-process test returns the skip code when it cannot set a comma locale; it never passes without one.
- Whole-number options read with a check to the last character (src/cli/param_parse.cpp:20) are unchanged.
- The other test programs that make an application object (about 70) are outside.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every amount of money, every cap and every limit read from an option, a plan file or a prompt MUST be read the
  same under every locale: digits with at most one point, read to the last character; text not read to its end MUST be
  refused with the existing message of that option, and nothing is pinned or sent. The places in the Background table are
  in scope; a comma in an amount is refused, never read as a decimal sign.
- **FR-002**: The factory plan MUST pin `--cap-usd-eq 10 --cell-worst-usd-eq 1.90` as 10 and 1.9 under a comma locale and
  accept 0.50 as 0.5 (AC-6, new).
- **FR-003**: Each of the five programs in src and the paid tool MUST call one shared function on the line after its
  application object is made; the function sets only the number format back to the plain C form.
- **FR-004**: Under a comma locale, `midigenesis_ws` MUST read a tempo of 92.5 from an option and from a prompt's text as
  92.5 (AC-1).
- **FR-005**: Numbers written to song text, charts and messages MUST use a point under a comma locale (AC-3).
- **FR-006**: The interface language MUST be unchanged (AC-4).
- **FR-007**: The comma-locale test MUST run on Linux and macOS and give the same MIDI hash for one fixed plan under both
  settings; without a comma locale it MUST be reported as Skipped by name, and in the Linux CI job a skip MUST fail (AC-5).
- **FR-008**: Windows output MUST stay byte for byte the same.
- **FR-009**: Each acceptance point MUST have a plant that turns its test red with its own failure and green after revert.

### Key Entities

- **Plain decimal**: digits with at most one point, not starting or ending with the point, read to the last character.
- **Comma locale**: an installed locale whose decimal sign is a comma (de_DE.UTF-8 in the Linux CI job).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Under a comma locale, the factory plan pins 1.9, not 1, and allows 5 cells, not 10.
- **SC-002**: Under a comma locale, a tempo of 92.5 stores 648649 microseconds per quarter note (2 of 2 ways in).
- **SC-003**: 6 of 6 places with an application object call the function after it.
- **SC-004**: The comma-locale test is reported as passed or as Skipped by name, never as passed without running.

## Assumptions

- Research's reading of Qt's behaviour comes from Qt's documentation and the source; the wrong result was not run. The ledger
  asks to run the first clause without the fix first: if it passes, AC-1 is closed as refuted for the CLI and the guard kept.
- The mg_evidence tool has no Qt object; its money and limit reads move to the plain-decimal reader all the same
  (Clarifications), with their existing messages.
