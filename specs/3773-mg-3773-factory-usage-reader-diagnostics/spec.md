# Feature Specification: Factory auto-usage keeps the raw report on a reader failure and retries on a schedule

**Feature Branch**: `feat/g-factory-followups`
**Created**: 2026-12-20
**Status**: Draft
**Input**: MG-3773. Music's Factory-200 runs stopped twice with `cli.usage.reader_failed` while the funk and industrial
runners were both asking Claude Code for its usage report. The report read fine moments later, and nothing was kept to
show what went wrong.
Amendment 2026-12-20 (coordinator, after the probe): the reader's own call reads the same report as a plain call; the
failures were a window of about 6 minutes (03:11-03:17 EST) in which the report showed no figures. One retry after
3 seconds is too short for that, so the reader retries on a schedule (3, 30 and 60 seconds) and logs every try.

## Clarifications

### Session 2026-12-20

- Q: Is a failed exit or a timeout also retried? → A: Yes, every `cli.usage.reader_failed` is retried on the schedule; only the report text of an exit-0 answer that cannot be read is saved.
- Q: How long may a reader wait for its machine-wide turn? → A: Up to the report time limit plus 30 seconds (120 seconds); past that it reads anyway, and the retries cover a clash.
- Q: How long does the reader keep trying before it pauses? → A: Three retries, after 3, 30 and 60 seconds (about 93 seconds in all), one named schedule; planted tests replace the waits through a test setting, never real sleeps (amendment 2026-12-20).
- Q: Does the saved text count as a transcript that needs the opt-in encryption? → A: No; it is the usage report only (no prompt or reply), masked and capped, kept in the run folder like usage-log.jsonl.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A failed reading leaves the text to diagnose (Priority: P1)

A person whose `--auto-usage` run paused because the usage report could not be read finds the report text the run
received, saved next to the usage log and named in the pause, with personal details and secrets masked.

**Why this priority**: without the text nobody can tell a changed report format from a garbled read.

**Independent Test**: plant a report that cannot be read; the run pauses and the saved file holds the masked text.

**Acceptance Scenarios**:

1. **Given** a planted report that cannot be read on any of the four tries (the first and three retries), **When** the run asks for a reading, **Then** it pauses
   with `factory.usage_unknown`, nothing is sent, the usage log has four lines, each with its reason and its own
   `usage-raw-<at>.txt` holding the received text, and the pause message names the last file (AC-1).
2. **Given** a planted report containing an e-mail address and a token-shaped string, **When** it is saved, **Then**
   neither appears in the file; each is replaced by a mask (AC-3).

---

### User Story 2 - A passing window does not stop the run (Priority: P1)

A report that cannot be read for a while (up to about a minute and a half) but reads on a retry gives a reading; the
run continues, and every failed try is visible in the usage log (AC-2).

**Independent Test**: plant a report that fails on its first read only.

**Acceptance Scenarios**:

1. **Given** a report that fails once and reads on the first retry, **When** the run asks for a reading, **Then** the
   reading is recorded, the run does not pause, and the usage log shows the failed try and then the reading.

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
- A failure that is not a reading problem but an unwritable usage log: not retried; the run pauses as before.
- A reader that holds the machine-wide turn and dies: the next reader takes the turn over.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the received usage report cannot be read, the factory reader MUST save the text it received, cut to
  64 KiB, with e-mail addresses and token-shaped strings masked, as `usage-raw-<at>.txt` in the usage-log folder
  (`<at>` the reading time, `YYYYMMDDTHHMMSSZ`).
- **FR-002**: The usage-log line of that failure MUST name the file (`raw_file`), and the run's pause message MUST name it.
- **FR-003**: On `cli.usage.reader_failed` the factory reader MUST try again after 3, 30 and 60 seconds (three retries,
  one named schedule, about 93 seconds in all) before giving up; every try appends its own usage-log line with its
  reason (and its own saved file when the text cannot be read). `cli.usage.api_key_set` and an unwritable usage log are
  never retried. A test setting replaces the waits so planted tests never sleep for real.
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
- **SC-002**: A report that fails once and reads on the first retry causes 0 pauses (AC-2); a report that never reads
  pauses after exactly 4 tries, each logged with its reason (AC-1).
- **SC-003**: 0 planted e-mail addresses or token-shaped strings appear in a saved file (AC-3).
- **SC-004**: Two concurrent readers: 2 of 2 get a reading (AC-4).
- **SC-005**: 0 sends and 0 credential reads in the tests (AC-5).

## Assumptions

- "Token-shaped" means a run of 24 or more letters, digits, `_` or `-` that holds both letters and digits, and anything
  starting with `sk-`; the usage report's own lines have none.
- The masks are `[email]` and `[token]`.
- The machine-wide turn is a lock file in the system's temporary folder, released when its holder ends.
