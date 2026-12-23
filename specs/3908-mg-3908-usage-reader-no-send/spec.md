# Feature Specification: Usage reader never sends a prompt (MG-3908)

**Feature Branch**: `feat/usage-reader-no-send` (spec directory `3908-mg-3908-usage-reader-no-send`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-3908 (allocated by the second critical-path agent under owner decision 322; a change to the passed
features MG-3662, MG-3769 and MG-3773, cycle-time rule 8). Name: "Usage reader never sends a prompt: plain -p /usage,
refuse model replies, no retry on them". Music's report of 2026-12-22: on Claude Code CLI 2.1.353 the usage reader's
arguments (`-p /usage` followed by `--setting-sources project,local`, `--settings {"disableAllHooks":true}`, `--tools ""`,
`--strict-mcp-config` and `--no-session-persistence`) made Claude Code send "/usage" to the model as a prompt instead of
printing its local usage report: a hidden model send on the person's account. Plain `claude -p "/usage"` with no other
argument printed the report, for example "Current week (all models): 0% used · day 5 of 7 · resets Dec 24, 4pm" with no
"Current session" line. The factory's automatic retries after a failed read (3, 30 and 60 seconds, MG-3773) would
multiply any such hidden send.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended, reversible default.

- Q: Which text counts as a usage label when deciding between a broken report and a model reply? → A: A line that, after leading spaces, starts with "Current session" or "Current week" (any model scope, exact case), or whose first word is "usage" (any case, followed by the end of the line, a space or a colon; Claude Code's report heading and its transient no-figure states); output with no such line and at least one non-space character is a suspected model reply.
- Q: Is the "possible send" a separate usage-log line or a field of the read's line? → A: A field (`possible_send: true`) on the read's one line, so every read stays one line and the person counts possible sends by counting lines with that field.
- Q: What does the paused factory run tell the person? → A: The pause note says "Claude Code answered the usage command with text that looks like a model reply, so the command may have been sent to the model as a prompt (counted as a possible send in usage-log.jsonl); it was not tried again and nothing else was sent", followed by the kept raw-file name.
- Q: What does the studio route do with a suspected model reply? → A: It returns the code and logs the line; there is no reading, so the guard refuses the send with its existing `cli.usage.unknown` and the studio never retries on its own.

## What already exists (MG-3662, MG-3769, MG-3773, MG-3774)

- The usage reader runs Claude Code's usage report before and after each Claude Code send of a factory run started with
  `--auto-usage`, and when the studio asks for a reading. It refuses to start when any API-key variable is set
  (`cli.usage.api_key_set`, nothing started), never passes `--bare`, gives the program its arguments as a list, closes its
  input, stops it after 90 seconds, and reads only its standard output; stored credentials are never opened.
- A report with a "Current week (all models): N%" line (and, if present, a readable "Current session: N%" line) is a
  reading. Anything else is `cli.usage.reader_failed`.
- Every read appends one line to the usage log (`usage-log.jsonl`): the figures, or the failure code and reason.
- In a factory run, a `cli.usage.reader_failed` read is tried again after 3 s, 30 s and 60 s; if all fail the run pauses
  with `factory.usage_unknown` and sends nothing.
- With `MG_NO_LIVE_CALLS=1` only a planted stand-in program may start (MG-3774).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Reading usage never sends a prompt to the model (Priority: P1)

A person runs a factory batch over Claude Code on their subscription with automatic usage readings. Each reading only
asks Claude Code to print its own local usage report; it never makes Claude Code send anything to the model, so it costs
no usage and nothing leaves the machine through it beyond what Claude Code itself does for its report.

**Why this priority**: a hidden model send on the person's account breaks the product's consent rule (the person sees
the outbound content before each send) and spends their usage.

**Independent Test**: a planted fake Claude Code records the arguments it was started with; the reader's arguments are
exactly `-p` and `/usage`, and no argument other than `/usage` can be read as a prompt.

**Acceptance Scenarios**:

1. **Given** the reader starts the planted fake, **When** it reads usage, **Then** the fake's recorded arguments after
   the fake's own name are exactly `-p /usage`, with no `--bare` and no other argument.
2. **Given** the fake prints a weekly-only report, **When** the reader reads it, **Then** the reading is ok with the
   weekly figure and no five-hour figure.
3. **Given** the fake prints a report with a session line and a weekly line, **When** the reader reads it, **Then** the
   reading is ok with both figures.

---

### User Story 2 - A model reply is caught and never retried (Priority: P1)

If Claude Code ever answers the usage command with model prose (a sign that it sent "/usage" to the model), the reader
says so plainly, records a "possible send" line in the usage log so the person can count it, and does not try again.
The factory run pauses and sends nothing else.

**Why this priority**: retrying would repeat a possible model send up to three more times.

**Independent Test**: the fake prints a short paragraph of prose with no usage labels; the read fails with
`cli.usage.reader_model_reply_suspected`, the fake was started exactly once, the usage log holds one line marked as a
possible send, and the factory run pauses.

**Acceptance Scenarios**:

1. **Given** the fake prints model prose, **When** the studio route reads usage, **Then** the result is
   `cli.usage.reader_model_reply_suspected` and its usage-log line carries `possible_send: true`.
2. **Given** the fake prints model prose in a factory run with `--auto-usage`, **When** the runner asks for a reading,
   **Then** the fake is started exactly once, the run pauses with `factory.usage_unknown` and a plain message naming the
   possible model send, and no cell is sent.
3. **Given** the fake prints an empty output or exits non-zero, **When** the factory reader reads, **Then** the result is
   `cli.usage.reader_failed` and MG-3773's retries still run (four starts in all).

---

### User Story 3 - Existing protections still hold (Priority: P2)

The API-key refusal, the auth-mode record, the no-live-calls switch and the no-network rule are unchanged.

**Independent Test**: with an API-key variable set the reader refuses and the fake is started zero times; with
`MG_NO_LIVE_CALLS=1` only the planted fake may start; the reader itself opens no network connection.

**Acceptance Scenarios**:

1. **Given** `ANTHROPIC_API_KEY` is set, **When** the reader reads, **Then** the result is `cli.usage.api_key_set` and the
   fake was never started.
2. **Given** any read, **When** its usage-log line is written, **Then** the line names the auth mode (`subscription`, or
   `api_key_set` when an API-key variable refused the read).

### User Story 4 - A usage read is never a song (Priority: P2)

Research (FR-009): a usage read is bookkeeping, not a song. It never shows up as a cell, an attempt or a position in the
start order, and each read is its own usage-log line with its time and exit code.

**Acceptance Scenarios**:

1. **Given** a one-cell factory run with `--auto-usage`, **When** it reads usage before and after its send, **Then** it
   has one cell folder and one attempt, and two usage-log lines, each with `at_utc` and `exit_code` 0.
2. **Given** an interleave of two runs with `--auto-usage`, **When** it ends, **Then** `order.json` holds one position
   per cell and none for a usage read, and each cell record's `order` stamp is a different position.
3. **Given** a read stopped at its time limit, **When** its usage-log line is written, **Then** `exit_code` is null.

### Edge Cases

- Output that has some usage labels (for example "Current session: 5%" or "Current week (Opus): 12%") but no
  "Current week (all models):" line is a broken report, not a model reply: `cli.usage.reader_failed`, retried as before.
- Empty output (no characters, or only spaces and line breaks) is `cli.usage.reader_failed`: an empty answer is not
  evidence of a model reply.
- A non-zero exit, a time-out or a program that cannot start stays `cli.usage.reader_failed`.
- Output with a "Current week (all models):" line whose figure is unreadable stays `cli.usage.reader_failed`.
- A model reply with a line that starts with one of the usage labels counts as a broken report (`reader_failed`): the
  classification prefers the code that keeps today's behaviour when the evidence is mixed. A reply that only mentions a
  label inside a sentence is a suspected model reply (FR-004).
- Accepted risk: model prose with a line starting "Usage", or a model send that ends in a time-out or a non-zero exit,
  is still `reader_failed` and retried three times (MG-3773); the reader cannot tell these from a broken report.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The usage reader MUST start Claude Code with exactly the two arguments `-p` and `/usage` (after any prefix
  arguments of a planted stand-in), and never `--bare`. The read is Claude Code's local report, not a model send, so the
  model-send isolation flags of the send path do not apply to it.
- **FR-002**: The reader MUST keep refusing before start when any API-key variable is set (`cli.usage.api_key_set`), keep
  the MG-3774 argument check (which now refuses any argument after `/usage`, so the old `--setting-sources` form can
  never return) and the no-live-calls switch, and never open Claude Code's stored credentials or settings.
- **FR-003**: Every usage-log line MUST name the auth mode of the read: `subscription` when no API-key variable is set,
  `api_key_set` when one is set (also when the program was not found, so nothing was started).
- **FR-004**: Output with no "Current week (all models):" line MUST be classified as
  `cli.usage.reader_model_reply_suspected` when it holds at least one non-space character and no usage label line (a line that, after
  leading spaces, starts with "Current session" or "Current week", or whose first word is "usage" in any case, followed by the end of the line, a space, a tab or a colon), and as
  `cli.usage.reader_failed` otherwise. A report
  with the figures reads as before.
- **FR-005**: A `cli.usage.reader_model_reply_suspected` usage-log line MUST carry `possible_send: true`, and its masked
  text MUST be kept like other unreadable reports (MG-3773) so the person can inspect it.
- **FR-006**: The factory reader MUST NOT retry a `cli.usage.reader_model_reply_suspected` read; the run pauses with
  `factory.usage_unknown` and the plain note of the Clarifications (the usage command may have been sent to the model as
  a prompt, counted as a possible send, not tried again, nothing else sent), and nothing else is sent. Other
  `cli.usage.reader_failed` reads keep MG-3773's retries. The studio route never retries; with no reading its guard
  refuses the send (`cli.usage.unknown`).
- **FR-007**: The `--auto-usage` command-line help, `docs/cli/README.md` and the generated catalogues that describe the
  reader MUST show plain `claude -p /usage` and name the new code.
- **FR-008**: The reader's tests MUST use a planted fake Claude Code only (never the real program, never a live send),
  covering a week-only report, a session-and-week report, model prose, empty output, a non-zero exit and a set
  API-key variable (zero starts).

- **FR-009** (research, relayed by the lead 2026-12-22): a usage read MUST never count as a song cell or a send: no cell
  record, no attempt, no start-order entry. Each read is its own usage-log line with its time in UTC (`at_utc`,
  `YYYY-MM-DDTHH:MM:SSZ`) and the program's exit code (`exit_code`, null when it was not started or did not end normally).

### Key Entities

- **Usage-log line** (`mg.cli_usage_reading/1`): gains `auth_mode`, `at_utc` and `exit_code` on every line and
  `possible_send: true` on a suspected model reply; existing fields are unchanged.
- **Reader failure code**: `cli.usage.reader_model_reply_suspected` (new), beside `cli.usage.reader_failed` and
  `cli.usage.api_key_set`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every planted read the fake records exactly two arguments, `-p` and `/usage` (100% of reads).
- **SC-002**: A planted model reply starts the fake exactly once and leaves exactly one usage-log line, marked as a
  possible send.
- **SC-003**: A planted API-key variable leaves zero starts of the fake.
- **SC-004**: Planted week-only and session-and-week reports read ok; planted empty output and a non-zero exit fail with
  `cli.usage.reader_failed` and are retried three times in the factory.
- **SC-005**: No reader test opens a network connection or starts anything but the planted fake.
- **SC-006**: A planted one-cell factory run with two usage reads leaves one cell folder and one attempt; a planted
  interleave of two runs has 2 positions in `order.json` and 2 distinct `order` stamps; each read's usage-log line has
  `at_utc` and `exit_code` (0 after an answer, null after a time-out) (FR-009, US4).

## Assumptions

- The full code is `cli.usage.reader_model_reply_suspected` (the brief's `usage.reader_model_reply_suspected`, with the
  `cli.` prefix every reader code carries).
- The verified form `claude -p /usage` (Music, CLI 2.1.353) prints the report; this id does not re-verify it live (agents
  never run the real program).
- The send path's flags and the weekly-stop figure are out of scope (MG-3907 changes the guard and its labels).
- The studio route has no automatic retry today, so FR-006 concerns the factory reader; the studio route only classifies
  and logs.
