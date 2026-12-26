# Feature Specification: A song stopped by a usage limit is named so, and the advice is to wait

**Feature Branch**: `spec/uncertain-sends`

**Created**: 2026-12-25

**Status**: Draft. New visible wording waits for the owner; the defaults below are used until then.

**Input**: MG-4745 (money). Music's songs stopped by the weekly limit are recorded with class `other` and code `cli.model_swap`, and the advice is a rerun, which
pays again. Name the limit, advise to wait for the reset, keep text that came, and show old records rightly without rewriting them.

## Words

- **Usage limit**: the login's session, weekly, model or credit limit. The limit on the length of one answer is something else.
- **Claude Code's own message**: a message with the model name `<synthetic>`. Claude Code writes it itself; no model served it.
- **Continuation**: Claude Code asks for more by itself after a first answer.

## Facts at 59a1d5d98b: what today's code gives

Read in the code and the tests; nothing was run for this specification.

| Case | Pinned arm | Alias arm | Test today |
|---|---|---|---|
| Limit on the first request | `cli.weekly_limit`, refused, run stops | same by reading | pinned: cli.factory_cli_route with limit_weekly.jsonl (tests/cli/factory/test_factory_cli_route.cpp:176). Alias: **none** |
| Limit on a continuation, first answer with text | `cli.weekly_limit`; the text is in `reply-1.txt`, `limit_text` says incomplete | same by reading | pinned: `weeklyLimitShape` (tests/qt/test_claude_cli_stream.cpp:366) and core.factory_run "real-weekly" (tests/core_standalone/factory_run_check.cpp:1697-1728). Alias: **none** |
| Limit on a continuation, first answer only thinking | `cli.weekly_limit` by reading; no text file | same by reading | **none** |
| Same, but the arm allows no continuation and the factory ends the program first | `cli.continued`, class `continued`, held, the advice names a rerun, **the run goes on** | same | **none** |
| Limit message, but no result line | `cli.uncertain`, or `cli.network` when the program ended with an error | same | **none** |

- Why the name is right today: `<synthetic>` has not counted as a model since MG-3912 (src/ai/provider/claude_cli_stream.cpp, "MG-3912: Claude Code's own message"),
  so neither the pinned rule (:405) nor the alias rule (:407-415) sees a second model. MG-4047 then finds the limit in the error words or in the
  rejected rate-limit event, before the general `cli.error_result`. MG-4119's ledger text describes the time before MG-4047.
- So Music's records come from a program without MG-3912. This is concluded from the code; the version of that program was not checked.
- The advice is still wrong today: "wait for the limit to reset or raise it, then factory rerun --cell N" (factory_run.cpp:333, 303, 305). It doesn't say that a rerun
  pays again, nor when the reset is.
- Old records: `factory status` corrects only safety stops recorded under an older name (factory_run.cpp:909, factory_cells.cpp:205-219).
- A session limit with a known reset holds every start and rerun until then (MG-4047 FR-007). A weekly, model or credit limit holds none.

## Clarifications

### Session 2026-12-25

Writer's defaults, reversible; nobody could be asked.

- Q: Should a rerun be refused before a known weekly reset? → A: no. The login or the plan may have changed. The command shows the reset time and that it
  is paid again. MG-4409 owns the question before a rerun.
- Q: What wins when the factory ended the program at a continuation, and the limit is already in the output? → A: the limit. If the output holds no sign of it, the
  song stays `continued`; the next song then meets the limit and stops the run.
- Q: What wins when the limit message came without a result line? → A: the limit, when Claude Code's own message names it or a rejected event came. The refused
  request was not processed. Text of an earlier answer is kept all the same.
- Q: How are old records counted in reports? → A: as recorded. Only a note is added, and the advice shown is the new one.

## User paths

```text
PATH factory-limit-wait
INPUT: factory run with the stand-in; song 1: an answer with only thinking, a continuation, the weekly limit; then factory status
SEES: "weekly usage limit", the reset time, "wait", "sending it again is paid again"; exit code 5
STORED: record.json code cli.weekly_limit, limit with resets_at; stream.jsonl; no reply.txt
KILL: after the record; start again: song 1 isn't sent
NOT: cli.model_swap, class other, an advice that begins with a rerun
TEST: cli.factory_limit_wait (new, real command, pinned and alias arm)

PATH factory-old-limit-record
INPUT: factory status over a planted old folder: code cli.model_swap, stream with the weekly limit
SEES: the song with a note: usage limit recorded under an older name; the new advice
STORED: nothing changes; record.json has the same bytes
KILL: not needed, reads only
NOT: a rewritten record; a note on a real second model
TEST: cli.factory_limit_wait
```

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The limit is named in every form (Priority: P1)

Someone lets a batch run over night. The weekly limit stops it. Whatever came before, the record says "weekly limit" and the reset time.

**Why this priority**: a wrong name leads to a second payment.

**Independent Test**: made-up streams for each row of the table, with a pinned and an alias arm.

**Acceptance Scenarios**:

1. **Given** a limit on the first request, **When** the song ends, **Then** its code names the limit, for a pinned and for an alias arm.
2. **Given** a complete first answer of thinking only and a limit on the continuation, **When** the song ends, **Then** the same, and the record says that no text came.
3. **Given** a complete first answer with text and a limit on the continuation, **When** the song ends, **Then** the same, and the text is kept in `reply-1.txt`,
   marked incomplete.
4. **Given** an arm without continuation, and the limit already in the output when the factory ends the program, **When** the song ends, **Then** the limit is named
   and the run stops.
5. **Given** Claude Code's own limit message and no result line, **When** the song ends, **Then** the limit is named.
6. **Given** a real second model in the stream, also with a limit after it, **When** the song ends, **Then** it is `cli.model_swap` as today.

---

### User Story 2 - The advice is to wait (Priority: P1)

**Independent Test**: read `next_action`, the last message of the run, `factory status` and the Run page after each case.

**Acceptance Scenarios**:

1. **Given** a limit with a known reset, **When** the advice is shown, **Then** it begins with "Wait until", names the time, and names no rerun command.
2. **Given** a limit without a known reset, **When** the advice is shown, **Then** it says to wait for the reset and look at the account.
3. **Given** an answer came before the limit, **When** the advice is shown, **Then** it says that this part was paid, where its text is or that no text came, and that
   sending the song again pays for it again.
4. **Given** the person presses rerun on the Run page for such a song, **When** an answer came before the limit, **Then** the page asks first, with "No" as default.
5. **Given** songs that were never sent, **When** the run is started after the reset, **Then** only these are sent.

---

### User Story 3 - Old records are shown rightly (Priority: P2)

**Independent Test**: planted old folder; compare its bytes before and after.

**Acceptance Scenarios**:

1. **Given** an old record `cli.model_swap` or `cli.error_result` whose stream shows a usage limit and no other model, **When** `factory status`, `factory watch` or the
   Run page shows it, **Then** a note names the limit and the older name, and the advice is the new one.
2. **Given** an old record whose stream shows a real second model, or whose stream is missing or can't be read, **When** shown, **Then** it is as recorded.
3. **Given** any of these, **When** shown, **Then** no byte of the folder changes, and the totals count it as recorded.

### Edge Cases

- The limit on the length of an answer ("output token maximum") stays its own ending (MG-3912).
- The server throttle ("not your usage limit") stays `cli.rate_limited`.
- The model's own text talks about a limit: not a limit (MG-4047).
- The reset time lies in the past when the advice is read: "The limit was due to reset at ...".
- Several answers with text came before the limit: all files are named.
- A safety stop and a limit in one stream: the limit wins, as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each case of the table under "Facts" MUST give the code of its limit, for pinned and alias arms alike.
- **FR-002**: When the factory ends the program at a continuation, and the stored output holds Claude Code's own limit message or a rejected rate-limit event, the
  outcome MUST be that limit.
- **FR-003**: Claude Code's own limit message or a rejected event MUST name the limit without a result line, too. This goes before MG-4725's "not known".
- **FR-004**: `cli.model_swap` MUST stay for every model other than the expected one. `<synthetic>` MUST NOT count as a model.
- **FR-005**: Every text that came MUST be kept as today (`reply-N.txt`, `limit_text`), and all files MUST be named.
- **FR-006**: The advice for a usage limit MUST say wait, give the reset time when known, and say what a second send costs. It MUST NOT name a rerun as the next step.
  This holds for session, weekly, model, credit and unknown limits, in the record, the run's message, status, watch and the Run page.
- **FR-007**: The Run page MUST ask before a rerun of a song with a usage limit when an answer came before it.
- **FR-008**: `factory status`, `factory watch` and the Run page MUST show old records as in User Story 3. They MUST only read.
- **FR-009**: Nothing MUST be sent again by itself. The holds of MG-4047 and the waiting of MG-3910 MUST stay as they are.
- **FR-010**: Fixtures MUST be made up. No line of a real run is copied.
- **FR-011**: docs/cli/README.md MUST show the new advice and the note on old records.

### Visible wording (WAITING FOR OWNER; defaults)

| Case | Words |
|---|---|
| Reset known | Wait until 24 Dec 2026, 21:00 UTC. The weekly usage limit resets then. |
| Reset not known | Wait until the usage limit resets. Your account page shows when. |
| Reset in the past | The weekly usage limit was due to reset on 24 Dec 2026, 21:00 UTC. |
| Nothing came | Claude refused the request before it answered. |
| Thinking only came | One answer came before the limit, without song text. It used allowance. Sending this song again uses allowance again. |
| Text came | Text came before the limit: reply-1.txt. It is incomplete. Sending this song again is a new request and uses allowance again. |
| Other songs | Songs that were not sent yet go on with factory run after the reset. |
| Old record | Song 3 was stopped by the weekly usage limit (recorded under an older name, cli.model_swap). |
| Question on the Run page | Part of this song was already paid before the limit. Send song 3 again and use allowance again? |

## Tests and planted faults

Planted logs: `C:/GIT/MidiGenesis-tmp/spec-uncertain/planted/`.

| Point | Test | Planted fault that turns it red |
|---|---|---|
| US1-1, US1-2, FR-001, FR-004 | `test_claude_cli_stream`, `cli.factory_limit_wait` | `<synthetic>` counted as a model again, in the pinned rule and, separately, in the alias rule |
| US1-3, FR-005 | `core.factory_run`, `cli.factory_limit_wait` | Only the first file named; text dropped |
| US1-4, FR-002 | `core.factory_run` | `cli.continued` kept |
| US1-5, FR-003 | `test_claude_cli_stream` | The limit looked for only in the result line |
| US1-6 | `test_claude_cli_stream` | The limit checked before the model |
| US2-1, US2-2, US2-3, FR-006 | `core.factory_run`, `cli.factory_limit_wait` | Today's sentence with "factory rerun" |
| US2-4, FR-007 | `test_factory_run_page` | The question only for uncertain songs |
| US2-5, FR-009 | `core.factory_run` | The refused song taken into the work list |
| US3-1, FR-008 | `cli.factory_limit_wait` | The note only for safety stops |
| US3-2 | `cli.factory_limit_wait` | The note for every old `cli.model_swap` |
| US3-3 | `cli.factory_limit_wait` (hash of the folder) | The corrected code written back |

## Success Criteria *(mandatory)*

- **SC-001**: 5 of 5 cases, each with a pinned and an alias arm, name the limit.
- **SC-002**: 0 advices for a usage limit name a rerun as the next step.
- **SC-003**: 0 changed bytes in old folders after status, watch and the Run page.
- **SC-004**: 0 starts without the person's own step.

## Who owns what

| Feature | Owns |
|---|---|
| MG-4745 (this) | Limit named in the open cases, the advice, old limit records |
| MG-4047 | Which words and events are a limit; stop, pause and hold. Built, waits for its record |
| MG-3912 | `<synthetic>` is no model; continuations |
| MG-4119 | Safety stops and their old records; the same reading of old streams is used here |
| MG-4725 | Endings without a result line that name nothing |
| MG-3910 | Waiting for the reset by itself |
| MG-4409 | The question before `factory rerun` on the command line |
| MG-4726 | Parked; not needed for these songs |

## Assumptions

- Music's reading of the 28 songs is taken over: no text was lost in the middle of an answer.
- Codes, classes and exit codes that exist stay. No provider is switched and nothing is resent.
