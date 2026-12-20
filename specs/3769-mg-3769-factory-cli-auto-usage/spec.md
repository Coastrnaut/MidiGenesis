# Feature Specification: Factory CLI runner: automatic usage reader for run, rerun and interleave (MG-3769)

**Feature Branch**: `feat/mg-3769-factory-cli-auto-usage`

**Created**: 2026-12-19

**Status**: Draft

**Input**: User description: "MG-3769: the midigenesis_ws factory runner (run, rerun, interleave) gains an opt-in
--auto-usage flag that takes before- and after-send usage readings with MG-3662's reader, so a run continues while
readings are fresh and under the limits instead of pausing after every send for a typed `factory usage` reading."

**Predecessors**: MG-3662 (the automatic usage reader: report arguments, parser, usage-log line; passed) and MG-3768
(allocated: disables Claude Code's built-in plugins on headless send calls). MG-3768 touches the send call's arguments
only; this feature adds no send argument and reuses the reader's fixed report arguments, so the two are disjoint
(divergence note: whichever lands second merges main and re-runs its targeted tests).

**Background**: today a factory run on the Claude Code route needs a typed reading (`factory usage --run DIR
--five-hour P --weekly P`) before every send, and because a typed reading is never valid after a send (it cannot settle
the budget receipt), the run pauses after each send (`factory.usage_unsettled`). Music's Factory-200 would need about
200 manual reading cycles overnight (lead note, decision 311). The studio already reads usage automatically from Claude
Code's own usage report (MG-3662, owner decision 218); this feature offers the same reader to the command-line runner,
opt-in.

## Clarifications

### Session 2026-12-19

Autonomous run: each answer is a reversible lead default under CLAUDE.md (resolve clarify questions with documented
defaults), reported in the agent's summary.

- Q: Should one report reading serve several sends (for example the after-send reading of one cell as the before-send
  reading of the next)? → A: No. Every before-send gate and every after-send settlement runs the usage report anew
  (two report runs per cell); a before-send reading must be taken after every send started before it (the existing
  per-send sequence rule), so reuse would only save time by loosening the guard.
- Q: Which usage_source does a cell record carry for a reader reading: "reader" or the reader's report name
  "claude /usage"? → A: "reader" (AC-1 and the lead's brief); the usage-log line keeps MG-3662's source name
  "claude /usage".
- Q: How do tests plant a usage report without the real Claude Code? → A: through the fake Claude Code program only:
  when the runner is given the fake (`--fake-claude`), the host passes the planted-report settings
  (FAKE_CLAUDE_USAGE_FIXTURE, FAKE_CLAUDE_USAGE_EXIT) to it as test settings; the real program never receives them.

### Scope addition 2026-12-19 (lead decision under owner decision 322)

The owner's plan has no five-hour window: its usage report shows only weekly figures ("Current week (all models)" and a
per-model weekly line). MG-3662's parser refused a report without a "Current session" line, so `--auto-usage` would
pause forever. FR-013 and AC-6 below make a weekly-only report a valid reading; the ledger acceptance is amended to match.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An unattended run reads its own usage (Priority: P1)

The person approves a factory plan once and starts `midigenesis_ws factory run ... --auto-usage`. Before each send the
runner asks Claude Code's usage report for the two figures (five-hour and weekly percent); after each send it asks again
to settle that cell's budget receipt. While the readings are valid and under the limits the run keeps going with no typed
reading.

**Why this priority**: this is the whole value: a 200-song run no longer needs a person at the keyboard every song.

**Independent Test**: plan a 3-cell run on the fake Claude Code program, consent, plant a usage report of 10% / 20%, run
with `--auto-usage` and no typed reading: all 3 cells are sent and each record shows usage_source `reader` with a
before and an after reading.

**Acceptance Scenarios**:

1. **Given** a consented 3-cell plan and a planted usage report below both limits, **When** the person runs
   `factory run --auto-usage`, **Then** all 3 cells are sent, the run ends done (exit 0), and every attempt record's
   budget has usage_source `reader`, a usage_before, a usage_after and settled true (AC-1).
2. **Given** the same run folder, **When** one cell is rerun with `factory rerun --cell N --auto-usage`, **Then** the
   rerun is gated and settled by the reader the same way.
3. **Given** an interleave plan, **When** the person runs `factory interleave ... --auto-usage`, **Then** every position
   is gated and settled by the reader the same way.

---

### User Story 2 - The limits still hold (Priority: P1)

**Why this priority**: the owner's usage guard (weekly 79% stop, five-hour pause) must not loosen because readings are
automatic.

**Independent Test**: plant a report with weekly 79% (then one with five-hour at the arm's pause limit) and run with
`--auto-usage`.

**Acceptance Scenarios**:

1. **Given** a run in which one cell was already sent under the limits and the planted report now shows weekly usage
   at 79%, **When** the run reaches its next send, **Then** the run stops with `cli.usage.weekly_stop` (exit 5) and
   that send does not start; the earlier cell's record is unchanged (AC-2).
2. **Given** a planted report with five-hour usage at or above the arm's pause limit, **When** the run reaches its next
   send, **Then** the run pauses with `cli.usage.five_hour_pause` (exit 4) and nothing is sent (AC-2).

---

### User Story 2b - A plan with only weekly figures (Priority: P1)

**Why this priority**: the owner's own plan reports no five-hour figure (owner decision 322).

**Independent Test**: plant weekly-only reports (30%, then 79%), a report without the all-models weekly line and a
report with a malformed session line.

**Acceptance Scenarios**:

1. **Given** a report with "Current week (all models): 30%" and no "Current session" line, **When** a 3-cell run with
   `--auto-usage` starts, **Then** all 3 cells are sent and each reading is recorded with five_hour_percent null and
   five_hour_reported false (AC-6).
2. **Given** a weekly-only report at 79%, **When** the run reaches a send, **Then** it stops with
   `cli.usage.weekly_stop` and nothing is sent (AC-6).
3. **Given** a report without the all-models weekly figure, or with a "Current session" line whose figure cannot be read,
   **When** the run reaches a send, **Then** it pauses with `factory.usage_unknown` and nothing is sent (AC-6).

---

### User Story 3 - A failed reading never guesses (Priority: P1)

**Why this priority**: a run that cannot read usage must not send on an estimate.

**Independent Test**: make the fake usage report exit non-zero, then print an unparsable report, then set an API-key
variable.

**Acceptance Scenarios**:

1. **Given** the usage report fails (non-zero exit, no answer in time or no start), **When** the run reaches a send,
   **Then** the run pauses with `factory.usage_unknown` (exit 4), no attempt folder is created and nothing is estimated
   (AC-3).
2. **Given** the usage report prints text without the two figures, **When** the run reaches a send, **Then** the same
   pause happens (AC-3).
3. **Given** an API-key variable is set in the runner's environment, **When** a reading is due, **Then** the reader
   starts nothing, logs `cli.usage.api_key_set` and the run pauses with `factory.usage_unknown`.
4. **Given** a send was made but the after-send reading fails, **When** that cell ends, **Then** its budget is recorded
   unsettled and the run pauses with `factory.usage_unsettled`, as it does today.

---

### User Story 4 - Nothing changes without the flag, and no credentials are touched (Priority: P1)

**Why this priority**: AC-4 and AC-5; the owner's hard rule on Claude Code's stored credentials.

**Independent Test**: run the existing typed-reading flow without the flag while a usage report is planted; run the
reader under a fake home folder holding a planted credentials canary.

**Acceptance Scenarios**:

1. **Given** no `--auto-usage`, **When** a run starts with no typed reading, **Then** it pauses with
   `factory.usage_unknown` exactly as today even though a usage report would answer, no reader is started and no usage
   log is written (AC-4).
2. **Given** a fake home folder (HOME and USERPROFILE) holding `.claude/.credentials.json` with a canary text, **When**
   a run with `--auto-usage` reads usage and sends, **Then** the canary text appears in no output, usage-log line or
   record, and the canary file's contents and modification time are unchanged (AC-5).
3. **Given** the Qt-free `midigenesis factory run --auto-usage`, **Then** it refuses with
   `factory.route_unavailable` (exit 7) naming midigenesis_ws, and sends nothing.

### Edge Cases

- A `--detach` run with `--auto-usage`: the detached runner gets the same arguments, so it reads usage itself.
- `midigenesis_ws factory plan` or `--dry-run` with `--auto-usage`: accepted and has no effect (nothing is sent, nothing
  is read). The Qt-free `midigenesis` refuses the flag on every factory command (FR-010).
- `--auto-usage` on the mock route: the mock route has no usage guard, so the reader is never asked.
- Several workers (`--jobs` above 1): readings are taken one at a time; each send still needs a reading taken after
  every send started before it (the existing per-send sequence rule).
- A usage-log line that cannot be written: the reading counts as failed (the run pauses), as in MG-3662.
- The reader is slower than the reading-age limit: a reading older than 10 minutes is stale and the run pauses
  (`factory.usage_stale`), unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `midigenesis_ws factory run`, `rerun` and `interleave` MUST accept an opt-in flag `--auto-usage`. With it,
  the runner takes a usage reading from Claude Code's own usage report before every send on the Claude Code route and
  after every send to settle that cell's budget receipt.
- **FR-002**: Without `--auto-usage` the runner MUST behave byte-identically to before this feature: the typed
  `factory usage` reading is the only usage source, no usage report is started and no usage log is written (AC-4).
- **FR-003**: The usage guard MUST be unchanged: a reading with weekly usage at or above 79% stops the run
  (`cli.usage.weekly_stop`) before the next send; a reading with five-hour usage at or above the arm's pause limit
  pauses it (`cli.usage.five_hour_pause`); a reading older than 10 minutes or taken before the last started send is
  stale (`factory.usage_stale`). Consent checks, outbound byte checks, no automatic resend and no silent fallback or
  route switch are unchanged.
- **FR-004**: A reader failure of any kind (the program does not start, does not answer within the reader's time limit,
  exits non-zero, prints a report without both figures or with a figure outside 0..100, or the usage log cannot be
  written) MUST pause the run with `factory.usage_unknown` before the send and send nothing; no figure is estimated or
  carried over from an earlier reading.
- **FR-005**: The reader MUST start Claude Code only with MG-3662's fixed usage-report arguments (`-p /usage` and the
  route's isolation flags, never `--bare`), with the same isolated child environment the factory route uses for sends
  (the allow-listed variables, the isolation variables and the route's test settings, never a credential variable), and
  with closed standard input; it MUST refuse to start (`cli.usage.api_key_set`) when an API-key variable is set.
- **FR-006 (credentials, hard rule)**: The reader MUST obtain usage only from the usage report's standard output. It
  MUST NOT open, read, copy, hash or log Claude Code's stored credentials or token files (for example
  `~/.claude/.credentials.json`), Claude Code's settings files, or any file under `~/.claude` or `%APPDATA%`; the only
  files this feature writes are the usage log in the run's own folder and the run records.
- **FR-007**: Each attempt record of a send gated by the reader MUST carry usage_source `reader`, the before-send
  reading (five-hour percent, weekly percent, time read) as usage_before and the after-send reading as usage_after with
  settled true; source_documented is false, since Claude Code's usage report text is not a documented interface (owner
  decision 218).
- **FR-008**: Each reader attempt MUST append one usage-log line (MG-3662's `mg.cli_usage_reading/1`: time, ok, the two
  figures or the failure code and reason, and the API-key variable names only) to `usage-log.jsonl` in the run folder
  (for interleave, the `--out` folder). The report text itself is never kept.
- **FR-009**: Readings MUST be taken one at a time when several workers run, and each before-send gate and each
  after-send settlement MUST run the usage report anew (no reading is reused for another gate or settlement).
- **FR-010**: The Qt-free `midigenesis factory` (mock route only) MUST refuse `--auto-usage` on every factory command
  (run, rerun, interleave, plan) with `factory.route_unavailable` (exit 7) naming midigenesis_ws, and send nothing.
- **FR-011**: `--detach` MUST pass `--auto-usage` on to the detached runner unchanged.
- **FR-012**: The factory command's usage text and `docs/cli/README.md` MUST document the flag.
- **FR-013 (owner decision 322)**: A usage report with a readable "Current week (all models)" figure and no
  "Current session" line at all MUST be a valid reading without a five-hour figure: it is recorded as
  five_hour_percent null with five_hour_reported false (in the attempt record's usage_before and usage_after and in the
  usage-log line), the five-hour pause does not apply to it, and the 79% weekly stop still gates every send. A missing or
  unreadable weekly figure, or a "Current session" line that is present but unreadable or outside 0..100, still fails
  (FR-004). Readings from reports that do have a session line are unchanged, in the factory and in the studio route.

### Key Entities

- **Usage reading**: five-hour percent, weekly percent, the time read and its source (`reader` here); taken from the
  usage report's two lines.
- **Usage-log line**: one per reader attempt, in the run folder; figures or a failure code, never the report text.
- **Attempt record budget**: usage_before, usage_after, settled, usage_source, source_documented.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A 3-cell planted run with `--auto-usage` sends 3 of 3 cells with 0 typed readings, and 3 of 3 records
  carry usage_source `reader` with a before and an after reading (AC-1).
- **SC-002**: A planted weekly 79% reading starts 0 sends and the run stops with `cli.usage.weekly_stop`; a planted
  five-hour reading at the pause limit starts 0 sends and the run pauses with `cli.usage.five_hour_pause` (AC-2).
- **SC-003**: A failing, an unparsable and an API-key-refused reading each start 0 sends and pause with
  `factory.usage_unknown` (AC-3).
- **SC-004**: Without the flag, the existing typed-reading tests pass unchanged and a planted report is never read
  (0 usage-log lines) (AC-4).
- **SC-006**: A weekly-only planted report lets a 3-cell run send 3 of 3 cells with 3 of 3 records showing the
  five-hour figure as not reported; weekly-only at 79% starts 0 sends (weekly stop); a report without the weekly figure
  and one with a malformed session line each start 0 sends (`factory.usage_unknown`) (AC-6).
- **SC-005**: Under a fake home folder with a credentials canary, the canary text occurs 0 times in all output, usage-log
  lines and records, and the canary file is unchanged (AC-5).

## Assumptions

- Claude Code's usage report prints "Current session: N%" and "Current week (all models): N%" (MG-3662's parser). Its
  "Current session" figure is the five-hour figure.
- The reader's time limit is MG-3662's 90 seconds.
- The fake Claude Code program already prints a planted usage report when asked `-p /usage` (MG-3662 test seam); this
  feature lets the factory host pass its planted-report settings through to the fake only (never to the real program).
- Tests use the fake program only; no real Claude Code, no network and no provider spend.
- The usage-log file in the run folder holds no secret: figures, codes and variable names only.
