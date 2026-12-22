# Feature Specification: CLI sends run until the CLI account's weekly usage reaches 100% (MG-3907)

**Feature Branch**: `feat/cli-weekly-to-100`

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-3907. CLI sends run until the CLI account's weekly usage reaches 100% (owner amendment
2026-12-22). Owner, lead session: 'yes remove the 79% and make it a priority for musics next build'; via the PM,
decisions 338 and 341: 'i dont want the 79% safeguard anymore', 'it needs to run until 100%'. Change to passed features
MG-3588 (Claude Code CLI studio backend and its send guard) and MG-3656 (song factory batch runner). Replace the fixed 79%
weekly stop with a stop at 100% of the CLI account's weekly usage everywhere; keep the refusal code and every other guard
rule; planted readings 78, 79, 95 and 99 send, 100 stops; add a planted N-process parallel factory test."

## Background

The Claude Code CLI route (MG-3588, the studio backend; MG-3656 and its successors, the song factory) refuses every send
once the person's weekly usage reading is at or above a fixed 79%. The owner has removed that safeguard: CLI sends may run
until the CLI account itself has nothing left, which is a weekly reading of 100%. CLAUDE.md carries the amendment
(commit 17663a2244). This is a change to passed features, so it has its own id (cycle-time rule 8).

## Clarifications

### Session 2026-12-22

Autonomous run: each question was resolved with the recommended default (reversible lead decision under the standing
rule) and recorded here.

- Q: Is the new stop "at or above 100%" or "above 100%"? → A: At or above 100%. A reading of 100% means the account has
  nothing left, so the send is refused (the studio) or the run stops (the factory). Readings are limited to 0..100, so in
  practice only exactly 100 stops; any reading below 100 (including 99.9) sends.
- Q: Does the session stop (a studio session stopped by the weekly limit) still exist? → A: Yes, unchanged in shape: a
  100% reading stops the session's Claude Code sends; a new valid reading below 100% clears it. Only the threshold and its
  wording change.
- Q: Is the stop still fixed, or may the person set it? → A: Still fixed, now at 100%. The settings panel shows
  "100% (fixed)". Making it settable is out of scope.
- Q: Do historical spec folders and lab records that name 79% change? → A: No. Gated spec folders (MG-3588, MG-3656 and
  others) and dated lab records describe the rule at their own revision and are left as they are (never edit a gated
  feature's specs/ folder). Live readers (product text, the CLI reference, the proof-D how-to) are updated.
- Q: What does "song numbering stays unique per run" mean for the parallel test? → A: Within each run folder the cells are
  numbered 001..N once each, with no gap or repeat, and each cell's output belongs to that run's own brief; no two runs
  write into the same folder or file.
- Q: How does the parallel test show that nothing reached a network? → A: Every process runs the CLI route with the fake
  Claude program named by `--fake-claude`, with every API-key variable removed and no provider or endpoint configured;
  the test asserts each cell record's actual route is `cli` with the fake's version, and that each process's own fake
  record file (FAKE_CLAUDE_RECORD, one per process) exists and names that run's folder. The fake program makes no
  connection by construction.
- Q: When is N = 20 included, given "under about 60 seconds"? → A: The N = 20 case is part of the same test when the
  measured N = 5 case finishes in under 15 seconds on the development machine (so 20 runs project to under about 60
  seconds); the measurement and the decision are recorded in the plan. Otherwise only N = 5 runs and the plan says why.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The studio sends until the account is empty (Priority: P1)

A person uses the Claude Code CLI route in the studio. Their weekly usage reading is 85%. Before this change every send
was refused with `cli.usage.weekly_stop`; now the send goes ahead (after the usual consent and preview). Only a reading of
100% refuses.

**Why this priority**: It is the owner's direct instruction and Music's next build depends on it.

**Independent Test**: The Qt-free send guard is given planted readings and returns its decision; no program runs.

**Acceptance Scenarios**:

1. **Given** consent, no API-key variable and a fresh reading of 78%, 79%, 95% or 99% weekly (five-hour below the pause
   limit), **When** a send is decided, **Then** it is allowed.
2. **Given** a fresh reading of 100% weekly, **When** a send is decided, **Then** it is refused with
   `cli.usage.weekly_stop`, the message names the 100% stop, and the session is marked stopped.
3. **Given** a stopped session, **When** a new valid reading below 100% is given, **Then** the stop clears and the send
   is decided on the other rules.
4. **Given** a reading of 96% five-hour and 50% weekly with the default pause limit, **When** a send is decided,
   **Then** it is refused with `cli.usage.five_hour_pause` (unchanged).

---

### User Story 2 - The factory keeps running until 100% (Priority: P1)

Music runs a factory batch over the CLI route. The automatic usage reading after a song reports 90% weekly. Before, the
run stopped; now it keeps going and stops only when a reading reaches 100%.

**Why this priority**: The factory is Music's production path.

**Independent Test**: The factory run check and the factory CLI test plant usage readings (typed or from a fake usage
report) and run against the fake Claude program.

**Acceptance Scenarios**:

1. **Given** a planted weekly reading of 79% or 99%, **When** the factory runs, **Then** the next cell is sent.
2. **Given** a planted weekly reading of 100% (with or without a five-hour figure), **When** the factory runs, **Then**
   it stops before the next send with `cli.usage.weekly_stop` and the same exit code as before (5); sent cells are kept.
3. **Given** the factory help and the printed guard line, **When** read, **Then** they name the 100% weekly stop and do
   not name 79%.

---

### User Story 3 - Every place that tells the person the rule says 100% (Priority: P2)

The studio's CLI settings panel, the send preview, the consent wording of the studio route, the factory ask view, the CLI
reference (docs/cli/README.md) and the proof-D how-to all describe the weekly stop as 100%.

**Why this priority**: Wrong wording would mislead the person about when sends stop.

**Independent Test**: The Qt tests that read the panel, preview and route wording, plus a text search of live product
sources and docs.

**Acceptance Scenarios**:

1. **Given** the settings panel, **When** shown, **Then** the weekly stop row reads "100% (fixed)".
2. **Given** a send preview or the route's consent wording, **When** shown, **Then** it names the 100% weekly stop.
3. **Given** the live product sources and live docs, **When** searched for a 79% weekly stop, **Then** none is found.

---

### User Story 4 - Several factory runs at once do not interfere (Priority: P2)

Music starts several `factory run` processes at the same time, each with its own run folder, over the fake Claude
program. Every run completes its own cells, and no run's folder or output is shared with or damaged by another.

**Why this priority**: With the weekly stop lifted, Music will run more batches side by side; shared state between
processes would corrupt songs.

**Independent Test**: A planted test starts N separate processes (N = 5, and N = 20 when that costs under about 60
seconds) and checks every run folder afterwards.

**Acceptance Scenarios**:

1. **Given** N run folders and N pools with distinct briefs, **When** N `factory run` processes start at once over the
   fake Claude program, **Then** every process exits successfully and every run holds all of its cells, numbered 001..K
   once each.
2. **Given** the finished runs, **When** each cell's recorded output is compared with its own run's brief, **Then** every
   cell belongs to its own run (no output from another run), and every recorded file parses.
3. **Given** the test environment with every API-key variable removed and no provider configured, **When** the runs
   execute, **Then** each cell record shows the `cli` route with the fake's version and each process's own fake record
   file names that run, so no network connection is made.

### Edge Cases

- A reading of exactly 100% stops; 99.99% sends.
- A reading over 100% or below 0% stays invalid (`cli.usage.invalid`), unchanged.
- A report without a five-hour figure (weekly-only plans) still applies the weekly stop at 100%; the five-hour pause does
  not apply (unchanged from MG-3769).
- A stale reading (older than 600 seconds, or taken before the last send) is refused as before; the new stop does not
  change freshness.
- A stopped session with a stale reading stays stopped; the message names 100%.
- A shared-state bug found by the parallel test is fixed under this id and reported.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The weekly stop of the CLI send guard MUST be 100% of the CLI account's weekly usage: a fresh reading at or
  above 100% refuses with `cli.usage.weekly_stop` and stops the session; any valid reading below 100% passes this rule.
- **FR-002**: The factory run guard MUST use the same 100% weekly stop, with the code `cli.usage.weekly_stop` and its
  existing exit code (5).
- **FR-003**: Refusal and stop messages MUST name the 100% stop and the way to continue (a new reading below 100%).
- **FR-004**: The factory batch help text and its printed guard line, the studio CLI settings panel, the send preview,
  the studio route's consent wording and the factory ask view MUST name the weekly stop as 100%.
- **FR-005**: The live CLI reference (docs/cli/README.md) and the proof-D how-to MUST describe the 100% stop. Gated spec
  folders and dated historical records are not changed.
- **FR-006**: Unchanged and still tested: the five-hour pause (default 95%, settable 1..95), refusal when any API-key
  variable is set, auth-mode logging, the forbidden `--bare` flag, consent before the first call, refusal of bytes that
  differ from an approved cell, no silent fallback or switch, no automatic resend and usage-reading freshness.
- **FR-007**: Tests that asserted the 79% stop MUST be changed so that planted weekly readings of 78, 79, 95 and 99 send
  and 100 stops, in the core guard check, the factory run check, the factory automatic-usage CLI test, the studio route
  Qt test and the proof-D GUI test. No other assertion is loosened.
- **FR-008**: A new planted test `factory.parallel_processes` MUST start N separate `factory run` processes at once over
  the fake Claude program, each with its own run folder and pool, with N = 5 (and N = 20 when it costs under about 60
  seconds), and check that each completes its cells, no folder or output is shared or corrupted, cell numbering is unique
  per run, and no network is reached.
- **FR-009**: Any shared-state defect that the parallel test finds MUST be fixed under this id.
- **FR-010**: Tests use fakes and planted readings only; no test runs a real `claude` program or a provider.

### Key Entities

- **Usage reading**: five-hour and weekly percentages (0..100), the time read, the source and the sends seen.
- **Weekly stop**: the fixed threshold, now 100%, at or above which CLI sends are refused or a factory run stops.
- **Run folder**: one factory run's folder with its plan, cells (001..K) and records.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For planted weekly readings 78, 79, 95 and 99, 4 of 4 sends are allowed in the guard and the factory; for
  100, 1 of 1 is refused or stopped with `cli.usage.weekly_stop`.
- **SC-002**: 0 live product sources or live docs name a 79% weekly stop after the change.
- **SC-003**: In the parallel test, N of N runs complete with all their cells and 0 cells hold another run's output.
- **SC-004**: Every guard test that asserted an unchanged rule still passes with its assertion unchanged.

## Assumptions

- The CLI account's weekly usage is the "Current week (all models)" figure already read or typed today; no new source.
- Music's next build is cut from a gate that includes this change; this feature does not cut it.
- The parallel test can run inside the per-test time limit with N = 5; N = 20 is added only when cheap.
- Dependencies: MG-3588 and MG-3656 (passed), and the CLAUDE.md amendment 17663a2244.
