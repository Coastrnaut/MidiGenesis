# Feature Specification: A song stopped by a usage limit is named so, and the advice is to wait

**Feature Branch**: `feat/mg-4745-limit-endings`

**Created**: 2026-12-25

**Status**: Draft. New visible wording waits for the owner; the defaults below are used until then.

**Input**: MG-4745 (money). Music's songs stopped by the weekly limit are recorded with class `other` and code `cli.model_swap`, and the advice is a rerun, which
pays again. Name the limit, advise to wait for the reset, keep text that came, and show old records rightly without rewriting them.

## Words

- **Usage limit**: the login's session, weekly, model or credit limit. The limit on the length of one answer is something else.
- **Credit limit**: a spend limit, a shared budget or an empty credit balance. It need not reset by itself.
- **Claude Code's own message**: a message with the model name `<synthetic>`. Claude Code writes it itself; no model served it.
- **Rejected event**: a rate-limit event with the status `rejected`. With extra usage the request can go on after it.
- **Model output**: any message of a model, also one with thinking only.
- **Answer**: one message of a model in the output, also when it holds no song text.
- **Continuation**: Claude Code asks for more by itself after a first answer.
- **Result line**: the last line of a normal output, with the outcome.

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
  pays again, nor when the reset is. The run's closing message says it once more: "rerun them only with `factory rerun`" (factory_run.cpp:2010).
- The Claude Code route gives the factory no raw output (`rawStream` stays empty). It gives the cell's record of the stream; its limit arrives as `out.limit`.
- Old records: `factory status` corrects only safety stops recorded under an older name (factory_run.cpp:909, factory_cells.cpp:205-219).
- A session limit with a known reset holds every start and rerun until then (MG-4047 FR-007). A weekly, model or credit limit holds none.

## Clarifications

### Session 2026-12-25

The first four are the writer's defaults, reversible. The others repair the outside judge's findings under the lead's rulings.

- Q: Should a rerun be refused before a known weekly reset? → A: no. The login or the plan may have changed. The command shows the reset time and that it
  is paid again. MG-4409 owns the question before a rerun.
- Q: What wins when the factory ended the program at a continuation, and the limit is already in the output? → A: the limit, by the rule of FR-003. If the output
  holds no sign of it, the song stays `continued`; the next song then meets the limit and stops the run.
- Q: What wins without a result line? → A: the limit, but only when nothing of a model follows its sign (FR-003). An answer that came after a rejected event is an
  answer that was charged. It is never called refused; MG-4725's "not known" stands, and the limit is a note in its message.
- Q: How are old records counted in reports? → A: as recorded. Only a note is added, and the advice shown is the new one.
- Q: What does a rejected event say when Claude Code reports extra usage with it, nothing follows and there is no result line? → A: nothing certain. The request
  may be running on extra usage. "Not known" stands.
- Q: From where does the factory take the limit of an ended continuation? → A: from the cell's record of the stream (`out.limit`), never from the raw output, which
  the Claude Code route leaves empty. The proof is a test with the real command and the stand-in program.
- Q: What is the advice for a credit limit? → A: its own words. Waiting alone may not help; the person adds credit or changes the limit.
- Q: What does the run's closing message say about open cells that a limit stopped? → A: it counts them apart, points to `factory status` and names no rerun.
- Q: Which old codes are read again? → A: `cli.model_swap`, `cli.error_result`, `factory.cli_continued`, `cli.uncertain` and `cli.network`: each can hide a limit
  (table above). Today's rule decides over the stored output, so an answer after a rejected event gets no note.
- Q: Who owns the rule for limits? → A: this feature. It can join alone. MG-4725 takes the order of endings from contracts/limit-advice.md.
- Q: Does an advice without a rerun command contradict MG-4047 FR-009 ("only a rerun sends the refused cell again")? → A: no. FR-009 is the older rule and
  stands unchanged: the song stays open, a later start doesn't send it, and only the person's rerun does. This feature changes no sending. It replaces only
  MG-4047's words for the next step, which named the rerun (its tasks T015 and T025). docs/cli/README.md and the Run page show how the person sends it again.

## User paths

```text
PATH factory-limit-wait
INPUT: factory run with the stand-in; song 1: an answer with only thinking, a continuation, the weekly limit; then factory status
SEES: "weekly usage limit", the reset time, "Wait until", "uses allowance again"; exit code 5
STORED: record.json code cli.weekly_limit, limit with resets_at; stream.jsonl; no reply.txt
KILL: after the record; start again: song 1 isn't sent
NOT: cli.model_swap, cli.continued, class other, an advice or a closing message that names a rerun for this song
TEST: cli.factory_limit_wait (new, real command, pinned and alias arm, arm without continuation)

PATH factory-extra-usage-answer
INPUT: factory run with the stand-in; a rejected event, then an answer, then the end without a result line
SEES: the song is uncertain; the message says that the limit was named before the last answer
STORED: record.json state uncertain or failed as MG-4725 and MG-4369 decide, never code cli.weekly_limit
KILL: not needed; covered by MG-4725
NOT: refused, "Claude refused the request"
TEST: cli.factory_limit_wait

PATH factory-old-limit-record
INPUT: factory status over a planted old folder: code cli.model_swap, stream with the weekly limit
SEES: the song with a note: usage limit, and the code it was recorded as; the new advice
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
2. **Given** a complete first answer of thinking only and a limit on the continuation, **When** the song ends, **Then** the same, and the advice says that no song
   text came.
3. **Given** a complete first answer with text and a limit on the continuation, **When** the song ends, **Then** the same, and the text is kept in `reply-1.txt`,
   marked incomplete and listed once.
4. **Given** an arm without continuation, and the limit already in the output when the factory ends the program, **When** the song ends, **Then** the limit is named
   and the run stops. This is shown with the real command.
5. **Given** Claude Code's own limit message and no result line, **When** the song ends, **Then** the limit is named.
6. **Given** a real second model in the stream, also with a limit after it, **When** the song ends, **Then** it is `cli.model_swap` as today.
7. **Given** a rejected event, then an answer, and no result line, **When** the song ends, **Then** it isn't refused and has no limit code; its message says that the
   limit was named before the last answer.
8. **Given** a rejected event, then an answer and a good result line, **When** the song ends, **Then** it is an answer like any other.

---

### User Story 2 - The advice is to wait (Priority: P1)

**Independent Test**: read `next_action`, the last message of the run, `factory status` and the Run page after each case.

**Acceptance Scenarios**:

1. **Given** a session, weekly, model or unknown limit with a known reset, **When** the advice is shown, **Then** it begins with "Wait until", names the time, and
   names no rerun command.
2. **Given** the same without a known reset, **When** the advice is shown, **Then** it says to wait for the reset and look at the account.
3. **Given** a credit limit, **When** the advice is shown, **Then** it says to add credit or change the limit, and that waiting alone may not help.
4. **Given** an answer came before the limit, **When** the advice is shown, **Then** it says that this part used allowance, where its text is or that no text came,
   and that sending the song again uses allowance again.
5. **Given** the person presses rerun on the Run page for such a song, **When** an answer came before the limit or that can't be read, **Then** the page asks first,
   with "No" as default.
6. **Given** songs that were never sent, **When** the run is started after the reset, **Then** only these are sent.
7. **Given** a run that ends with open cells, **When** some of them were stopped by a limit, **Then** the closing message counts these apart and names no rerun for
   them.

---

### User Story 3 - Old records are shown rightly (Priority: P2)

**Independent Test**: planted old folder; compare its bytes before and after.

**Acceptance Scenarios**:

1. **Given** an old record with one of the five codes of FR-008 whose stored output shows a usage limit by today's rule, **When** `factory status`, the attention list
   of `factory watch` or the Run page shows it, **Then** a note names the limit and the recorded code, and the advice is the new one.
2. **Given** an old record whose stream shows a real second model or an answer after the limit's last sign, or whose stream is missing or can't be read, **When**
   shown, **Then** it is as recorded.
3. **Given** any of these, **When** shown, **Then** no byte of the folder changes, and the totals count it as recorded.

### Edge Cases

- The limit on the length of an answer ("output token maximum") stays its own ending (MG-3912).
- The server throttle ("not your usage limit") stays `cli.rate_limited`.
- The model's own text talks about a limit: not a limit (MG-4047).
- The reset time lies in the past when the advice is read: "The weekly usage limit was due to reset on ...".
- Several answers with text came before the limit: all files are named, each once.
- Several answers without text: they are counted ("2 answers came before the limit, without song text").
- "Claude refused the request before it answered" stands only when no answer came at all. If that can't be read, nothing is said about it.
- A safety stop and a limit in one stream: the limit wins, as today.
- The person cancels, goes offline or the call passes its time limit, and a limit is in the output: that ending stays, as today, and the record has no `limit`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each case of the table under "Facts" MUST give the code of its limit, for pinned and alias arms alike.
- **FR-002**: When the factory ends the program at a continuation and the cell's record of the stream names a limit, the outcome MUST be that limit. The factory MUST
  take it from that record, not from the raw output.
- **FR-003**: Without a result line, a usage limit MUST be named only when, after the last model output, Claude Code's own message names it, or a rejected event came
  without extra usage. A line after the last model output that can't be read may be an answer, so then no limit is named either. Otherwise MG-4725's "not known" stands, and its message MUST say that the limit was named before the last answer. With an error result line,
  its words or a sign after the last model output name the limit. An answer with a good result line is an answer, whatever event came before it.
- **FR-004**: `cli.model_swap` MUST stay for every model other than the expected one. `<synthetic>` MUST NOT count as a model.
- **FR-005**: Every text that came MUST be kept as today (`reply-N.txt`, `limit_text`), and all files MUST be named, each once.
  When a sign of a limit was in the output but the song ended otherwise (a time limit, say), the texts are kept all the same: `kept_files` lists them and the next step
  names them; the record names no limit.
- **FR-006**: The advice for a usage limit MUST say wait and give the reset time when known. For a credit limit it MUST instead say to add credit or change the limit,
  and that waiting alone may not help. It MUST say what a second send costs, and for a model limit that runs of other models can go on. It MUST NOT name a rerun
  command. This holds in the record, the run's stop or pause message, the run's closing message for open cells, the closing message of an interleave, status, watch
  and the Run page.
- **FR-007**: The Run page MUST ask before a rerun of a song with a usage limit when an answer came before it, or when that can't be read.
- **FR-008**: `factory status`, `factory watch` and the Run page MUST show old records as in User Story 3, for the codes `cli.model_swap`, `cli.error_result`,
  `factory.cli_continued`, `cli.uncertain` and `cli.network`. They MUST only read.
- **FR-009**: Nothing MUST be sent again by itself. MG-4047 FR-009 stands: the refused song stays open, and only the person's rerun sends it again. The holds of MG-4047 and the waiting of MG-3910 MUST stay as they are.
- **FR-010**: Fixtures MUST be made up. No line of a real run is copied.
- **FR-011**: docs/cli/README.md MUST show the new advice, how a person sends such a song again, and the note on old records.

### Visible wording (WAITING FOR OWNER; defaults)

Times are written like the run's other times, in US Eastern standard time.

| Case | Words |
|---|---|
| Reset known | Wait until 2026-12-24 16:00 EST. The weekly usage limit resets then. |
| Reset not known | Wait until the weekly usage limit resets. Your account page shows when. |
| Reset not known, but Claude Code wrote a time | Wait until the session usage limit resets (Claude Code wrote: resets 3:45pm). Your account page shows when. |
| Reset in the past | The weekly usage limit was due to reset on 2026-12-24 16:00 EST. |
| Credit limit | A spend or credit limit was reached. Add credit or change the limit in your account; waiting alone may not help. |
| Credit limit with a known reset time, added | It is due to reset on 2026-12-24 16:00 EST. |
| Model limit, added | Runs of other models can go on. |
| Nothing came | Claude refused the request before it answered. |
| Thinking only came | One answer came before the limit, without song text. It used allowance. Sending this song again uses allowance again. |
| Several without text | 2 answers came before the limit, without song text. They used allowance. Sending this song again uses allowance again. |
| Text came | Text came before the limit: reply-1.txt. It is incomplete. Sending this song again is a new request and uses allowance again. |
| Other songs | Songs that were not sent yet go on with factory run after that. |
| Closing message | 2 cells were stopped by a usage limit and stay open; `factory status` shows what to do. |
| Interleave closing | ...; the refused cells stay open; `factory status` on their runs shows what to do |
| Answer after the sign | ...; the weekly usage limit was named before the last answer |
| Old record | cell 3 was stopped by the weekly usage limit (recorded as cli.model_swap) |
| Question on the Run page | Title "Send this song again?" Part of cell 3 was already paid before the usage limit. Send it again and use allowance again? |
| Same, unknown | A usage limit stopped cell 3; whether a part was already paid can't be read. Send it again and use allowance again? |

## Tests and planted faults

Planted logs: `C:/GIT/MidiGenesis-tmp/w-4730/4745/planted/`.

| Point | Test | Planted fault that turns it red |
|---|---|---|
| US1-1, US1-2, FR-001, FR-004 | `test_claude_cli_stream`, `cli.factory_limit_wait` | `<synthetic>` counted as a model again, in the pinned rule and, separately, in the alias rule |
| US1-3, FR-005 | `core.factory_run`, `cli.factory_limit_wait` | Only the first file named; text dropped |
| US1-4, FR-002 | `cli.factory_limit_wait` (real command) | `cli.continued` kept; the limit read from the empty raw output |
| US1-5, FR-003 | `test_claude_cli_stream` | The limit looked for only in the result line |
| US1-6 | `test_claude_cli_stream` | The limit checked before the model |
| US1-7, FR-003 | `test_claude_cli_stream`, `cli.factory_limit_wait` | Any rejected event names the limit, whatever follows; extra usage ignored |
| US1-8 | `test_claude_cli_stream` | The limit looked for before a good result line |
| US2-1, US2-2, US2-4, FR-006 | `core.factory_run`, `cli.factory_limit_wait` | Today's sentence with "factory rerun" |
| US2-3 | `core.factory_run` | "Wait until" for a credit limit |
| US2-5, FR-007 | `test_factory_panel` | The question only for uncertain songs |
| US2-6, FR-009 | `core.factory_run`, `cli.factory_limit_wait` | The refused song taken into the work list |
| US2-7, FR-006 | `core.factory_run`, `cli.factory_limit_wait` | The closing message of today for all open cells |
| US3-1, FR-008 | `cli.factory_limit_wait` | The note only for safety stops |
| US3-2 | `cli.factory_limit_wait` | The note for every old `cli.model_swap` |
| US3-3 | `cli.factory_limit_wait` (hash of the folder) | The corrected code written back |

## Success Criteria *(mandatory)*

- **SC-001**: 5 of 5 cases, each with a pinned and an alias arm, name the limit.
- **SC-002**: 0 advices and closing messages name a rerun command for a song that a usage limit stopped.
- **SC-003**: 0 changed bytes in old folders after status, watch and the Run page.
- **SC-004**: 0 starts without the person's own step.
- **SC-005**: 0 songs with an answer after the limit's last sign are recorded as refused.

## Who owns what

| Feature | Owns |
|---|---|
| MG-4745 (this) | When a limit is named, with and without a result line; the order of endings around it; the advice; old limit records |
| MG-4047 | Which words and events are a limit; stop, pause and hold. Built, waits for its record. Its FR-009 stands; only its words for the next step are replaced here |
| MG-3912 | `<synthetic>` is no model; continuations |
| MG-4119 | Safety stops and their old records |
| MG-4725 | Endings without a result line that name no limit. It follows this feature's rule |
| MG-3910 | Waiting for the reset by itself |
| MG-4409 | The question before `factory rerun` on the command line |
| MG-4726 | Parked; not needed for these songs |

## Assumptions

- Music's reading of the 28 songs is taken over: no text was lost in the middle of an answer.
- Codes, classes and exit codes that exist stay. No provider is switched and nothing is resent.
- API routes keep their own spend messages; this feature is about Claude Code's endings.
