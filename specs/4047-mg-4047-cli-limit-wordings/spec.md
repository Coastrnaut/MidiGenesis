# Feature Specification: A factory run stops at every usage limit that Claude Code names today (MG-4047)

**Feature Branch**: `feat/mg-4047-cli-limit-wordings`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Lead, 2026-12-22: "Fault: usageLimitText knows only "usage limit", "hit your limit" and "limit reached". Then the ending becomes cli.error_result, the cell is recorded as failed and the run takes the next one: an unattended run can burn through all its cells. Wanted: 1. First source: a rate_limit_event with status "rejected" in the reply. Second source: the wordings, each with a fixture taken from the page; look them up, do not guess. 2. A session limit pauses until the reset time given; weekly and credit limits stop; a model limit stops the arms of that model. The receipt names which one. 3. Only the error result of the CLI counts; the same words inside a song or an ordinary answer do not. 4. The refused cell stays open as the same cell; nothing is resent by itself."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An unattended run ends at the first usage limit (Priority: P1)

A person starts a factory run on the subscription and goes away. The login reaches a limit. Claude Code ends the reply with
its own error, for example "You've hit your session limit · resets 3:45pm". The run ends at that cell. No further cell is started.

**Why this priority**: today such an ending counts as an ordinary failure, so the run takes the next cell, and the next, until none is left.

**Independent Test**: a planted run of four cells whose second reply is a limit: two sends, no third.

**Acceptance Scenarios**:

1. **Given** a reply that ends with an error result holding any usage limit wording of the error page, **When** the factory reads it, **Then** the cell is `refused` and no further cell starts.
2. **Given** a reply that ends with an error result and holds a rejected rate-limit event, **When** its error words name no known limit, **Then** the cell is still `refused` by a limit and no further cell starts.
3. **Given** the rule of before this feature (three wordings), **When** the same planted run is made, **Then** the third cell starts; this is the planted fault that the tests must catch.
4. **Given** the error "Server is temporarily limiting requests (not your usage limit)" or "Request rejected (429)", **When** the factory reads it, **Then** the run pauses and says that the login's own limit was not reached.

---

### User Story 2 - The run does what fits the limit, and says which one it was (Priority: P1)

The person comes back and reads what happened: which limit, when it resets, and what to do. A limit that ends soon pauses the
run; one that lasts, or that needs money, stops it; one that is for a single model does not end the work of other models.

**Why this priority**: without the name of the limit a person cannot know whether to wait, to pay, or to go on with another model.

**Independent Test**: one planted run per kind of limit; compare the run's state, its code and the attempt's record.

**Acceptance Scenarios**:

1. **Given** a session limit, **When** the cell is recorded, **Then** the run is `paused`, and its code and the record name the session limit and the reset time as it was given.
2. **Given** a session limit whose reset time was given in seconds, **When** the run or a rerun is started before that time, **Then** nothing is sent and the run is `paused`; **When** it is started after that time, **Then** the cells that were not sent go on.
3. **Given** a weekly limit, or a spend or credit limit, **When** the cell is recorded, **Then** the run is `stopped` and names that limit.
4. **Given** an interleave with arms of two models and a limit of one of them, **When** the limit is met, **Then** no further cell of that model starts, every cell of the other model is sent, and the interleave ends as `stopped` with the name of the model.
5. **Given** a limit with a name that is not known, **When** it is met, **Then** the run is `stopped`.

---

### User Story 3 - Words in a song are no limit (Priority: P1)

A song or an ordinary answer may contain words such as "usage limit". This never ends a run.

**Why this priority**: a false stop loses a night of work, and a good song would be recorded as refused.

**Independent Test**: planted replies whose model text holds each wording, once with a good ending and once with another error.

**Acceptance Scenarios**:

1. **Given** a finished song that contains a limit wording, **When** the factory reads it, **Then** the cell is `replied`.
2. **Given** an error result of another kind after a model text that contains a limit wording, **When** the factory reads it, **Then** the cell is `failed` as before, not refused by a limit.

---

### User Story 4 - The refused cell stays open (Priority: P2)

The cell that met the limit has no song yet. It stays the same cell and waits for a person; the run does not pretend to be finished.

**Why this priority**: no song may be lost silently, and no send may happen without a decision.

**Independent Test**: start the planted run again, then rerun the refused cell.

**Acceptance Scenarios**:

1. **Given** a run with a cell refused by a limit, **When** the run is started again, **Then** only cells that were never sent are sent, and the run does not end as `done`.
2. **Given** the same run, **When** the person reruns that cell, **Then** the same request is sent as the next attempt of the same cell, and the run can end as `done`.

---

### User Story 5 - A new error never fails a whole plan (Priority: P1)

The login ends during the night, the servers have no room, or a new version of Claude Code words an error in a way that nobody
foresaw. The run does not mark one cell after the other as failed.

**Why this priority**: it is the same fault as in Story 1, with other words; the next new wording would bring it back.

**Independent Test**: planted runs with an ended login, an overload, and an unknown error once, twice in a row, and with a good cell between.

**Acceptance Scenarios**:

1. **Given** an error result that says that the login has ended or is refused, **When** it is read, **Then** the cell is `refused`, the run is `stopped` with a code of its own, and no further cell starts.
2. **Given** an error result that says that the servers are overloaded, **When** it is read, **Then** the cell is `refused` and the run is `paused` with a code of its own.
3. **Given** an error that no rule knows, **When** it happens once, **Then** the cell is `failed` and the run goes on as before.
4. **Given** the same unknown error in the next cell too, **When** it is read, **Then** the run is `stopped` and says so; in an interleave this also counts from one run to the next.

### Edge Cases

- The same unknown error with another request id or time in its words is still the same error.
- With several cells at a time, "the next cell" is the next one that ends.
- The message of a spend limit may also name the session limit that ran out first ("· your session limit resets 3:45pm"): it is a spend limit.
- The event and the words name different limits: the event decides the kind; the words may still give the reset text.
- A rejected event in a reply that ended well: the song counts; the limit is found by the reading before the next send (MG-3929).
- A rejected event with a type that cannot be read: the words decide; when they name none either, the run stops as for an unknown limit.
- The reset time in the words has no time zone: it is kept as written and never turned into a clock time.
- A session reset time that lies more than six hours after the attempt: it cannot be right and holds nothing.
- "Context limit reached" and the output token maximum are limits of one request, not of the login, also when the reply holds a rejected event.
- Several cells run at the same time: those already sent finish and are recorded; a stop outranks a pause.
- The older wording "usage limit reached|<seconds>" keeps its code and its stop.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A reply that ends with Claude Code's own error result MUST be read for a usage limit from two sources, in this order: a rejected rate-limit event of the reply, then the words of the error result. The event is read by the one shared reader of MG-3929; no second reader is written.
- **FR-002**: The words MUST cover every usage limit wording of the Claude Code error page as read on 2026-12-22. Each wording has a fixture taken from the page. A wording of the form "hit your … limit" with an unlisted name MUST count as an unknown limit.
- **FR-003**: Only Claude Code's own error result counts. A text of the model, also one repeated in the result, MUST never be read as a limit.
- **FR-004**: The limits have five kinds: `session`, `weekly`, `credit` (spend limits, budgets, usage credits, credit balance, usage paused for the organization), `model` (one model family) and `unknown`.
- **FR-005**: A cell ended by a limit MUST be `refused`, and the run MUST start no further cell: a session limit pauses the run; weekly, credit, model and unknown limits stop it.
- **FR-006**: The run's code and message MUST name the kind of limit. The attempt's record MUST hold the kind, the source, the known words that matched, the model family, the reset time as written, and the reset time in seconds only when Claude Code gave it so.
- **FR-007**: A session limit with a reset time in seconds MUST hold every later start and rerun of the run folder, and every run of the same interleave, until that time; a run that was approved again for another login is not held (MG-3911 FR-010). A time more than six hours after the attempt's end MUST hold nothing.
- **FR-008**: In an interleave, a model limit MUST stop only the arms of that model family. The other arms go on in their order. The interleave ends as `stopped` and gives the number of positions that were not sent.
- **FR-009**: A refused cell MUST stay open: a later start sends only cells that were never sent, only a rerun sends the refused cell again, and a run or an interleave with a refused cell MUST NOT end as `done`.
- **FR-010**: Nothing is resent, retried or switched to another provider or login by this feature, and no request text changes.
- **FR-011**: A server throttle that says it is not the usage limit, and a rejected request (429), MUST pause the run with the rate limit code and MUST NOT be recorded as a usage limit.
- **FR-012**: Records of cells that ended with neither a limit nor an unknown error MUST keep their fields and values. The old wordings MUST keep the code `cli.usage_limit` when they name no kind.
- **FR-013**: The record MUST hold no reply text, no request text and no account data because of this feature: only the kind, the source, the known words, the model family, the reset time and the hash of FR-016.
- **FR-014**: The command reference MUST describe the kinds, the codes, what the run does, and how a refused cell is sent again.
- **FR-015**: An ended or refused login MUST stop the run, and overloaded servers MUST pause it, each with a code of its own; the cell is `refused` and stays open as in FR-009. The words are taken from the same page, each with a fixture.
- **FR-016**: An error result that no rule knows MUST keep its code and state. When two cells in a row end with the same unknown error, the run MUST stop. Two errors are the same when their words, separated by blanks and compared without case, are equal after every word that holds a digit is left out. The record keeps only a hash of these words.
- **FR-017**: Whether a refusal stops the run as a spend, credit, login or usage limit MUST be decided by its kind and code, never by searching the program's own messages. Rate limits and overloads MUST be decided before that rule and pause the run. A word search MUST be kept only for failures without a kind of their own meaning (an invalid request or a server error of another provider, whose text may name a credit balance or a spend limit), and it MUST NOT include the word "login". Found 2026-12-22 by the lead: the throttle message "the login's own limit was not reached" made a temporary server limit stop the run with factory.spend_refusal, exit 5, instead of pausing it with factory.rate_limited, exit 4.
- **FR-018**: The real shape of a weekly limit (lead 2026-12-22, Music's login at 17:19): a first reply with text, an
  ordinary continuation line, a rate_limit_event with status rejected and rateLimitType seven_day, a `<synthetic>` message
  with error rate_limit and api_error_status 429, and an error result with the same words. It MUST be recorded as
  `cli.weekly_limit` with the reset time from the event's resetsAt (never from the words), never as `cli.model_swap`; the
  text that came before the limit MUST be kept as reply-N.txt and named incomplete in the record and its next step; the run
  stops with the reset time named (FR-005); waiting for the reset is MG-3910's and applies only when its wait setting is
  on; it sends nothing again by itself. A
  429 with a rejected window is that limit; a 429 without one, with the words of a temporary server limit, is
  `cli.rate_limited` (FR-017).

### Key Entities

- **Usage limit**: kind, source (`event` or `text`), matched words, model family, reset time as written, reset time in seconds.
- **Attempt record**: gains the usage limit when one ended the reply.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every usage limit wording of the page, the next cell starts 0 times.
- **SC-002**: At least 15 of these wordings were missed by the rule of before; none is missed now.
- **SC-003**: For every wording placed inside a song, 0 cells are refused.
- **SC-004**: In a planted interleave of two models with three cells each, a limit of one model leaves all three cells of the other model sent.
- **SC-005**: After a planted limit, 0 sends happen without a start or a rerun by a person, and before a known reset time 0 sends happen at all.
- **SC-006**: A person can read the kind of limit and its reset time from the run's last message without opening another file.
- **SC-007**: With an unknown error in every cell, at most two cells are sent.

## Assumptions

- The page says nothing about runs without a terminal. The feature takes the wordings to be the same there. No real example existed when the page was read; FR-018 records the first one, a weekly limit, and it is kept as a fixture.
- A person decides about limits that cost money; the program never turns on extra usage.
- All runs of one interleave use one login.
- Automatic waiting for a reset is not part of this feature; it is MG-3910.
- Other errors of the page (network, request, tool) are not named here; they fall under the rule for unknown errors.

## Clarifications

### Session 2026-12-22

- Q: Does "pauses until its reset" mean that the program waits, or that it ends as paused and sends nothing before the reset? → A: It ends as `paused`; later starts are held until a reset time that was given in seconds. Waiting is MG-3910. (reversible lead decision)
- Q: What is done with a reset time such as "3:45pm", which has no time zone? → A: It is kept as written and shown; no clock time is worked out from it. (lead, 2026-12-22: "no guessed time zone")
- Q: Is "Server is temporarily limiting requests (not your usage limit)" a limit? → A: No; the run pauses, as for a rejected request (429). (lead, 2026-12-22: "the temporary limit is a pause")
- Q: What are the Fable messages, which name both a limit and usage credits? → A: A limit of that model family, because other models can go on. (lead, 2026-12-22: "is right")
- Q: What happens with an ended login, an overload and errors nobody foresaw? → A: Login stops, overload pauses, and two cells in a row with the same unknown error stop the run. (lead, 2026-12-22)

### Session 2026-12-23

Independent reader's repairs (reader acc0, 2026-12-23), recorded as answers of this autonomous run.

- Q: Does a weekly limit stop the run or pause it until the reset? → A: It stops with the reset time named (FR-005);
  waiting for the reset is MG-3910's and applies only when its wait setting is on (FR-018 and contracts/limits.md agree).
- Q: Is there a real example of a limit answer? → A: Not when the page was read; FR-018 records the first one, a weekly
  limit, kept as a fixture (Assumptions).
