# Feature Specification: a lowered limit holds at once (MG-4354)

**Feature Branch**: `feat/mg-4354-limits-hold-at-once`

**Created**: 2026-12-23

**Status**: Draft

**Input**: "SPENDING. A lowered 'Requests per session' or 'Tokens per session' and the cache switch say 'Applied', but the running connection keeps the
old value until a restart. The cost table says 'no limit' although one is set." Ledger row MG-4354 (reader of older features, 2026-12-23, entries MG-1330
and MG-463). The lead added: a change of the context size can lower a limit that was set elsewhere.

**The faults as they are now** (read, not reproduced):

| Where | What happens today |
|---|---|
| the kept connection of the Create page and of the AI verbs, `src/gui/ai_connection.cpp:305-314` | it is reused while model, address, output limit, network settings and the Provider studio's limits are the same. *Requests per session*, *Tokens per session*, *Timeout*, *Effort* and the cache switch are not compared, so the old values go on |
| the limits themselves, `src/gui/ai_connection.cpp:340-346` | are read once, when the connection is made |
| *Generate > Compose*, `src/gui/mainwindow.cpp:2235-2256`, and the composer's session, `:650` | take the Provider studio's limits only. *Tokens per session* of the parameters page is never looked at there, and in the composer's session *Requests per session* reaches only the consent layer |
| the consent layer, `src/qt/consent.cpp:219-258` | has its own count and its own request limit, both from the moment the connection was made |
| the message, `src/gui/provider_parameters_panel.cpp:233` | "Applied." |
| a setting that *is* compared (output limit, a price, the cost limit), the same lines | makes a new connection that counts from 0, so a person who changes a price gets all requests again |
| the cost table, `src/gui/mainwindow.cpp:236-262`, `src/gui/cost_token_panel.cpp:198-207`, `src/workspace/cost_token_view.cpp:121` | the song's record holds no limits by design (it only records); the table reads that as "no limit" |
| connecting a model, `src/qt/provider_parameters.cpp:104-113` with `:136-145` | writes all limits of that model over the stored ones (decided in MG-4318) and names none of them |
| a new context length, `src/qt/provider_parameters.cpp:125-128` | where the stored output limit does not fit the new context, it is replaced by the automatic one. The page says "Applied." and no word about the second change |

## Clarifications

### Session 2026-12-23

No person was asked by this session. Each answer is the careful and reversible default.

- Q: From when does a changed limit hold? → A: From the next request, also inside a piece of work that already runs. A request that has left the computer
  is neither cancelled nor sent again.
- Q: Does a raised limit also hold at once? → A: Yes. "Applied" has one meaning. The person raised it, and nobody else can.
- Q: Does the program ask something when a lowered limit stops running work? → A: No. It refuses the next request, as a limit does today, and says which limit it was.
  What was finished stays.
- Q: Does changing a setting start the count again? → A: Never. The count belongs to the window and the way (Claude, local model), not to the connection.
- Q: What is counted together? → A: What is counted together today. Each page keeps its own count (MG-4280). The table says so. Decided by the
  lead, 2026-12-23: the count stays per window; there is no count for the whole studio.
- Q: Does the song's cost record begin to refuse? → A: No. It goes on recording. Only the table shows the limits that hold, beside what was booked.
- Q: Which limits does the table show for an older period of the studio? → A: None, with the words "not recorded". Nobody knows today which limits held then.
- Q: What happens to an output limit that does not fit a new context length? → A: The change is refused with both numbers when the limit was set by the person, on this
  page or elsewhere; the person lowers it or keeps the context. An automatic limit follows the context as before, and the page says from what to what.
- Q: And when a model is connected ("Connect AI", "use the local model")? → A: MG-4318 decided that this sets the limits of the model that is connected. That stays. What is missing is
  the word about it: the message names each limit that changed, from what to what. Decided by the lead, 2026-12-23: a limit that comes
  with a new connection stays as MG-4318 says, and a changed limit is named.
- Q: May a raised *output* limit enlarge a song that is being made? → A: No. Before the start the person read an estimate made with the output limit of that moment
  (MG-3538). For the running song the smaller of the two holds; the raised one holds from the next start. A lowered one holds at once.
- Q: Does a changed limit ask for the consent again? → A: No. The consent is for the recipient and the model, and the limit is the person's own act. The consent sentences stay word for word.
- Q: What becomes of the song when a lowered limit stops it? → A: What each page does today at a limit: *Compose* finishes the song offline and says why; the Create page keeps
  the finished parts and says why; the composer's session waits. No new way of ending is added.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A lowered limit stops the next request (Priority: P1)

A person sees the requests add up, opens the advanced parameters, sets *Requests per session* to 1 and presses *Apply*. From then on nothing more is sent, whether they press
*Create* again or a song is still being made.

**Why this priority**: a limit is the person's brake on spending. A brake that says "Applied" and does nothing is worse than none.

**Independent Test**: the studio window with a stand-in that counts the requests which reach it; one song on the Create page, the limit set to 1 through the page's own fields,
one more song.

**Acceptance Scenarios**:

1. **Given** one request was sent, **When** the person sets *Requests per session* to 1, presses *Apply* and starts another song, **Then** no request leaves the
   computer and the message names the request limit, 1, and the count, 1.
2. **Given** a song needs three requests and the first is on its way, **When** the person sets the limit to 1, **Then** the first request ends as usual and is kept,
   the second is not sent, and the message says so without a question.
3. **Given** tokens were used, **When** *Tokens per session* is set below what was used, **Then** the next request is refused and the message names the token limit.
4. **Given** the limit stopped the work, **When** the person raises it and starts again, **Then** the next request is sent.
5. **Given** an AI verb was used, **When** the request limit is lowered to what was already sent there, **Then** the next AI verb sends nothing.

---

### User Story 2 - Changing a setting does not give the requests back (Priority: P1)

A person with a limit of 5 requests has sent 4 and corrects a price. One request is left, not five.

**Why this priority**: without it, story 1 opens a new hole: each change would start the count again.

**Independent Test**: the same window; a limit of 2, one request, a changed price, two more starts: exactly one of them is sent.

**Acceptance Scenarios**:

1. **Given** a limit of 2 and one request sent, **When** a price, the output limit, the timeout or the cache switch is changed, **Then** exactly one more request can be sent.
2. **Given** a request without a reported cost was sent, **When** a setting is changed, **Then** the unknown cost is still counted as unknown and never as 0.
3. **Given** the person changes from Claude to the local model and back, **When** the next Claude request is sent, **Then** Claude's count goes on where it stood.

---

### User Story 3 - The cost table shows the limit that holds (Priority: P2)

A person with a cost limit of 5.00 USD opens *Cost and tokens* and reads what was used, 5.00 as the limit, and what is left.

**Why this priority**: "no limit" beside a set limit makes the person doubt the limit, or trust that nothing would stop.

**Independent Test**: a song with one booked request, a cost limit of 5 typed into the Provider studio, the table opened.

**Acceptance Scenarios**:

1. **Given** a cost limit of 5 USD and one booked request of 0.006 USD, **When** the table is shown, **Then** the cost row reads 5.00 USD as the limit and
   4.994 USD as what is left.
2. **Given** the limit is changed to 3 while the table is open, **When** the change is stored, **Then** the row reads 3.00.
3. **Given** a booked request has no known cost, **When** the table is shown, **Then** what is left reads "at most".
4. **Given** no limit is set, **When** the table is shown, **Then** it says "no limit".
5. **Given** a period of an earlier window, **When** it is chosen, **Then** its limits read "not recorded".

---

### User Story 4 - The cache switch and the other parameters hold for the next request (Priority: P2)

A person turns *Reuse the unchanged start of a request (cache)* off. The next request asks for no cache.

**Why this priority**: writing the cache costs more than an ordinary request; the person switched it off for that reason.

**Independent Test**: one request with the cache on, the switch off, one more request; the stand-in shows what each asked for.

**Acceptance Scenarios**:

1. **Given** the cache is on and one request was sent, **When** it is switched off, **Then** the next request has no cache mark.
2. **Given** a new timeout or effort is applied, **When** the next song is started, **Then** its requests have the new value.

---

### User Story 5 - A new context length says what it does to the output limit (Priority: P2)

A person lowers the context length of the local model. They had set the output limit themselves, and it no longer fits. The page tells them so and changes nothing.

**Why this priority**: a limit that changes without a word cuts answers short, and the person looks for the reason in the wrong place.

**Independent Test**: an output limit typed into the Models panel, then a smaller context length applied in the parameters.

**Acceptance Scenarios**:

1. **Given** the person set an output limit of 16,000, **When** they apply a context length of 8,192, **Then** nothing is stored and the message names both numbers and what to do.
2. **Given** the output limit is automatic, **When** the same context length is applied, **Then** both are stored and the message names the old and the new output limit.
3. **Given** the person lowered the requests per session to 3, **When** they connect a model and its limits are set (MG-4318), **Then** the message names 3 and the new value, before anything is sent.

### Edge Cases

- The settings file cannot be read or a limit in it is damaged: the request is refused as today (MG-4379, MG-4380). A lost limit is never "no limit".
- A stored 0 is "no limit" where the page says so, and for the AI verbs a cost limit of 0 still sends nothing (MG-4304).
- Another window or program changes the setting: the next request follows it as well.
- The limit is lowered while a request waits for its automatic pause after "too many requests": the wait ends without a send. The number of automatic repeats stays 0.
- A limit is lowered and raised again while one request runs: only what is stored at the next request counts.
- The output limit is lowered while a song is being made and the next request was planned with the larger one: it is refused, not shortened. A shortened request could be cut off and still be paid for.
- A price changed while a song is being made counts from the next start; the limits count at once.
- An AI verb whose preview is open when a limit changes: MG-4106 already makes the preview worthless; this stays.
- A factory batch through Claude Code: untouched. It has no such limits; its own usage guard goes on.
- A song without a workspace has no cost record. The limits hold, and the table is empty as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before each request that the studio's window sends to Claude's API or to a local model, on the Create page, in *Generate > Compose*, in the composer's session and by an AI verb,
  the limits stored at that moment MUST decide: requests, tokens, cost, and output tokens for one request.
- **FR-002**: A request that these limits do not allow MUST NOT leave the computer. The message MUST name the limit, its value and what was used, and it MUST NOT ask a question.
- **FR-003**: A request that has left the computer MUST NOT be cancelled, repeated or thrown away because a limit changed. Its answer is kept as usual.
- **FR-003a**: An output limit raised while a song is being made MUST NOT enlarge the requests of that song.
- **FR-003b**: A changed limit MUST NOT ask for the consent again, and the consent's text MUST NOT change.
- **FR-004**: Where two limits exist for the same thing, the stricter one MUST hold, as today.
- **FR-005**: No layer of the connection may hold a request limit or a count of its own that differs from the person's stored limit and the window's count.
- **FR-006**: The count of requests, tokens and cost MUST go on when any setting changes, apart for Claude and for the local model, apart for each page, until the window is closed. Unknown costs stay unknown.
- **FR-007**: The cache switch MUST hold for the next request; the timeout and the effort MUST hold from the next start of a piece of work. No text sent to an AI changes.
- **FR-008**: "Applied." MUST appear only when the next request will follow the new values.
- **FR-009**: For the present window's period the cost table MUST show the requests, tokens and cost limits that hold now, what was booked and what is left; with an unknown cost, "at most".
- **FR-010**: The table MUST follow a change of a limit without being opened again, and MUST say in one sentence that each page counts for itself.
- **FR-011**: For an older period of the studio the table MUST say "not recorded" where the record holds no limit. For periods that hold their own limits nothing changes.
- **FR-012**: The song's record MUST stay a record: this feature adds no refusal to it and writes no limit into it.
- **FR-013**: A context length that does not fit an output limit set by the person MUST be refused with both numbers and the way out. Nothing is stored then.
- **FR-014**: An automatic output limit MAY follow a new context length. The message MUST then name the old and the new value.
- **FR-015**: When connecting a model sets its limits (MG-4318), the message MUST name every limit that changed, with the old and the new value.
- **FR-016**: Outside of connecting a model and of *Reset to automatic*, the program MUST never change a limit that the person set.

### Requirement, test on the person's way, planted fault

Every test drives the studio window without a screen and with a stand-in for the AI that counts what reaches it. No real provider, no key, no cost.

| Requirement | Test on the person's way | Planted fault that turns exactly this test red |
|---|---|---|
| FR-001, FR-002 (story 1.1, AC-1) | `loweredRequestLimitHoldsAtOnce`: send, limit 1, *Apply*, send | today's comparison of the kept connection |
| FR-001 (1.3) | `loweredTokenLimitHoldsAtOnce` | the token limit read once |
| FR-001, FR-003 (1.2) | `limitLoweredWhileASongIsMade`: the change comes while request 1 of 3 runs | limits read at the start of the work |
| FR-003a | `raisedOutputLimitWaitsForTheNextSong` | the stored output limit taken for every request |
| FR-003b | `changedLimitAsksNoConsent` | the consent compared with the limit |
| FR-004 | `stricterOfTwoRequestLimitsHolds`: 5 in the parameters, 1 in the Models panel, and the other way round | only one of the two read live |
| FR-005 (1.4) | `raisedLimitSendsAgain` | the consent layer keeps its old limit |
| FR-001 (1.5) | `aiVerbFollowsTheLoweredLimit` | live limits given to the Create page only |
| FR-006 (2.1, AC-4) | `changedPriceKeepsTheCount`, `changedCacheKeepsTheCount` | the new connection counts from 0 |
| FR-006 (2.2) | `unknownCostSurvivesTheChange` | the unknown-cost mark is not carried on |
| FR-006 (2.3) | `claudeCountSurvivesTheLocalModel` | one count thrown away at the change of the way |
| FR-008 | `appliedOnlyWhenStored`: the settings file cannot be written | the message shown before the save |
| FR-007 (4.1, AC-2) | `cacheOffHoldsForTheNextRequest` | the switch read once |
| FR-007 (4.2) | `timeoutAndEffortHoldForTheNextSong` | both left out of the comparison |
| FR-009 (3.1, AC-3) | `tableShowsTheLimitAndWhatIsLeft` | today's reading of the record |
| FR-009 (3.3) | `unknownCostReadsAtMost` | unknown taken as 0 |
| FR-010 (3.2) | `openTableFollowsAChangedLimit` | the table is read only when it is opened |
| FR-011 (3.5) | `olderPeriodSaysNotRecorded` | "no limit" for every missing limit |
| FR-012 | `recordHoldsNoLimit`: the stored period before and after | limits written into the record |
| FR-013 (5.1) | `contextRefusedForAChosenLimit` | today's silent replacement |
| FR-014 (5.2) | `automaticLimitIsNamed` | "Applied." alone |
| FR-015 (5.3) | `connectingNamesTheChangedLimits` | the message of today, without the limits |
| FR-016 | `applyLeavesTheOtherLimits`: a new context, a new effort, a new price; every limit read before and after | the silent replacement for a chosen limit |

### Key Entities

- **Stored limits**: what the person entered in the parameters, the Models panel and the Provider studio. The only source of what holds.
- **Count of a page**: requests, tokens, cost and the mark "an unknown cost is among them", for one page and one way, from the opening to the closing of the window.
- **Period**: the part of the song's cost record that belongs to one window.

## Success Criteria *(mandatory)*

- **SC-001**: After a limit is lowered to what was used, 0 further requests leave the computer on each of the four ways (Create page, Compose, composer's session, AI verbs).
- **SC-002**: With a limit of N and any number of changed settings, at most N requests leave the computer from one page and way in one window.
- **SC-003**: In every case of story 3 the table's limit equals the stored limit, and the limit minus what was booked equals what is left.
- **SC-004**: 0 output limits change without a message that names the old and the new value.
- **SC-005**: 0 new questions appear while work runs, and the number of automatic repeats is 0.

## Assumptions

- "At once" means the next request. The program does not search for a request that already runs.
- The person's page for limits stays where it is. No new setting is added.
- The two places for a request limit (parameters and Models panel) stay two; the stricter holds. Making them one is not part of this feature.

## Out of scope and neighbours

- **MG-4316** (Stop batch): its third criterion is the same as FR-006 for the Create page. MG-4354 builds the count that goes on, MG-4316 only tests it. If MG-4316 is built first, it
  builds the count and this feature uses it. MG-4316 alone names the reason "an earlier request has no known price".
- **MG-4280, MG-4287** (passed): limits and record of Compose, record of every send. Used, not changed. **MG-4106**: a preview does not outlive its limits. Stays.
- **MG-4318** (passed): settings pages keep newer values. FR-013 changes only the case it left silent; its rule that connecting a model sets that model's limits stays (FR-015 only names them). **MG-4430** (passed): the stored limit keeps the connection. Used, not changed.
- **MG-4379, MG-4380**: lost limits refuse. **MG-4396**: a typed limit is stored when finished. Both are the entry to this feature and stay as they are.
- **MG-4321**: the limits of the Claude Code way live in another file and are handled there.
- The command line and the MCP server keep the limits of one command; they have no window that goes on.
- Public pages that name this behaviour: `docs/guides/ai-composer.md` (table of the parameters, "Cost and token view"), and the troubleshooting page where it names limits. They change with this feature.
