# Feature Specification: No paid request from records that can be read only in part

**Feature Branch**: `feat/mg-5313-events-read-whole`

**Created**: 2026-12-28

**Status**: Draft

**Input**: MG-5313: "When the records of a run, tool loop, campaign or plan can't be read whole, no paid request and no Resume, with the reason. Opening the song, Undo and everything without money stay lenient."

## Why

A song keeps a list of what happened to its AI requests: sent, answered, given up, paused, limited. The program reads this list before it sends
the next request. If the list breaks off in the middle (a damaged page, a disk error of a moment, another program that holds the file), the
program today takes the part that it got for the whole. A request that was sent then looks as if it had never been sent. Resume sends it
again, without the question about a second charge that the program asks otherwise.

Songs are often kept in a folder that a cloud program keeps in step. So another program touches the song file while the song is open.

This feature changes one thing: a list that broke off is no answer. Whoever lets a paid request go gets the reason instead, and
nothing is sent. Stopping, looking and working offline stay as they are.

## Clarifications

### Session 2026-12-28

Answered by the lead's order or by the recommended choice; each choice can be changed.

- Q: Does the rule hold for every reader of the list? → A: No. Only for those that decide about a request, a Resume, or a limit, pause or permission of a run. Opening, Undo, history, export and views read as before.
- Q: Does it hold for a model that doesn't charge? → A: Yes, for its requests and its Resume too. The run can't tell from half a list where it stands, and with damaged records it is refused today already. Work that sends nothing (offline generation, editing) goes on.
- Q: What happens to a run that is going on when a read breaks off? → A: It ends before the next request, is kept, and says why. It isn't tried again by itself.
- Q: Is a song that was put back from an older copy covered? → A: No. Such a copy is whole and looks healthy. It is out of scope and named as a known limit.
- Q: Does opening a song or a command check more of the file than before? → A: No. No new check of the whole file; only what is read for the decision is looked at.

After the outside reading of the same day (rulings of the lead):

- Q: May this rule refuse a stop? → A: Never. Cancel, Pause and "Save and close" are stored as today. Only the side that goes on asks: a start, a Resume, a request.
- Q: Does it hold for a plan that was made offline, or for a run without a model? → A: No, never, as far as the program knows it; see the next question (ruling 518). Not for its approval, its start, its steps or its Resume.
- Q: And when the program can't tell whether a saved run used a model? → A: Then it is treated as one with a model. That holds for a saved record that doesn't say it, too, and for a saved run without a record of its own.
- Q: Does "a model that doesn't charge" include the place where a role looks for its own records? → A: Yes. A list that breaks off is an error there too, because such a model must not send blindly either.
- Q: What if the entry with the permission can't be read when a change is about to be taken in? → A: Nothing is refused or lost. The change waits for the person, as with the permission "hold everything". The inbox names the unreadable records as the cause, not a permission of the person.
- Q: What may be stored before a refusal? → A: What the person wrote or decided just before: the brief, and the answer about an open request. The refusal means: no request and no new run.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Resume and the next request of a run (Priority: P1)

A person's AI run was interrupted after a request had left. The song's list can be read only in part. The person chooses Resume.

**Why this priority**: This is the only known way on which a paid request can go out twice without a question.

**Independent Test**: A made-up song with a recorded run whose last entries lie behind a damaged part; a stand-in provider counts what it gets.

**Acceptance Scenarios**:

1. **Given** a run whose "sent" entry lies in the part that can't be read, **When** the person looks for Resume or chooses it, **Then** nothing is sent, the run is kept and the reason is shown.
2. **Given** a run that is going on, **When** the list breaks off before its next request, **Then** that request isn't sent, the run ends and is kept, and the reason is shown.
3. **Given** the same song whose list can be read again, **When** the person chooses Resume, **Then** it goes on as it would have before: answered requests aren't sent again, and a request without an answer is asked about first.
4. **Given** a list that can be read whole, **When** a run starts, goes on or is resumed, **Then** nothing is different from today.
5. **Given** a run with a model that doesn't charge, **When** the list of the run's roles breaks off, **Then** the role sends nothing, no second place for its answers is made, and the run ends with the reason.

---

### User Story 2 - A new run or a new plan (Priority: P1)

The person starts a new AI run, or asks for a plan, in a song whose list of earlier requests can be read only in part.

**Why this priority**: The person isn't told that an earlier request may have been charged, and pays again.

**Independent Test**: The same made-up song; start a run, ask for a plan, start the approved plan.

**Acceptance Scenarios**:

1. **Given** a list that breaks off, **When** a run with a provider is started, **Then** it isn't started, and the sentence that is there today for unreadable records says so and offers the offline start.
2. **Given** a list that breaks off, **When** the person asks for a plan or tries a plan request again, **Then** nothing is recorded or sent, and the reason is shown.
3. **Given** an approved plan whose generation has already sent a request, and that entry can't be read, **When** the person looks for "Start generation" with a connected model, **Then** the button isn't offered, the reason stands in its place, and nothing is started.
4. **Given** a list that breaks off, **When** the person starts an offline generation, approves a plan that was made offline, or starts an approved plan without a connected model, **Then** it runs as before.
5. **Given** a song made from one sentence whose earlier request has no known outcome, and that entry can't be read, **When** the person starts again or sends the next step, **Then** nothing is sent, and the reason is shown.
6. **Given** a song made from one sentence whose text has arrived with errors, **When** the list breaks off before the request that would correct it, **Then** that request isn't sent, the text stays, and the line about the correction names the reason.

---

### User Story 3 - Limits, pause, permissions and campaigns (Priority: P2)

The person lowered a limit, asked for a pause or took back a permission, and that entry can't be read.

**Why this priority**: A request goes out against the person's last word. It costs once, not twice.

**Independent Test**: One made-up list per kind of entry, with the last entry behind the damaged part.

**Acceptance Scenarios**:

1. **Given** a pause that was asked for, **When** its entry can't be read, **Then** the run sends nothing more.
2. **Given** a later, lower limit, **When** that entry can't be read, **Then** the run's rules are "not known" and nothing that needs them is sent.
3. **Given** a campaign whose request entries break off, **When** it is run or continued, **Then** no step that asks a model is sent.
4. **Given** a permission that was taken back, **When** that entry can't be read and a change arrives, **Then** the change waits for the person's approval.

---

### User Story 4 - The song stays usable (Priority: P1)

**Why this priority**: The protection must not lock a person out of the song.

**Independent Test**: Open, undo, edit, save and export a made-up song whose list breaks off, before and after this feature.

**Acceptance Scenarios**:

1. **Given** a song that opens today although its list breaks off, **When** it is opened, **Then** it opens as before, with the same version and the same note about damage.
2. **Given** a song that is open and whose list then can't be read whole, **When** the person edits, undoes, saves or exports, **Then** each works as before.
3. **Given** a run in a song whose list of the run breaks off, **When** the person cancels it, pauses it or chooses "Save and close", **Then** the stop holds and is stored as before; when the list can be read again, a cancelled run isn't offered for Resume. Closing a request without an answer in a song made from one sentence works as before too.
4. **Given** the same song, **When** the person looks at the run controls or the "Next step" card, **Then** they show what can be read, as before.

### Edge Cases

- The read breaks off at the first entry: that is an error today already, and stays one.
- The reading fails once and works at the next try: the first try sends nothing; the next one goes on. Nothing about the failure is stored.
- The damaged part lies in the entries of another run or song part that isn't read for the decision: no effect.
- The list is whole, but the list of sessions, of a run's roles, of versions or of requests breaks off: the same rule, because the decision reads them too.
- A stop when the damaged part lies in the entries of a role and not of the run: the run can't be loaded at all then, today as well. The stop holds in the program, but it can't be stored, and the window says so, as today. **After a restart** the song doesn't know about the stop: the run counts as interrupted. As long as the records can't be read, Resume isn't offered. When they can be read again, Resume is offered, although the person had cancelled the run. Nothing is sent by itself; the person can cancel once more. This feature neither causes nor repairs that (MG-5318); the guide says it.
- A person changes a run's rules while its list breaks off: that is refused with the reason, because the new rules would get a number that is taken, and the list couldn't be read any more. The refusal comes before anything of the change is stored. When the list can be read again, the old rules hold, and the person has to make the change again. Cancel and Pause work.
- A run without a model was paused and the studio closed; then the list breaks off. The song keeps no record that this run used no model, so its Resume is refused with the reason. A new offline start works.
- Another program holds the song file for longer than the waiting time: an error today already; nothing is sent.
- A request is already on its way when a read breaks off: it isn't stopped; its answer is stored if the song can take it, and the run uses it, as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The program MUST be able to tell whether everything that it read for one decision was read to its end. A list that broke off counts as "not whole", with the reason. (US1-1)
- **FR-002**: When the records read for the decision aren't whole, no request to a model MUST be sent for a run, a role, a plan, a campaign, a variant, a retry or a song made from one sentence, and no Resume of a run with a model MUST be offered or carried out. It holds for a model that doesn't charge too. (US1-1, US1-2, US1-5, US2-1, US2-2, US2-3, US2-5, US2-6, US3-3)
- **FR-003**: The same MUST hold when the records of a pause, a cancel or a limit of the run aren't whole. When the record of a permission isn't whole, a change that arrives MUST wait for the person's approval, and the inbox MUST name the unreadable records as the cause. (US3-1, US3-2, US3-4)
- **FR-004**: FR-002 and FR-003 MUST hold for each place in the plan's list of deciding places. The list names every reader of the event list, and every other list (sessions, roles, versions, requests) from which a decision about a request is made, and says for each why it asks or doesn't. (US1 to US3)
- **FR-005**: The refusal MUST say that part of the song's records couldn't be read, and once, not twice, that nothing was sent; after an earlier request of the same work, that nothing more was sent. A refused change of a run's rules says that the rules stay as they are instead. Where the program has a sentence for unreadable records today, that sentence stays. When a button isn't offered for this reason, the reason MUST stand in its place. Looking whether a model is connected, only to show or hide that button, MUST NOT open a question, accept a model or count a request. (US1-1, US1-2, US2-1, US2-2, US2-3, US2-6)
- **FR-006**: The refusal MUST NOT change, repair or delete anything in the song, and it MUST NOT be stored. What the person wrote or decided just before stays stored. The run is kept; when the records can be read again, everything goes on as without the failure. (US1-3)
- **FR-007**: Nothing MUST be tried or sent again by itself after such a refusal. (US1-2)
- **FR-008**: Opening a song, Undo, editing, saving, export, history and views, the run controls among them, MUST NOT become stricter. (US4-1, US4-2, US4-4)
- **FR-009**: This rule MUST NOT refuse the approval or start of a plan that was made offline, nor the start, steps or Resume of a run that is known to use no model. (US2-4)
- **FR-010**: With records that are whole, the requests, their number, the questions and the stored records MUST be the same as before. (US1-4)
- **FR-011**: Messages and logs of a refusal MUST hold no song text, prompt, answer, key or account. (US1-1)
- **FR-012**: The guide MUST say what a person can do after such a refusal: try again; close other programs that use the song's folder; restore a backup as a new song. It MUST name the known limit about older copies, and say that a cancel that couldn't be saved has to be made again after a restart. Checked by reading, with the wording list.
- **FR-013**: An answer that has arrived MUST NOT be thrown away because a list breaks off after it. (US1-2, US2-6)
- **FR-014**: This rule MUST NOT refuse a stop: Cancel, Pause and "Save and close", and closing a request without an answer in a song made from one sentence. (US4-3)

### Key Entities

- **Event list**: the song's entries about sessions, roles, plans and requests, oldest first.
- **Deciding place**: a place in the program that reads records and then lets something go on: a request, a start, a Resume, or a change under a permission. A stop and a view aren't deciding places.
- **Not whole**: a list whose reading ended with an error after some of its entries.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With 60 entries and a damaged part in the middle, 0 requests reach the stand-in provider in each case of User Stories 1 to 3.
- **SC-002**: In the same cases with whole records, the stand-in provider gets the same number of requests as before this feature.
- **SC-003**: 100% of the made-up songs that open today open after this feature, with the same version shown.
- **SC-004**: Each refusal names the reason in the window or in the command's answer, in 100% of the cases of User Stories 1 to 3 that a person can reach.
- **SC-005**: After a refusal before anything was started (Resume, a new run, a plan, a song from one sentence) the song holds no new request, no new plan attempt and no new run, and nothing about the failed read. The brief that the person wrote and the decision that the person made may be there. A run that was going on stores that it ended, as today.
- **SC-006**: The evidence names for each deciding place the run on the old code in which its test failed. Where a test is green on the old code, the evidence says so.
- **SC-007**: In 100% of the made-up cases with a broken list of a run, Cancel, Pause and "Save and close" are stored, and an offline plan and an offline run start and end as before.

## Assumptions

- MG-5309 comes first. It makes the lists of budgets and of booked requests strict. This feature adds the other lists and doesn't change what MG-5309 decided.
- Tests use made-up songs and a stand-in provider. No live provider, no real song and no person's file is used.
- Deciding places that no window or command reaches today (campaigns, for example) get the rule too, and the evidence says that no person can reach them yet.
- New visible words are defaults that wait for the owner's yes. They are collected in one list outside the repository.

## Known limits and out of scope

- **An older copy of the song file.** When another program puts an older copy back, or loses the newest changes that lie in the file beside the song, the song is whole and looks healthy. Its list doesn't hold the later requests, and this feature doesn't notice it. The research part says what is kept outside the song today and what isn't. A record of runs outside the song is a feature of its own (MG-5315).
- **A program that writes into the song file while it is open.** It can damage the file in ways that no reading for one decision finds.
- **A check of the whole file during a run**, or before each paid command of the command line, isn't added.
- **A stop that can't be stored.** What happens after a restart stands under Edge Cases. Keeping such a stop is a feature of its own (MG-5318).
- Private marks of versions that can't be read (MG-5316) and the setting "tools off" of a role that can't be read (MG-5317) are features of their own; the research part says why.
- Repairing damaged records isn't part of this feature.
