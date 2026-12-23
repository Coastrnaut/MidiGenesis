# Feature Specification: Offline chosen during the last song of a batch is named as the reason (MG-4307)

**Feature Branch**: `feat/mg-4307-offline-last-song-named`

**Created**: 2026-12-23

**Status**: Draft

**Input**: Ledger row MG-4307: "When the person chooses Offline during the last song of a batch, the run ends as factory.usage_unsettled and does not name Offline. Chosen while a chain waits to retry, it says
'cancelled... nothing more was sent' without the reason. With it, two tests that MG-4227 and MG-4279 left open."

## The fault today *(read, not reproduced)*

| # | What happens | Where |
|---|---|---|
| 1 | After each song the batch reads the account's usage. While **Offline** or **Local only** is chosen this reading is refused. The batch then names the network mode, but only if a further song is waiting (`next < work.size()`). After the last song it ends as `factory.usage_unsettled` and asks the person to enter a usage figure | `src/ai/factory/factory_run.cpp:1540`, `:1543-1546` |
| 2 | "Last song" is also the last song of the first group (the pilot) and the one song of a rerun, so the wrong reason comes there too | same lines; the list of songs to send ends there |
| 3 | If the last song itself was stopped by **Offline**, the reason is right, but the text says "start it again to go on with the songs that were not sent", although there are none | `src/ai/factory/factory_run.cpp:1485-1488` |
| 4 | A connection that waits before it repeats a refused request, or before its next request in a minute, is woken by the network change and answers "cancelled while waiting to retry a rate limit; nothing more was sent" (or "cancelled while pacing"). **Offline** is not named | `src/ai/keys/budget.cpp:682-683`, `:588` |
| 5 | No test chooses **Offline** while `studio critique s5a` runs; MG-4227 wrote this gap down | `specs/4227-mg-4227-song-flow-run-follows-offline/converge.md`, row FR-011; the tests of `s5a` store **Offline** before the start only |

The other open test, a command-line batch while **Local only** is stored, exists in this version (it came with MG-4331: `tests/cli/factory/test_factory_auto_usage.cpp:212`). It is kept, not written again.

About row 4: the studio allows 0 automatic repeats and sets no pace, so none of its own connections waits like this today. The fault concerns a connection of the shared pipeline for which repeats or a pace were
allowed. The number of allowed repeats stays 0.

## Clarifications

### Session 2026-12-23

No person was asked by this session. Each answer is the careful and reversible default.

- Q: All songs are made, only the usage could not be read. Is the batch "done" or "paused"? → A: Paused, with **Offline** named, as the ledger row asks; the text says that nothing is left to send. Resume then ends it as "done" and sends nothing.
- Q: And if the last song's own reply already told the usage? → A: Then nothing is missing: the batch ends as today ("done", or waiting for the release). **Offline** stopped nothing, so it is not named.
- Q: Is the song's usage then treated as known? → A: No. The song's record keeps "not settled", and the next song needs a fresh reading, as today. An unknown figure is never taken as 0 %.
- Q: What if **Offline** was chosen and taken back before the batch looks? → A: The reading is missing for a reason that no longer holds; the ending is today's `factory.usage_unsettled`.
- Q: What if the person presses Cancel and the network mode is **Offline** too? → A: The network mode is named: it alone would have refused the next request. The request is not made either way.
- Q: Does the message of the ended wait still tell why the program waited? → A: Yes: the provider had refused the first request because of its rate limit. The person can then see that this request was refused, not lost.
- Q: Does a wait end early when another window stores **Offline**? → A: No; it ends in its time and the next request is refused by name, as today (MG-4227).
- Q: Does a batch from the command line change? → A: No. It has no such check and goes on (MG-4331).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The last song ends with the true reason (Priority: P1)

A person chooses **Offline** (or **Local only**) while the last song of a batch is being made. The song arrives whole and is kept. The page says that the batch is paused because of the network mode, and whether anything is left to send.

**Why this priority**: today the page asks for a usage figure. The person looks for a fault in the account although they themselves changed the mode.

**Independent Test**: a batch of three songs with a stand-in route; the mode changes while the third is being made.

**Acceptance Scenarios**:

1. **Given** the last song of a batch is being made, **When** **Offline** is chosen and the song arrives whole, **Then** the song is kept, the batch is paused with `net.offline`, and the text names **Offline** and says that nothing is left to send.
2. **Given** the same with **Local only**, **Then** the code is `net.local_only` and the text names that mode.
3. **Given** this pause, **When** networking is on again and the person presses Resume, **Then** the batch ends as "done" and 0 songs are sent.
4. **Given** the last song of the first group with more songs waiting for the release, **When** **Offline** is chosen, **Then** the pause names it; after Resume the batch waits for the release and 0 songs are sent.
5. **Given** the last song is stopped by **Offline** before it is whole, **Then** the text names **Offline**, says that the song may be charged and is sent again only by a rerun, and does not speak of songs that were not sent.
6. **Given** the usage cannot be read for another reason, **Then** the ending is today's.

### User Story 2 - A wait that Offline ends says so (Priority: P2)

A connection waits before its next request. The person chooses **Offline**. The wait ends at once, no request is made, and the message names **Offline**.

**Why this priority**: the message is true about the sending but leaves the person without the reason. No connection of the studio waits like this today.

**Independent Test**: a connection of the shared pipeline with one repeat allowed, a stand-in server that refuses with "too many requests", **Offline** during the wait.

**Acceptance Scenarios**:

1. **Given** a connection waits to repeat a refused request, **When** **Offline** is chosen, **Then** it answers `net.offline`, names **Offline**, says that nothing more was sent, and the server saw 1 request.
2. **Given** a connection waits for its pace, **When** **Local only** is chosen and the address is elsewhere, **Then** it answers `net.local_only` in the same way.
3. **Given** the person presses Cancel with networking on, **Then** the answer is today's.

### User Story 3 - The open test of the critique (Priority: P2)

`studio critique s5a` asks a model on this computer. **Offline** is stored in the studio while it runs: it ends by it, not by its time limit.

**Why this priority**: the behaviour is there by reading; nobody would notice if it broke.

**Independent Test**: the command with a stand-in server that holds its answer.

**Acceptance Scenarios**:

1. **Given** `s5a` waits for the answer, **When** **Offline** is stored, **Then** the command ends long before its time limit, names `net.offline`, says that the request had been sent, records no answer, and the server saw 1 request.
2. **Given** a batch from the command line and **Local only** stored, **Then** it sends as without a stored mode (existing test).

### Edge Cases

- Two songs are being made at the same time and both are the last ones: the batch pauses once, with the network mode named.
- The last song is held for a person to read (for example cut off): it stays held, and the pause names the network mode.
- The batch was stopped by something stronger at the same moment (a used-up limit, an unsaved reply): that reason stays.
- A rerun of one song: the pause names the mode and says that nothing is left to send.
- The network settings cannot be read: this counts as **Offline**, with the text that says so, as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When no usage reading settles a song and the network mode refuses sending at that moment, the batch MUST end as paused with the code and the name of that mode, also after the last song.
- **FR-002**: The text of such a pause MUST say whether songs are left to send. With none left it MUST NOT speak of songs that go on.
- **FR-003**: The song that arrived MUST be kept as today; its record MUST keep "not settled", and no figure may be put in place of the missing one.
- **FR-004**: Starting the batch again after such a pause MUST send 0 songs when none was left, and end as today ("done", or waiting for the release).
- **FR-005**: Without such a network mode, and after a stronger ending, everything MUST stay as today, `factory.usage_unsettled` included.
- **FR-006**: When a wait before a request ends by a cancel, and the network mode refuses the address at that moment, the answer MUST carry the code and the name of the mode and say why the program had waited and that nothing more was sent. Otherwise it stays as today.
- **FR-007**: The number of allowed automatic repeats MUST NOT change, and no request may be made after the wait.
- **FR-008**: A test MUST choose **Offline** while `studio critique s5a` runs. The test of a command-line batch while **Local only** is stored MUST stay.

### Requirement, test on the person's way, planted fault

| Requirement | Test on the person's way | Planted fault that turns exactly this test red |
|---|---|---|
| FR-001 (1.1, 1.2, AC-1) | `lastSongNamesOffline`, `lastSongNamesLocalOnly`: the Ask view, three songs, the mode changes during the third | the mode is looked at only while a further song is waiting (today) |
| FR-001 (1.4) | `lastPilotSongNamesOffline`: the same with a first group, then Release | the mode is looked at only when no song of the whole plan is left |
| FR-002 (1.1) | `nothingLeftIsSaid`: the page's text after the last song | the text for waiting songs is used always |
| FR-002 (1.5) | `stoppedLastSongPromisesNoSong`: the third song is cut off by Offline | the text of the stopped song is left as it is today |
| FR-003 | `unsettledStaysUnsettled`: the record of the last song after the pause | "settled" is set when the mode is named |
| FR-004 (1.3) | `resumeAfterTheLastSongSendsNothing`: Resume with networking on: "done", the count of sends unchanged | the last song is taken up again |
| FR-005 (1.6) | `missingReadingStaysUnsettled`: no reading, networking on | every missing reading is called Offline |
| FR-006 (2.1, AC-2) | `offlineDuringTheRetryWait`: a chain with one repeat allowed; Offline in the Models panel's settings and the cancel that follows it | the reason of the cancel is not asked (today) |
| FR-006 (2.2) | `localOnlyDuringThePaceWait` | the pace wait is left out |
| FR-006 (2.3) | `cancelDuringTheWaitStaysCancelled` | every cancel is called Offline |
| FR-007 | `offlineDuringTheRetryWait` counts the requests at the server: 1; `studioStillRepeatsNothing`: the studio's connection, "too many requests", 1 request | the repeat is made after the wait; one repeat is allowed in the studio |
| FR-008 (3.1, AC-3) | `s5aStoppedByOffline`: the command, the stand-in holds the answer | the critique no longer asks the stored mode while it runs |

### Key Entities

- **Ending of a batch**: state, code and text; read by the page, by the status file and by `factory status`.
- **Network mode that refuses**: **Offline**, **Local only** or settings that cannot be read, each with its code and text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 5 of 5 cases of story 1 with a refusing mode the page names the mode; in 0 cases it asks for a usage figure.
- **SC-002**: After such a pause Resume sends 0 songs.
- **SC-003**: In 2 of 2 waits that the network mode ends, the message names the mode, and the server saw no further request.
- **SC-004**: Each planted fault of the table turns its test red and no other.

## Assumptions

- The usage reading of the studio is refused in both modes (MG-4227, MG-4279), so "no reading" and "the mode refuses" come together.
- The number of songs left is known when a song ends; songs that wait for the release are named by the release, not by this text.

## Out of scope and neighbours

- **MG-4331** decided that a batch from the command line does not follow the studio's mode. Nothing here changes that.
- **MG-4409** changes what a rerun asks before it starts; this feature only changes how a run ends. Both touch `src/ai/factory/factory_run.cpp`, in different places.
- **MG-4316** gives reasons for an unknown cost in `src/ai/keys/budget.cpp`; the waits there are only touched here. **MG-4354** asks for the limits before each request in the same function: whoever comes second merges by hand.
- **Public page**: `docs/guides/ai-composer.md` describes what **Offline** does to a batch; one sentence is added about the last song. The command line guide names `factory.usage_unsettled` for a missing reading; that stays true.
- The specifications of MG-4227 and MG-4279 are not edited.
