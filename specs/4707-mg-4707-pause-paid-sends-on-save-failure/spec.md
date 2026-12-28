# Feature Specification: Paid sends pause while saving fails

**Feature Branch**: `spec/high-4670-4688` (ledger id MG-4707, spec folder `specs/4707-mg-4707-pause-paid-sends-on-save-failure`)

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4707, lead brief 2026-12-24: pause paid sends when saving fails, per CLAUDE.md Round 3 Studio 2.0 rules
("Pause potentially billable work on save failure"); MG-337 FR-007; also the workbench Approve and Audition after a
preview that was not saved (MG-329).

## Background (facts at 3fc1a5524d)

- The rule exists in one door only: the composer session refuses to start a provider run while
  `StudioDocument::criticalPersistenceAvailable()` is false (`src/gui/composer_session.cpp:596-602`, MG-833). The check
  reads the document's save tracker (`src/gui/document.cpp:445`, `ws::SaveTracker::criticalPersistenceAvailable`,
  `src/workspace/durability.cpp:164`).
- Generate > Compose with Claude (`src/gui/mainwindow.cpp:2157-2164`, then `composeWithProvider` at `:2208-2245`) checks the
  provider gate, private marks and consent, never the save state.
- The request journal refuses a new paid intent while saving fails (`src/workspace/request_journal.cpp:489-491`,
  `ws.journal.persistence`), but only with a tracker set through `RequestJournal::setSaveTracker`
  (`include/midigenesis/workspace/request_journal.h:200`). Nothing in `src/` calls it; the journals the studio makes
  (`src/gui/composer_tabs.h:31`, `src/gui/document.cpp:1644`) have no tracker, so the check never runs.
- The studio's other paid doors send through the verb transports (`src/gui/ai_verb_panel.cpp:631`,
  `src/gui/brief_editor.cpp:708`, `src/gui/ai_song_flow.cpp:259`; transports installed at
  `src/gui/api_verb_transport.h:55` and `src/gui/cli_verb_transport.h:56`) or the AI connection
  (`src/gui/ai_connection.cpp:525, 646`); none reads the save state.
- The Provider studio (`src/gui/provider_studio.cpp`) makes a real test call through the provider chain
  (`ProviderStudio::runProvider`, send at `:1359`) and sends a Claude batch (`ProviderStudio::sendBatch`, send at `:717`);
  neither reads the save state. Its mock test call (`runMock`, `:1233-1244`) sends nothing paid.
- The Claude Code route sends at `src/qt/cli_studio_route.cpp:793` and ignores whether its call record was written
  (`:842`, `appendLine` result dropped).
- The song factory refuses a send when the cell's record cannot be written (`src/ai/factory/factory_run.cpp:1325-1328`,
  "no record, no send") but drops the result of the `start` event append that comes just before the send (`:1330`;
  `appendEvent` returns false when the entry is not there, `src/ai/factory/factory_watch.cpp:263-270`).
- A read-only song folder is not a save failure today. The composer session's start checks only
  `criticalPersistenceAvailable()` (`src/gui/composer_session.cpp:595`, `src/gui/document.cpp:445`), and when an answer
  arrives in a read-only workspace `keepAnswerNow` returns "nothing durable here" and the run goes on
  (`composer_session.cpp:1255`), so the composer keeps sending paid requests whose answers cannot be stored
  (`:1206`, `persistsHere` at `:1407-1411` is false).
- Workbench: when a preview is computed but could not be saved as a candidate, the panel says
  "Not saved: ... Approval is not possible." (`src/gui/composer_workbench.cpp:503-504`), yet `refreshButtons`
  (`:681-693`) enables Approve and Audition from the preview alone. Audition then plays the unsaved preview (`:637-650`).

## Clarifications

### Session 2026-12-24

Autonomous run: each question is answered with a documented default (lead decision, reversible).

- Q: Which sends are "paid"? → A: Every send to the Claude API or through Claude Code (subscription use counts as
  billable work). (Research recheck 2026-12-25, lead decision, reversible:) Mock and local models follow the same check,
  because their answers could not be saved either; only the Provider studio's mock test call, which stores nothing, runs.
- Q: What is "saving fails"? → A: In the studio, the open song's save tracker says critical persistence is not
  available (the state the save badge shows). For the Claude Code route, also: its last call record could not be
  written. For the factory: the cell record or its start event could not be written.
- Q: Does a read-only song folder count as a save failure? → A (lead decision 2026-12-25, reversible): Yes. When the
  open song is attached but its workspace is read-only (an answer cannot be stored there), the "may paid work start"
  check says no, so every paid door, the composer session's start included, refuses with `persistence.paused` before
  the first send. If a workspace becomes read-only during a run, the next answer that cannot be stored stops the run
  before the next request (the answer in hand is kept in memory as today and nothing is resent). (Ruling 369,
  2026-12-25:) without a song folder nothing that may cost money is sent (FR-010).
- Q: Is a send already in flight cancelled when saving starts to fail? → A: No. The rule stops new sends; an answer in
  flight is kept and saved when saving works again, as the save-before-display rules say. No automatic resend.
- Q: How does a paused send end? → A: Refused before anything is sent, with code `persistence.paused` and a message that
  says saving is failing and to retry the save first (owner wording). Nothing is queued to send later, except the next
  request of a composer run the person started and has not stopped: it waits, says so, and goes on by itself once a
  save succeeds (FR-007).
- Q: One central check or one per door? → A: One check (the studio's "may start paid work" answer from the open song),
  asked by every studio door right before it sends, plus the journal tracker; the Claude Code route and the factory add
  their own record-write checks.
- Q: The song is open read-only in this window: what still goes? (MG-4650's ruling 483 lets what isn't paid per request go; FR-009 held
  everything.) → A (ruling 489, 2026-12-28): over the studio's AI connection, Check status, the connection test and a request that isn't
  paid go; a paid one is refused with MG-4650's sentence, which names the way out. Compose, the composer session and the AI song flow
  wait in a read-only song, also with a local model, because their answers belong in that song.
- Q: Does the new-song window ask for a song folder first? → A (ruling 488, 2026-12-28): no. It opens only while no song is open, so the
  question could never be met, and its answer has a place in the data folder. That place must be writable before anything is sent.
- Q: Does Compose with Claude ask for a song folder first? → A (2026-12-27, at the join; reversible, the lead's ruling is
  still open): No. Since MG-4802 every paid plan is stored in the plans folder before it is used, and since MG-4749 a
  composer run sends nothing whose answer has no stored place. So the answer has its place without a song folder, and
  Compose only asks whether saving works. The folder question, FR-011 and their tests are left out.
- Q: Where does the studio check live so that a new door cannot forget it? → A: In the layer every studio send passes:
  the verb transports and the provider chain the window builds take a "may start paid work" function from the open
  document, set when a song is opened or attached; a door without a document passes (no song folder). The composer
  session keeps its own earlier check (MG-833), widened by FR-009 to a read-only song folder (lead decision 2026-12-25).
- Q: Does a paused send count against the request limits or the cost record? → A: No. It is refused before consent,
  budget reservation and the journal intent, so nothing is reserved or counted.
- Q: Does the pause also cover the studio's Provider studio test call? → A: Yes when it would reach the Claude API (a
  real billable call); the mock test call is not paused.
- Q: Which Provider studio sends does that cover? → A (lead decision 2026-12-25, reversible; the batch send added by the
  outside review on the same reading): the real test call (`runProvider`) and the batch send (`sendBatch`), both
  through the same check, refused `persistence.paused` before the payload approval and consent steps; the mock test
  call is not paused. FR-008.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No paid request starts while the song cannot be saved (Priority: P1)

A person's disk fills (or the song folder becomes read-only) and saving starts failing. They press Compose with Claude,
Ask, Create or another AI door. Nothing is sent; the studio says saving is failing and to retry the save first. Once a
save succeeds, the same door sends normally.

**Why this priority**: an answer that cannot be saved is paid for and then lost; Round 3 forbids starting such work.

**Independent Test**: with a planted failing save (the test store refuses writes), each paid door refuses with
`persistence.paused` and the fake provider records zero requests; after the save recovers, one request is sent.

**Acceptance Scenarios**:

1. **Given** saving the open song fails, **When** the person uses Generate > Compose with Claude, **Then** nothing is
   sent (zero requests at the provider), and the status says saving is failing (owner wording).
2. **Given** saving fails, **When** the person sends from the AI panel (Ask or Create) over the API or over Claude Code,
   **Then** nothing is sent and the panel shows the same reason.
3. **Given** saving fails, **When** a studio path records a new paid request intent in the request journal, **Then**
   the journal refuses it with `ws.journal.persistence`.
4. **Given** saving failed and then a save succeeds, **When** the person sends again, **Then** the request is sent once.
5. **Given** saving fails and the Provider studio is set to a real provider, **When** the person runs the test call or
   sends a batch, **Then** nothing is sent and the Provider studio shows the pause reason; the mock test call still runs.

---

### User Story 2 - The Claude Code route and the factory stop when their own records fail (Priority: P1)

The Claude Code route stops sending after a call record could not be written; the factory stops before a send whose
start event could not be written.

**Why this priority**: these records are how usage and paid answers are accounted; sending on without them hides spend.

**Independent Test**: plant a failing call-record write (route) and a failing events append (factory); the next send is
refused with zero further requests.

**Acceptance Scenarios**:

1. **Given** the Claude Code route's last call record failed to write, **When** the next studio send is asked, **Then**
   it is refused `persistence.paused` before Claude Code is started, and says the call record could not be saved.
2. **Given** a factory run whose `start` event for a cell cannot be appended, **When** the cell would be sent, **Then** the
   run stops with a named code before the send, the record says why, and no request leaves.

---

### User Story 3 - The workbench never offers to approve or audition an unsaved preview (Priority: P2)

When a compared proposal's preview could not be saved as a candidate, Approve and Audition candidate are disabled and the
panel keeps saying why.

**Why this priority**: approval commits only the stored candidate (MG-329); offering a button that cannot work, or
playing music that cannot be approved, misleads the person.

**Independent Test**: plant a failing candidate save in the workbench; after Compare, both buttons are disabled.

**Acceptance Scenarios**:

1. **Given** a song folder whose candidate save fails, **When** the person compares a proposal, **Then** Approve and
   Audition candidate are disabled and the preview text says "Not saved: ... Approval is not possible."
2. **Given** a saved preview, **When** the person compares, **Then** both buttons are enabled as today.

### Edge Cases

- A song with no folder: requests that may cost money are not sent (FR-010); local, mock and offline
  work goes on.
- A song that is open read-only: paused like a failing save (FR-009); the reason says that the song is open read-only in this
  window and what to do (owner wording).
- Local LM Studio and mock providers: paused like the others while saving fails (their answers could not be saved either); the
  Provider studio's mock test call, which stores nothing, still runs. A read-only song alone doesn't hold Check status, the
  connection test and a request to a model on this computer over the studio's AI connection (MG-4650 FR-017, rulings 483 and 489). Compose, the composer session
  and the AI song flow wait there, also with a local model.
- The consent dialog is not shown when the send is paused (the pause comes first).
- A factory run from the command line has no studio song: only its own record checks apply.
- A save failure that clears between the check and the send: the send goes; the answer is saved by the normal path.
- A save failure that begins while a consent or payload window is open: the check is asked again after the last
  question, directly before the request leaves, and nothing leaves (FR-002, FR-008).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Generate > Compose with Claude MUST refuse before consent and before any request while the open song's
  saving fails. Given a planted failing save, When the person composes with Claude, Then the provider counts zero
  requests and the status shows the pause reason. Planted-fault test: removing the check turns the window compose case
  red (one request seen). The check is asked before every request of the job, the repair included. A held repair is not
  sent, and the person is told that the answer could not be used and that no repair was sent because the song is not
  being saved. Planted-fault test: saving fails between request 1 and its unusable answer; the provider counts 1.
- **FR-002**: Every studio paid door that sends through the API or Claude Code verb transports or the AI connection
  (AI panel, brief editor, AI song flow, AI connection) MUST ask the same check right before sending and refuse with
  `persistence.paused`. Given a planted failing save, When each door sends, Then zero requests leave. Planted-fault test:
  dropping the check from the transport layer turns the verb-transport case red. A command named in a refusal exists in the menus:
  `TestJourneyFollowups::commandsNamedInMessagesExist`. The check is asked again after the last
  question to the person, directly before the request leaves. Planted-fault test: saving fails while the consent or
  payload window is open; zero requests leave. Tests: `TestProviderStudio::savingFailsDuringConsentSendsNothing`,
  `TestVerbReplyKept::savingFailsDuringTheApiConsent`, `TestBatchControl::savingFailsDuringTheBatchConsent`; the held repair of the AI song
  flow: `TestAiSongFlow::repairWaitsWhileSavingFails`.
- **FR-003**: The studio's request journals MUST have the open song's save tracker set, so the journal refuses a new paid
  request intent with `ws.journal.persistence` while saving fails. Given a planted failing save, When an intent is recorded through the
  studio's journal, Then it is refused. Planted-fault test: not setting the tracker turns this case red.
- **FR-004**: The Claude Code route MUST refuse a send while the studio's check says saving fails, and after any call
  record that could not be written, until a later record write succeeds. Given a failed call-record write, When the
  next send is asked, Then it is refused before Claude Code starts. The unwritten record is
  kept in this window's memory and written first at the next send, so Claude Code is free again as soon as the folder can be written to; no
  restart is needed. The person reads the folder and this in one sentence (contract). A restart forgets the record; the reply itself is
  already stored.
  Planted-fault test: ignoring the call-record write result again turns the route case red. The last look directly before Claude Code starts asks about saving too.
  Test: `TestClaudeCliStudioRoute::unsavedCallRecordHoldsTheNextSend`.
- **FR-005**: The factory MUST stop before a send whose `start` event could not be appended, with code
  `factory.event_unsaved` (owner wording for its message). Given a planted failing events append, When a cell would be
  sent, Then the run stops and the sender records zero calls. The next `factory run` sends the cell: no attempt is
  recorded when nothing was sent (the attempt folder written for it is taken away; if it can't be, its record says
  refused, `sent` false, and the cell is left to `factory rerun`). Message (owner wording, draft): "The start of cell N
  could not be written to the events log, so this cell was not sent. Free the disk or fix the folder, then run again."
  Test: a pool of 2 cells, the start event of cell 1 fails, the next run sends exactly 2 requests. Planted-fault test:
  the append itself fails, not a switch in front of it; dropping its result again turns the factory case red; keeping
  the attempt gives 1 request.
- **FR-006**: The workbench MUST disable Approve and Audition candidate when the song is attached and the preview was
  not saved as a candidate. Given a planted failing candidate save, When the person compares, Then both buttons are
  disabled. Planted-fault test: enabling them from the preview alone again turns the workbench case red.
- **FR-007**: A refused send is never sent later by itself. Only a composer run that the person started and has not
  stopped waits: it shows that it waits, Cancel ends it with nothing sent, and after a save succeeds it goes on with the
  request that had not left; while it waits it says so ("Waiting: saving the song is failing, so the next AI request of
  this run waits. It goes on by itself once a save succeeds (Edit > Retry save); Cancel ends the run with nothing more sent.", owner wording,
  draft). When a save fails because the folder can't be written (`ws.store.permission`), or the song is open read-only,
  the run ends with the reason: "The song folder can't be written any more, so the run has ended. Nothing more was
  sent." No request that has left is sent again. Test for Cancel: `TestComposerSession::cancelWhileTheRunWaitsForASave`. Given a paused send outside a composer run and a later successful save, When no new action is taken,
  Then the provider counts zero requests. Planted-fault test: a retry-on-recovery hook turns this case red; treating
  read-only as "wait" again keeps a read-only run waiting (red).

- **FR-011** (judge 2026-12-26; **not built, see the clarification of 2026-12-27**): "Choose a folder..." MUST take only an empty folder, so the open, unsaved song is
  never replaced by a song already in that folder and that song is never written over. A folder that is not empty is
  refused with "Not sent: that folder is not empty, so this song was not saved there. Choose an empty folder; your song
  and the files in that folder are unchanged." (owner wording, draft). Given a folder that holds another song, When the
  person chooses it, Then nothing is sent, the open song is unchanged and the other song's file has the same bytes.
  Test: TestProviderStudio::folderWithAnotherSongIsRefused. Planted-fault test: dropping the empty-folder check turns it red.
- **FR-010** (ruling 369, 2026-12-25): A request that may cost money MUST NOT be sent while the open song has no song folder, because its
  answer would have no stored place. Requests to Claude cost money, and so does any AI on the internet. A model on this computer and the
  offline engines go on without a folder.
  - The person reads why, and three steps that end the wait: "Not sent: this song has no folder, so the answer could not be saved. Choose File >
    Save to keep the song in a project file, make a song folder with File > New song..., and open the project file there (File >
    Open...)." (owner wording, draft). Test that the three steps work: `TestJourneyFollowups::wayOutOfNoFolderWorks`.
  - Check status and a batch are held too (ruling 496, 2026-12-28): they follow ruling 369 without an exception. Tests:
    `TestProviderStudio::noFolderRealCheckSendsNothing`, `TestBatchControl::batchWithoutAFolderSendsNothing`.
  - Compose with Claude is not held, because its plan has a stored place of its own (clarification of 2026-12-27).
  - The new-song window is not held either (ruling 488, 2026-12-28). It opens only while no song is open, and its answer is kept in the data
    folder beside the songs. Before anything is sent it asks two things: whether saving works, and whether that place can be written. Ruling 488
    says "only" the place. What is built also asks whether saving works, as every other way does. That is stricter, never looser: it holds one
    case more, a song that was opened meanwhile and can't be saved. If the place can't be written, nothing is sent and the
    sentence names the place. Tests:
  `TestVerbReplyKept::newSongWithoutAPlaceForTheAnswer` (Claude Code), `TestVerbApiRouteFollowsLimits::newSongWithoutAPlaceForTheAnswer`
  (Claude API), `TestClaudeCliStudioRoute::newSongNeedsAPlaceForItsAnswer` (at Send and directly before the start); a send that goes:
  the "new song" rows of `TestVerbReplyKept::answersAreWhereTheQuestionSays`. The API side builds on MG-5231, which stores the answer
  before it is shown. Given no
  folder and a paid provider (fake), When a composer session runs or a Claude door sends, Then the provider counts 0.
  Test for Claude Code: `TestClaudeCliStudioRoute::noFolderHoldsTheStart`; the composer
  session's case is MG-4749's (a paid answer without a stored place is not asked for). Planted-fault test: the folder check returning
  no pause turns the Check status test and the Claude Code test red.

- **FR-008**: The Provider studio's real test call and its batch send MUST ask the same check before the payload
  approval and consent steps and refuse with `persistence.paused`, and again after the last question, directly before
  the request leaves; the mock test call is not paused. Given a planted
  failing save and a real provider (fake transport), When the person runs the test call or sends a batch, Then zero
  requests leave and the pause reason is shown. Planted-fault test: without the check the
  Provider studio cases turn red. Tests: `TestProviderStudio::realCheckWaitsWhileSavingFails`, `savingFailsDuringConsentSendsNothing`,
  `TestBatchControl::batchSendWaitsWhileSavingFails`, `savingFailsDuringTheBatchConsent`.

- **FR-009**: While the open song can only be read in this window, an answer could not be stored in it. So every paid send MUST be refused
  with `persistence.paused` before the first send, the start of a composer session included. A run whose song folder can't be written any
  more MUST stop before its next request. Given a song opened from a read-only folder and
  a counting fake provider, When the person starts a composer session with a provider (or uses any FR-001/FR-002/FR-008
  door), Then the fake counts zero requests and the pause reason is shown. Planted-fault test: letting a read-only song go on as if saving worked turns the
  read-only case of `test_composer_session` red (one request seen).
  MG-4650 also refuses paid requests of a read-only song. Where both would speak, the person reads MG-4650's sentence (`budget.song_read_only`),
  because it names the way out. Ruling 489 (2026-12-28) lets three things go in a read-only song: Check status, the connection test, and a
  request that isn't paid. The composer session, Compose and the AI song flow still wait there, also with a model on this computer,
  because their answers belong in the song. A song can turn read-only during a run only by its folder refusing writes; that is what the tests
  plant. Tests: `TestComposerSession::unwritableFolderEndsTheRun`, `TestMg4650SongLimits::readOnlyNothingPaid`,
  `readOnlyFreeGoes`, `readOnlyHeldConnection`; `TestMg4735OneCount::readOnlySongHoldsLocalWork` (the flow and Compose, local model).

### Key Entities

- **Paid work check**: the open song's answer to "may this request go now". Any request waits while saving fails or the song is read-only
  (FR-009 names what goes all the same). A request that may cost money also waits while the song has no folder (FR-010).
- **Pause refusal**: code `persistence.paused`, the door, and the reason (song save failing, no folder, or which record failed).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With saving planted to fail, or the song folder read-only, 100% of tested paid doors (FR-001, FR-002,
  FR-004, FR-005, FR-008, FR-009, FR-010) send zero requests.
- **SC-002**: After saving recovers, each door sends exactly one request per person action, none automatically; the only
  exception is a composer run the person started and has not stopped, which sends its waiting request once (FR-007) and
  nothing that had already left.
- **SC-003**: The workbench never shows Approve or Audition candidate enabled for an unsaved preview in tested cases.

## Assumptions

- The pause reason text and the factory message are new person-visible text: owner wording.
- No new setting: the rule is always on, as CLAUDE.md states it.
- Overlaps named for the lead, with what each keeps: MG-833 (composer session check, kept; same state and meaning, now also
  refusing a read-only song folder, FR-009), MG-4698 (factory events flushing and replay-cache failures, kept; this id only adds the start-event stop),
  MG-4647 (admit checks after Cancel, kept; the pause is one more refusal before admit), MG-4666 (explicit Send/Retry
  doors, kept; a paused door is retried only by the person's own Send/Retry).
- Sending rules: the pause never resends, queues or switches provider; a refused send is announced, never silently
  sent elsewhere (offline or another provider); nothing outbound is built, so no content leaves the machine.
- Evidence: the CTest output of the tests named in the FRs (part targeted run and the batch gate's run folder) and the
  planted-fault outcomes in the implementing commit messages.
