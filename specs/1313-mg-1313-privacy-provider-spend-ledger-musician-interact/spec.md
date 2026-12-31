# Feature Specification: What a person sets for the AI roles holds in the run: offline, requests, length of an answer

**Feature Branch**: `feat/mg-1313-role-settings-hold`

**Created**: 2026-12-23, brought up to date on 2026-12-26

**Status**: Draft

**Input**: MG-1313: "set role answer length session output caps: main product exposes role length, tool turns and session total [fail: Settings stored but not applied to requests]"

**Scope (lead, 2026-12-24)**: the total of a run, its field and the sentence about its end are MG-4589. The row's wish for tool turns is built (MG-1593). This feature keeps the saved settings of the roles.

## The fault in this version (read, not run)

1. **A role that is saved as offline still asks the AI.** Role settings says after a choice of "offline" that the role will use the program's own algorithms. A run of the roles, in the Session tab or from "Compose with AI steps", reads only the
   roles whose tools are switched off. It then gives the connected AI to every role that may use one, so the part of the song that such a role works on is sent, and may be paid for.
2. **Requests and output tokens are saved and never used.** Nothing in a run reads them.

## Words

- **Output tokens**: what the AI writes; the provider counts and charges them.
- **Saved settings of a role**: what the person stored in Role settings for this song. A role without saved settings follows the run, as before.
- **Connection of the run**: the AI, with its address and model, that the run was started with and that the person agreed to.
- **Offline role**: the program's own algorithms do its work; nothing is sent for it.

## Clarifications

### Session 2026-12-23

Unattended run: each question was answered with the careful default (lead's standing rule); all are reversible.

- Q: What does a run do with a role whose saved settings name another AI than the connection of the run? → A: The role runs offline, and the run says so before it starts. It is never sent to an AI that the person did not choose for it, and
  the run never switches the AI.
- Q: Does a role without saved settings become offline, because the form shows "offline" for it? → A: No. It follows the run; the form gets a line that says so.
- Q: Do saved settings raise a limit of the run? → A: No. The lowest of the role's, the run's and the connection's limit holds.
- Q: Is it certain that no other way starts a role with a real AI? → A: No (Assumptions).

### Session 2026-12-26

- Q: Which AI counts as another one? → A: Another kind, address or model. A newer model of the same provider counts, too. That is careful with money; FR-009 has the text.
- Q: Does a resumed run start counting a role's requests anew? → A: No. Requests that were sent before the stop count (FR-002).
- Q: What if the person agrees, after a crash, to ask again for an answer that was lost? → A: That repeat is the person's own decision at that moment and is sent. It takes the place of the lost request and isn't counted a second time.
- Q: Where are the offline roles kept? → A: In the one list of the session record that MG-4735 made (FR-006).

### Session 2026-12-31 (taken over onto today's main)

- Q: When are the settings read? → A: Before any question of a start: the one about an answer that is not saved, the place for paid answers and the consent. The connection is compared before the consent question, so a run in which
  nobody would ask puts none.
- Q: What counts after a stop, when the saved number or length has changed since? → A: Every request of the role in this run, whichever settings it was sent with. Stored answers are used; a request that has changed is asked about
  first (MG-4765) and never sent by itself.
- Q: Are the roles of a run named after reopening when all of them were offline by setting? → A: Yes, in the same list.
- Raising a role's own first value with a longer saved answer stays with MG-1374: three steps cap their request at 400 or 600 tokens themselves.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A role that is set to offline sends nothing (Priority: P1)

A person saves "offline" for the lead composer, then starts a run with the AI.

**Why this priority**: music is sent, and may be paid for, although the window said that it would not be.

**Independent Test**: a stand-in for the AI records every request with its role; the setting is made in the Role settings window.

**Acceptance Scenarios**:

1. **Given** the lead composer is saved as offline, **When** a run with the AI starts from the Session tab or from "Compose with AI steps", **Then** no request carries that role, and the status names it as offline by the person's setting before the first request.
2. **Given** a role is saved with another AI than the connection of the run, **Then** it runs offline, and the status before the first request names the role and the reason.
3. **Given** the saved settings can't be read, **Then** the run doesn't start with the AI, and the message says why. Nothing is sent.
4. **Given** no saved settings, **Then** the requests are those of before.
5. **Given** a role without saved settings, **Then** the form says that nothing is saved for this role and that it follows the run.
6. **Given** a role whose tasks the person handed over to offline in this session, **Then** it sends nothing in a later run of the session either.
7. **Given** a run with offline roles has ended, **When** the song is opened again, **Then** these roles and their reason are still named.

---

### User Story 2 - Requests and length of an answer hold (Priority: P1)

**Why this priority**: they are limits on paid requests that a person set and that do nothing.

**Independent Test**: as in Story 1, with 2 requests and 512 output tokens for the bass specialist.

**Acceptance Scenarios**:

1. **Given** 2 requests and 512 output tokens, and tool work that would take 5 turns, **When** the run comes to that role, **Then** it sends at most 2 requests, tool turns and second reviews included, none asks for more than 512, and the
   program's own algorithms finish the bass.
2. **Given** 2,000 output tokens and a connection that allows 1,500 per request, **Then** 1,500 holds.
3. **Given** 0 requests with an AI chosen, **Then** the role sends nothing and is named as in Story 1.
4. **Given** a role with 2 saved requests sent 1 before the run was stopped, **When** the run is resumed, **Then** it sends at most 1 more.

### Edge Cases

- The person saves other settings while a run goes on: the run keeps those of its start; the next run takes the new ones.
- The person saves stricter settings between a stop and the resume: the stricter of both hold.
- All chosen roles are offline by setting: no consent question is asked, nothing is sent, and the run is announced as offline. A resumed run in which that is so by now ends
  offline as well; what its roles answered before the stop is used (FR-010). If the AI of the run can't be used at all, the resume is refused and the run is kept, as MG-4765 says.
- A record of an older version holds no settings of roles: the settings of now hold for the rest of the run.
- **A run with an offline role in an older program.** Such a program doesn't know the settings and would ask the AI for a role that is offline. So the record of a run
  that holds an offline role has a name of its own (`mg.composer.resume/2`), which an older program doesn't know: it refuses to resume the run, and nothing is sent or paid. This program reads both names. The record of a run without an offline role keeps the
  old name and can be resumed there. **Limit**: there the saved number of requests and the saved length of an answer don't hold; the run's own limit of requests does.
- A record whose role settings can't be read isn't offered for resuming.
- A song without a folder: no settings can be saved, so the run follows the rules of before.
- The full disk: MG-4749 decides whether a run starts when its record can't be stored.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A run MUST send no request for a role that is saved as offline, with 0 requests, or with another AI than the connection of the run, or whose tasks the person handed over to offline in this session. It MUST name each such role with its reason before the first request.
- **FR-002**: The saved number of requests and the saved output tokens per request MUST hold in every request of the role in a run, inside tool work and second reviews too. The lowest of all limits holds. After a stop and a resume, requests that the role had already sent MUST count against its number.
- **FR-003**: Saved settings that can't be read MUST stop a run with the AI before anything is sent and before the consent question.
- **FR-004**, **FR-005**: moved to MG-4589 (the total of a run and the sentence about its end).
- **FR-006**: The record of a stopped run MUST hold the role settings of its start, and resuming uses them. The roles that were offline by setting and their reason MUST be in the session record's list of offline roles from MG-4735; there is no second list. A role whose answer from before the stop was used (FR-010) isn't in it, because it was not done offline.
- **FR-007**: Without saved settings every request MUST stay byte for byte as before. No text sent to an AI and no consent text changes.
- **FR-008**: Role settings MUST say when nothing is saved for the role, and that a new run takes the saved settings. The guide MUST say what the settings do in a run. When a person chooses an AI for a role whose number of requests is 0, the form MUST offer 4.
- **FR-009**: When both models have a name and the names differ, the reason MUST be: "saved for MODEL; this run uses OTHER. Choose the AI again in Role settings to use it." (research, 2026-12-25). In every other case of another AI it is "saved with another AI".
- **FR-010**: On Resume, the answer that a role gave before the stop MUST be used, also when the role is offline by its settings by now or saved for another model than the one chosen now, whatever the request would be now. Nothing new is sent for it.
  The window MUST say before the first request that these answers are used, and at the end that they were used, with "paid" when the run's model charges. A run MUST NOT end as done while a complete answer of such a role could not be taken up; the window then says so and Resume stays.
  An answer that was read and judged unusable is named as in every run. Of an unfinished tool conversation the changes that the AI had already proposed are used, and the program's own algorithms finish the role; that is no open work.

### Key Entities

- **Role settings of a run**: for each role: offline or not and why, the number of requests, the output tokens of one answer. Fixed when the run starts and kept with its record.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 requests carry a role that is saved as offline, in both ways to start a run.
- **SC-002**: With own values, 0 requests of a role exceed its saved number or length, stops and resumes included.
- **SC-003**: With nothing saved, the recorded requests are identical to those of before.
- **SC-004**: 100 % of the roles that ran offline by setting are named with a reason before the first request and after the song is opened again.

## Assumptions

- **Order of joining**: MG-4735, MG-4749, MG-1313, MG-1374, MG-4589. MG-1374 lets a saved length replace a role's own first value, also a larger one, through a mark beside the number. This feature hands only the number to the run. A plain merge of both drops
  the mark without a conflict: MG-1374 has to carry it through the role settings of a run and test 4,096 saved, 1,024 as first value and 8,192 as the connection's limit: 4,096 must be sent.
- Other ways to a role, as far as they were checked on 2026-12-23, by reading and not by a run: the automatic command of the command line refuses every provider but the offline and the test one. The other places that create a session start no
  role. The tools for assistants were not read one by one, so a way to a role there is not ruled out. SC-001 speaks of the two ways of this spec only.
- "Apply to unfinished tasks" in Role settings stays as it is; it concerns the tasks of a session, not a run.
- MG-4735 counts the requests of a window and MG-4749 stops a run; neither reads the settings of a role.
