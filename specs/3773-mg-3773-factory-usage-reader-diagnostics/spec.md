# Feature Specification: Factory auto-usage keeps the raw report on a reader failure and retries once

**Feature Branch**: `feat/g-factory-followups`
**Created**: 2026-12-20
**Status**: Draft
**Input**: MG-3773. Music's Factory-200 runs stopped twice with `cli.usage.reader_failed` while the funk and industrial
runners were both asking Claude Code for its usage report. The report read fine moments later, and nothing was kept to
show what went wrong.

## Clarifications

### Session 2026-12-20

- Q: Is a failed exit or a timeout also retried? → A: Yes, every `cli.usage.reader_failed` gets one more try; only the report text of an exit-0 answer that cannot be read is saved.
- Q: How long may a reader wait for its machine-wide turn? → A: Up to the report time limit plus 30 seconds (120 seconds); past that it reads anyway, and the retry covers a clash.
- Q: Does the saved text count as a transcript that needs the opt-in encryption? → A: No; it is the usage report only (no prompt or reply), masked and capped, kept in the run folder like usage-log.jsonl.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A failed reading leaves the text to diagnose (Priority: P1)

A person whose `--auto-usage` run paused because the usage report could not be read finds the report text the run
received, saved next to the usage log and named in the pause, with personal details and secrets masked.

**Why this priority**: without the text nobody can tell a changed report format from a garbled read.

**Independent Test**: plant a report that cannot be read; the run pauses and the saved file holds the masked text.

**Acceptance Scenarios**:

1. **Given** a planted report that cannot be read on either try, **When** the run asks for a reading, **Then** it pauses
   with `factory.usage_unknown`, nothing is sent, a file `usage-raw-<at>.txt` holds the received text, and the pause
   message and the usage-log line name that file (AC-1).
2. **Given** a planted report containing an e-mail address and a token-shaped string, **When** it is saved, **Then**
   neither appears in the file; each is replaced by a mask (AC-3).

---

### User Story 2 - A passing hiccup does not stop the run (Priority: P1)

A report that cannot be read once but reads on a second try a moment later gives a reading; the run continues (AC-2).

**Independent Test**: plant a report that fails on its first read only.

**Acceptance Scenarios**:

1. **Given** a report that fails once and then reads, **When** the run asks for a reading, **Then** the reading is
   recorded and the run does not pause.

---

### User Story 3 - Two runs on one machine both read their usage (Priority: P1)

Two factory runs on the same machine ask for usage at the same moment; both get a reading (AC-4).

**Acceptance Scenarios**:

1. **Given** two readers started together, **When** both read, **Then** both get a reading; the reads take turns.

### Edge Cases

- A report longer than 64 KiB: only the first 64 KiB is saved, with a note that it was cut.
- An empty report: the file is written with no text (an empty answer is itself the evidence).
- A failure that is not a reading problem (an API-key variable set, the program missing, no answer within the time
  limit, a failed exit): no report text to keep; the API-key refusal is not retried (nothing is started).
- Two failures in the same second: the second file gets a numbered name; nothing is overwritten.
- A reader that holds the machine-wide turn and dies: the next reader takes the turn over.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the received usage report cannot be read, the factory reader MUST save the text it received, cut to
  64 KiB, with e-mail addresses and token-shaped strings masked, as `usage-raw-<at>.txt` in the usage-log folder
  (`<at>` the reading time, `YYYYMMDDTHHMMSSZ`).
- **FR-002**: The usage-log line of that failure MUST name the file (`raw_file`), and the run's pause message MUST name it.
- **FR-003**: On `cli.usage.reader_failed` the factory reader MUST try once more after a short wait (3 seconds) before
  giving up; each try appends its own usage-log line. `cli.usage.api_key_set` is never retried.
- **FR-004**: Reads of the usage report on one machine MUST take turns (one at a time across processes), so two runs
  reading together both get a reading.
- **FR-005**: Only the report's standard output is read and saved; Claude Code's stored credentials and settings are
  never opened (AC-5). The studio's own usage readings keep the report text unsaved, as before.
- **FR-006**: Tests MUST use planted reports only; nothing is sent.

### Key Entities

- **Raw report file**: `usage-raw-<at>.txt`, masked text, at most 64 KiB plus a cut note.
- **Usage-log line**: gains `raw_file` on a failure whose text was saved.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every unreadable report that pauses a run leaves exactly one saved file per try, named in the pause (AC-1).
- **SC-002**: A report that fails once and reads on the second try causes 0 pauses (AC-2).
- **SC-003**: 0 planted e-mail addresses or token-shaped strings appear in a saved file (AC-3).
- **SC-004**: Two concurrent readers: 2 of 2 get a reading (AC-4).
- **SC-005**: 0 sends and 0 credential reads in the tests (AC-5).

## Assumptions

- "Token-shaped" means a run of 24 or more letters, digits, `_` or `-` that holds both letters and digits, and anything
  starting with `sk-`; the usage report's own lines have none.
- The masks are `[email]` and `[token]`.
- The machine-wide turn is a lock file in the system's temporary folder, released when its holder ends.
