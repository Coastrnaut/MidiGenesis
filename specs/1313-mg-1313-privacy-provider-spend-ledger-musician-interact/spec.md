# Feature Specification: What a person sets for the AI roles holds in the run: offline, requests, length of an answer, total of the run

**Feature Branch**: builder's own (spec written on `spec/wave-b`)

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-1313: "set role answer length session output caps: main product exposes role length, tool turns and session total [fail: Settings stored but not applied to requests]"

## The fault in this version (read on 2026-12-23 at 420db9ac30, not run)

1. **A role that is saved as offline still asks the AI.** *View > Roles > Role settings* says after a choice of "offline": "Lead composer will use the native algorithms (offline)"
   (`src/orchestration/roles/role_configuration.cpp:158`). A run of the roles, in the Session tab or from "Compose with AI steps", reads only the roles whose tools are switched off, and leaves the offline ones out of that list
   (`src/gui/mainwindow.cpp:595-606`). The run then gives the connected AI to every role that may use one (`src/orchestration/coordinator.cpp:486-503`). So the part of the song that such a role works on is sent.
2. **Requests per task and output tokens per request are saved and never used.** The function that turns them into limits (`roleProviderBudget`, `role_configuration.cpp:196-201`) has no caller.
3. **The total of a run can't be set.** It is always 8,192 output tokens (`include/midigenesis/orchestration/coordinator.h:61`). "Compose with AI steps" announces up to 32 calls (`src/gui/ai_song_flow.cpp:496-504`), which leaves 256
   tokens for each. When the total is used up, the other roles run offline; only the run log says so (`coordinator.cpp:494-511`).

The row's wish for tool turns is built (MG-1593).

## Words

- **Output tokens**: what the AI writes; the provider counts and charges them. **Run limit**: the most that all answers of one run may use together.
- **Saved settings of a role**: what the person stored in Role settings for this song. A role without saved settings follows the run, as today.
- **Connection of the run**: the AI that the run was started with and that the person agreed to.

## Clarifications

### Session 2026-12-23

Unattended run: each question was answered with the careful default (lead's standing rule); all are reversible.

- Q: What does a run do with a role whose saved settings name another AI than the connection of the run? → A: The role runs offline, and the run says so before it starts. It is never sent to an AI that the person did not choose
  for it, and the run never switches the AI.
- Q: Does a role without saved settings become offline, because the form shows "offline" for it? → A: No. It follows the run, as today; the form gets a line that says so.
- Q: Do saved settings raise a limit of the run? → A: No. The lowest of all limits holds: the role's, the run's and the connection's.
- Q: Do the first values change? → A: No. 8,192 stays; a higher one would make a run dearer without a question.
- Q: Does the Session tab get a second field for the length of an answer? → A: No. That field exists in Role settings; it only has to work.
- Q: Is it certain that no other way starts a role with a real AI? → A: No. The command line was read at the places that create a session; the tools for assistants were not read one by one (Assumptions).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A role that is set to offline sends nothing (Priority: P1)

A person saves "offline" for the lead composer, then starts a run with the AI.

**Why this priority**: today music is sent although the window said that it would not be.

**Independent Test**: a stand-in for the AI records every request with its role; the setting is made in the Role settings window.

**Acceptance Scenarios**:

1. **Given** the lead composer is saved as offline, **When** a run with the AI starts from the Session tab or from "Compose with AI steps", **Then** no request carries that role, and the plan line names it as offline by the person's setting.
2. **Given** a role is saved with another AI than the connection of the run, **Then** it runs offline, and the message before the start names the role and the reason.
3. **Given** the saved settings can't be read, **Then** the run doesn't start with the AI, and the message says why. Nothing is sent.
4. **Given** no saved settings, **Then** the requests are those of today.
5. **Given** a role without saved settings, **Then** the form says: "Nothing is saved for this role. It follows the run."

### User Story 2 - Requests and length of an answer hold (Priority: P1)

**Why this priority**: they are limits on paid requests that a person set and that do nothing.

**Independent Test**: as in Story 1, with 2 requests and 512 output tokens for the bass specialist.

**Acceptance Scenarios**:

1. **Given** 2 requests and 512 output tokens, **When** the run comes to that role, **Then** it sends at most 2 requests, tool turns and second reviews included, and none asks for more than 512.
2. **Given** 2,000 output tokens and a connection that allows 1,500 per request, **Then** 1,500 holds.
3. **Given** 0 requests with an AI chosen, **Then** the role sends nothing and is named as in Story 1.

### User Story 3 - The total of a run can be set, and its end is told (Priority: P2)

**Why this priority**: it decides how much of a paid run comes from the AI.

**Independent Test**: a stand-in that uses its full allowance in each answer.

**Acceptance Scenarios**:

1. **Given** the Session tab and the step with the roles in "Compose with AI steps", **Then** both show a field "Output tokens for the whole run" with 8,192, and the message with the number of calls names it.
2. **Given** 20,000, **When** the run goes on, **Then** the counted sum never exceeds 20,000, and the usage line shows "/20000".
3. **Given** the limit is reached, **When** the run ends, **Then** the status names the roles that ran offline because of it; if it is not reached, no such sentence appears.
4. **Given** a stopped run, **When** it is resumed after a restart, **Then** its run limit and the saved settings that held at its start hold again. A record of an older version means 8,192 and no settings of roles.

### Edge Cases

- The person saves other settings while a run goes on: the run keeps those of its start; the next run takes the new ones.
- Run limit 0: nothing is sent, and the panel says before the start that all roles run offline.
- The provider reports no token counts: each answer counts with its full allowance, as today.
- All chosen roles are offline by setting: no consent question and no connection is needed; the run is announced as offline.
- A song without a project store: no settings can be saved, so the run follows today's rules.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A run MUST send no request for a role that is saved as offline, with 0 requests, or with another AI than the connection of the run, or whose tasks the person handed over to offline in this session, and MUST name each such role with its reason before the first request.
- **FR-002**: The saved number of requests and the saved output tokens per request MUST hold in every request of the role in a run, inside tool loops and second reviews too. The lowest of all limits holds.
- **FR-003**: Saved settings that can't be read MUST stop a run with the AI before anything is sent.
- **FR-004**: The Session tab and "Compose with AI steps" MUST offer the run limit (0 to 65,536, at first 8,192) with label, description and keyboard order, and name it before the start.
- **FR-005**: The final status MUST name the roles that ran offline because the run limit was used up. The log line of today stays.
- **FR-006**: The record of a stopped run MUST hold the run limit and the role settings of its start; resuming uses them.
- **FR-007**: Without saved settings and with the first value, every request MUST stay byte for byte as today. No text sent to an AI and no consent text changes.
- **FR-008**: Role settings MUST say when nothing is saved for the role, and that a new run takes the saved settings without "Apply". The guides MUST say what the settings do in a run, and what happens when the run limit is reached.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 requests carry a role that is saved as offline, in both ways to start a run.
- **SC-002**: With own values, no request and no sum exceeds them in a run of 32 calls.
- **SC-003**: With nothing saved and nothing changed, the recorded requests are identical to those of today.
- **SC-004**: Every role that ran offline against the choice of the run is named with its reason: by setting before the run, by the limit after it.

## Assumptions

- Other ways to a role, as far as they were checked on 2026-12-23, by reading and not by a run: `studio auto` refuses every provider but "offline" and "mock". At the places read in `studio song`, the album run, the plan editor and the
  actions on a selection, a session with its tasks is created and no role is started. A text search of the program's source found saved role settings used only in the studio's windows. The tools for assistants were not read one by one, so a way to
  a role there is not ruled out. SC-001 speaks of the two ways of this spec only.
- "Apply to unfinished tasks" in Role settings stays as it is; it concerns the tasks of a session, not a run.
- No command line starts such a run; the builder checks this against the parity map.
- Whether 8,192 is a good first value for "Compose with AI steps" is a question for the owner.
- Same places: MG-4103 and MG-4399 (what is kept of a stopped run, on main), MG-4324 (settings text), MG-1307 (cancel).
