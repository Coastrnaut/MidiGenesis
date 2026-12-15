# Feature Specification: Claude Code CLI as an opt-in, announced studio backend

**Feature Branch**: `feat/proof-d-specs` (implementation: `feat/mg-3588-3592-proof-d`)

**Created**: 2026-12-14

**Status**: Draft

**Input**: Proof D, part 1. Codex steer 03fe6f938 (Studio section), d40c4f92a section 5 step 2 ("wire the announced CLI
route ... Integration still fences entry (`src/qt/provider_factory.cpp:230-232`)"), PM accept f5e409a19, and the owner
amendment of 2026-12-13 in CLAUDE.md (commit f227cccc1): "The studio may use Claude Code CLI headless mode as an opt-in
backend that is always announced." Every condition of that amendment is a requirement of this feature.

## What the code does today

- The Claude Code CLI provider (MG-1208) runs one single-turn request per send with research's isolation flags, records
  a cell record (CLI version, auth mode, binary hash, argv hash, isolation flags) and never retries.
- The auth preflight (MG-1209) refuses to start when an API-key variable is set and labels the auth mode.
- The provider factory refuses the CLI backend for every entry point except experiment lanes and tests
  (`factory.cli_entry`), so the studio cannot use it.
- There is no usage guard in the product: the 5-hour and weekly limits were watched by hand in the experiment lanes.

## Clarifications

### Session 2026-12-14

Answered with the recommended option (autonomous run; reversible lead defaults, recorded for the lead and Codex).

- Q: Where does the usage reading come from, given that a headless CLI run reports no 5-hour or weekly percentage? → A: The person enters both percentages (as Claude Code shows them) in the send preview; a reading is valid for at most 10 minutes and becomes invalid after any send; a later machine reader may fill the same source. No reading is ever inferred. (Confirmed by Codex ruling 9ede3ea1b, item 1.)
- Q: Is the call cap counted per project or across the whole studio? → A: Superseded by Codex ruling 9ede3ea1b item 2 (below): the 24 is a proof-run budget, not a product cap.
- Q: How long does consent last? → A: Per project, and only for the CLI version and model it named; a different CLI version or model asks again. Withdrawing consent is one action in the AI settings.
- Q: Where are call records and the raw reply kept? → A: The call record goes to the project's provider audit log (names and hashes only). The raw reply text is kept in the project so the verb can show it, is excluded from the portable archive by default, and is never written to the repository.
- Codex ruling 9ede3ea1b (relayed by the lead, 2026-12-14), item 1: self-reported readings are acceptable; both values are shown with their source and age, valid for at most 10 minutes, invalid after any send, checked again at launch; missing readings block the send.
- Codex ruling 9ede3ea1b, item 2: one durable 24-send proof budget across projects and restarts, split D 4, B 6, E 4, C 10; captured cases cost zero; a started send counts even if cancelled; no reset replenishes it. The 24 is a proof-run policy, not a product default: normal studio use keeps the percentage limits plus any lower call cap the person chooses (none by default).
- Codex ruling 9ede3ea1b, item 3: the 95% five-hour pause (configurable lower) and the 79% weekly stop are accepted by Codex; the 95% default is confirmed by the owner (owner decision 91, relayed by the PM: "yes approve all as recommended"): 95% is the default, configurable or set lower, with the 79% weekly stop.
- Q: What is the outbound size limit? → A: 400,000 bytes of user text (configurable lower, not higher); larger requests are refused before the preview with `cli.request_too_large`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Choose Claude Code as the studio's AI and see that it is in use (Priority: P1)

A person who has Claude Code installed and signed in chooses "Claude Code (subscription)" as the studio's AI. The studio
shows, wherever an AI action can start, that Claude Code is the connected AI. Nothing is sent until the person consents.

**Why this priority**: Without an announced, consented route no proof D verb can run.

**Independent Test**: With the fake claude program, choose the backend, check the announcement text, then try an AI
action before and after consent; count the program starts.

**Acceptance Scenarios**:

1. **Given** the studio with no AI chosen, **When** the person opens the AI choice, **Then** Claude Code is offered as an
   opt-in choice next to the existing API and local choices and is never selected by default.
2. **Given** Claude Code chosen and no consent recorded, **When** an AI action is started, **Then** the consent dialog
   names Claude Code, the subscription, what is sent and the usage guard, and nothing is started until the person accepts.
3. **Given** Claude Code chosen and consented, **When** any AI action view is open, **Then** the status line reads
   "Claude Code (subscription)" with the CLI version.
4. **Given** Claude Code is not installed or not signed in, **When** the person chooses it, **Then** the studio shows
   "No AI connected. Connect Claude Code or choose local generation using recognized settings." and nothing is sent.

---

### User Story 2 - Every send is previewed and guarded (Priority: P1)

Before each send the person sees the exact outbound text, the current 5-hour and weekly usage with their source and age,
the calls left (under the person's own cap if one is set, and under the proof's share in a proof run) and the model. The send happens only when the person presses Send.

**Why this priority**: The amendment requires the outbound content and usage before each send, and the guard is the
spend-safety rule of the subscription.

**Independent Test**: With a scripted usage source and the fake claude, drive sends at usage values below, at and above
each limit, and with unknown usage; check the refusal code and that the fake was not started.

**Acceptance Scenarios**:

1. **Given** usage 40% (5-hour) and 30% (week), **When** a send is prepared, **Then** the preview shows the outbound text
   byte for byte, both usage values with their source and age, the calls left and the model, and Send is enabled.
2. **Given** 5-hour usage at or above the configured pause limit (default 95%, confirmed in owner decision 91; or a lower
   configured value), **When** Send
   is pressed, **Then** the send is paused with `cli.usage.five_hour_pause`, nothing is started, and the preview names the
   limit and the reading.
3. **Given** weekly usage at or above 79%, **When** Send is pressed, **Then** the route stops with
   `cli.usage.weekly_stop`, nothing is started, and every later send in the session is refused with the same code until
   a new reading below the limit is entered.
4. **Given** no usage reading, a reading older than 10 minutes, or a reading taken before the last send started,
   **When** Send is pressed, or when the program is about to be launched, **Then** `cli.usage.unknown`, nothing is
   started.
5. **Given** the person has set their own call cap and it is reached, **When** Send is pressed, **Then** `cli.calls.cap`,
   nothing is started.
6. **Given** a proof run (D, B, E or C) whose share of the 24-send proof budget is spent, or whose budget record cannot
   be read, **When** Send is pressed, **Then** `cli.proof.budget_spent` or `cli.proof.budget_unknown`, nothing is
   started; restarting the studio or opening another project does not restore any send.

---

### User Story 3 - The route stays safe and traceable (Priority: P1)

The route refuses unsafe environments and records each call so a reviewer can tell exactly what ran.

**Why this priority**: These are the amendment's mandatory conditions.

**Independent Test**: Run the preflight with planted environment variables and with the fake claude; read the per-call
records.

**Acceptance Scenarios**:

1. **Given** any API-key variable set in the studio's environment, **When** a send is attempted, **Then** it is refused
   with `cli.api_key_source` before the program starts, and the log names the variable (name only, never the value) and
   the auth mode.
2. **Given** a completed send, **When** the call record is read, **Then** it holds the CLI version, the full flag list,
   the auth mode, the model, the usage readings before the send, the outbound text hash, the reply hash, the call number
   and the project id, and no credential, token or key value.
3. **Given** any command line built by the route, **When** it is inspected, **Then** it contains research's isolation
   flags and never `--bare`.
4. **Given** a failed, cancelled or refused send, **When** the person looks at the result, **Then** the failure is shown,
   no other provider, API key or offline generator is used in its place, and nothing is resent.

---

### Edge Cases

- The person switches the AI to the API or local while a CLI preview is open: the preview is closed and nothing is sent;
  the switch is the person's own choice and is announced as such.
- The CLI program disappears between preview and Send: `cli.start_failed`, nothing resent, the call counter does not
  move (no program started), and the preview says so.
- The program starts and then fails or is cancelled: the attempt counts against the person's cap and, in a proof run,
  the proof budget (every attempt counts, Codex d40c4f92a section 5 and ruling 9ede3ea1b) and is recorded.
- The studio crashes after the program started: the proof budget row was written before the start, so the send still
  counts.
- Captured cases run on the fake program are never proof sends and never touch the proof budget.
- A reading of exactly 79.0% weekly stops; 78.9% does not. A reading of exactly the 5-hour limit pauses.
- An outbound text larger than the route's limit is refused before the preview (`cli.request_too_large`).
- A reply that is not a single text answer (tool calls, more than one turn) is refused as the existing
  `cli.unsupported_request`/stream-parse failures; nothing is applied.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The provider factory MUST accept the Claude Code CLI backend for a new studio entry point (name
  `studio_claude_cli`) in addition to experiment lanes and tests, and MUST keep refusing it for every other entry point
  (`factory.cli_entry`).
- **FR-002**: The CLI backend MUST be opt-in: never the default AI, never chosen automatically (including by detecting an
  installed `claude` program), and shown as "Claude Code (subscription)" wherever the connected AI is announced.
- **FR-003**: The route MUST obtain the person's consent before the first call of a project; consent is recorded with the
  time, the CLI version and the wording shown, and withdrawn consent refuses every later send (`consent.required`).
- **FR-004**: Before each send the route MUST show the exact outbound text (system and user text, byte for byte), the
  model, the latest 5-hour and weekly usage readings with their source and age, and the calls left (the person's cap if
  set; the proof share in a proof run), and MUST send only on the person's explicit Send.
- **FR-005**: The usage guard MUST pause a send when the 5-hour reading is at or above the configured pause limit
  (default 95%, confirmed in owner decision 91; a lower value may be configured, a higher one is refused at configuration
  with `cli.settings.pause_limit`), MUST stop the route when the weekly reading is at or above 79%, and MUST refuse when
  either reading is missing, older than 10 minutes or taken before the last send started; the readings MUST be checked
  at Send and again immediately before the program is launched. Codes:
  `cli.usage.five_hour_pause`, `cli.usage.weekly_stop`, `cli.usage.unknown`.
- **FR-006**: The route MUST refuse to start when any API-key variable is set (the existing MG-1209 preflight,
  `cli.api_key_source`) and MUST log the auth mode for every attempt, naming variables only by name.
- **FR-007**: The route MUST never read, copy, hash or log Claude Code's stored credentials or any other secret; the child
  environment, logs and records hold variable names only.
- **FR-008**: Every command line MUST carry research's isolation flags and MUST never include `--bare`; a guard MUST
  refuse a built command line that contains `--bare` (`cli.flag_forbidden`).
- **FR-009**: Each call MUST write one call record: CLI version, flag list, auth mode, model, effort, usage readings
  before the send, outbound text hash, reply hash, call number, project id, run end and failure code.
- **FR-010**: Requests on this route MUST be a single user turn with no tools and no output schema; MCP tools are never
  attached (the existing `cli.unsupported_request` refusal).
- **FR-011**: The route MUST never fall back or switch silently: a failed, cancelled or refused send leaves the result
  failed; no API, other provider or offline generator runs in its place; nothing is resent automatically.
- **FR-012**: Normal studio use MUST have no default call cap: the percentage limits of FR-005 apply, plus an optional
  call cap the person chooses (refused `cli.calls.cap` when reached; the person may change or reset their own cap, and
  the change is logged). Every started attempt counts, whatever its outcome; refusals before the program starts do not.
- **FR-018**: A proof run (chosen in the AI settings: none by default, or D, B, E, C) MUST draw on one durable 24-send
  proof budget shared across projects and restarts, split D 4, B 6, E 4, C 10. The budget is an append-only record in the
  studio's per-user data folder: a row (proof, project id, time, call number) is written before the program starts, so
  every started send counts even if cancelled, failed or followed by a crash. No action resets, edits or replenishes it.
  A spent share refuses `cli.proof.budget_spent`; a missing or unreadable record in a proof run refuses
  `cli.proof.budget_unknown`. Sends on the fake program (captured cases) never write to the budget.
- **FR-013**: The API and offline paths MUST be unchanged: their entry points, requests and records are byte-identical
  to before for the existing tests.
- **FR-014**: Usage readings MUST come from a usage source that the person or a supported reader fills (first source:
  the person enters both percentages in the send preview); the studio MUST show where each reading came from (`entered`
  or the reader's name) and MUST never infer a reading.
- **FR-015**: Consent MUST be per project and name the CLI version and model; a different version or model MUST ask
  again.
- **FR-016**: Call records MUST go to the project's provider audit log (names and hashes only); the raw reply text MUST be
  kept in the project, excluded from the portable archive by default, and never written to the repository.
- **FR-017**: User text larger than 400,000 bytes (or a lower configured limit) MUST be refused before the preview
  (`cli.request_too_large`).

### Key Entities

- **CLI route settings**: chosen backend, pinned model, effort, pause limit, optional personal call cap, proof run
  (none, D, B, E, C), consent record.
- **Usage reading**: 5-hour percent, weekly percent, read time, source; invalid after 10 minutes or after any send start.
- **Send preview**: outbound text, model, readings with source and age, calls left, Send/Cancel.
- **Call record**: the FR-009 fields; one per started attempt, saved with the project.
- **Personal call counter**: studio-wide count of started sends against the person's optional cap.
- **Proof budget**: append-only, per user, 24 sends split D 4, B 6, E 4, C 10; never reset.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 program starts before consent, before Send, with an API-key variable set, at a guard limit, with unknown
  usage, at the personal call cap or with a spent or unreadable proof budget, across the feature's refusal tests.
- **SC-002**: 100% of started attempts have a call record with all FR-009 fields and no secret value.
- **SC-003**: 0 command lines with `--bare`; 100% carry the isolation flags.
- **SC-004**: The existing API, local and offline provider tests pass unchanged (0 changed goldens): at least
  `core.provider_routing`, `core.offline_fallback`, `core.consent_policy_table`, `core.claude_connect`,
  `core.connection_status` and the existing Claude Code CLI provider tests.
- **SC-005**: A person can see the outbound text and both usage readings before every send (checked on 100% of sends in
  the proof D captured cases).

## Assumptions

- Claude Code is installed and signed in by the person; MidiGenesis never signs in for them.
- The CLI reports no 5-hour or weekly percentage to a headless run (see Clarifications).
- Proof work (D, B, E, C) shares one 24-send budget enforced by the proof budget record (FR-018); this is a proof-run
  policy, not a product default.
- Tests use the existing fake claude program; no real call is made by any test.
