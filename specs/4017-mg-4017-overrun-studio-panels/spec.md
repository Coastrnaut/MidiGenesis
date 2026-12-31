# Feature Specification: The input limit of a role and the estimate overruns in the studio window (MG-4017)

**Feature Branch**: `feat/mg-4017-studio-panels`

**Created**: 2026-12-31

**Status**: Draft

**Input**: MG-4017, split from MG-1375. The studio window shows which AI calls used more than was estimated before they were sent, and lets the person see and set the input limit of a role.

## Clarifications

### Session 2026-12-31

- Q (agent's default, reversible): Window or command? → A: The window. A role's other limits are set in Role settings and nowhere else, so the input limit gets its field there. No command option is added.
- Q (agent's default, reversible): What happens with a number above the highest limit? → A: The person can type it. Then the preview names the problem in the words that the program already has, and Save stays off. Changing the number silently to 64 would hide the limit.
- Q (agent's default, reversible): Where are the overruns shown? → A: In the table of recorded attempts of "Cost and tokens", in one column of its own at the end, with one sentence for the whole period under it. No second table.
- Q (agent's default, reversible): What does a call show that can't be compared? → A: "not known". It is never "no", because "no" would say that the estimate held.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Set how much input a role may use in one task (Priority: P1)

A person who lets a role use the musical tools sees that each further request sends the whole conversation again. In Role settings they
set the input limit of that role to 3 times its first request and save it for the song.

**Why this priority**: the limit of MG-1375 works in every tool loop, but until now nobody can set it. This is the way in for MG-1375 AC-1.

**Independent Test**: set the field in the panel, save, and read the saved settings of the role. Then a run with those settings stops the
role at the limit.

**Acceptance Scenarios**:

1. **Given** a role with an online provider, **When** the person sets the input limit to 3 and saves, **Then** the saved settings of that
   role hold 3, those of the other roles are unchanged, and the panel shows 3 when it is opened again.
2. **Given** the same panel, **When** the person types 65, **Then** the preview says that the limit must be 0 (no limit) or 1..64 times the
   first request, Save is off, and nothing is stored.
3. **Given** a role that uses the native algorithms (offline), **Then** the limit can't be set and is saved as 0.
4. **Given** a role with a saved limit of 3, **When** the person changes another setting and saves, **Then** the limit is still 3.
5. **Given** a limit of 3 saved in the panel, **When** a tool loop of that role runs, **Then** it stops before the request that would pass
   3 times the input of the first one.

### User Story 2 - See which calls used more than estimated (Priority: P1)

After a session the person opens "Cost and tokens" and sees which calls used more tokens than was set aside for them, and by how much.

**Why this priority**: a call that passes its estimate can break a limit. The figures are in the program, but only a command shows them.

**Independent Test**: a planted period with one call 30% over its estimate; the row and the sentence equal the figures of the command.

**Acceptance Scenarios**:

1. **Given** a call with an estimate of 1000 input tokens that used 1300, **Then** its row shows the estimate, what was used, 300 more and 30%.
2. **Given** a call within its estimate, **Then** its row says that it stayed within it.
3. **Given** a call that is still open, never left, or came back without a count, **Then** its row says "not known", never "no" or 0%.
4. **Given** the period, **Then** one sentence says how many of the comparable calls passed their estimate, for input and output apart, with
   the largest, the middle and the 95% value (for a single one its excess), and how many calls can't be compared. The figures equal those of `studio budget overruns`.
5. **Given** a period without a comparable call, **Then** the sentence says so and gives no percentage.

### Edge Cases

- A role whose saved provider is not set up on this computer: as today the panel names the missing provider and asks for a new choice;
  the saved limit stays as it is until the person saves.
- The person switches the provider to offline and back before saving: the typed limit comes back.
- A call without any estimate (0 tokens set aside) that used tokens: the excess is shown without a percentage.
- Input that was kept from earlier turns and set aside with the call belongs to its estimate.
- Reading the panel writes nothing and sends nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Role settings MUST show the input limit of the chosen role and let the person set it: 0 (no limit) or 1 to 64 times the input
  of the role's first request. The value MUST be stored for that role in this song, as MG-1375 stores and uses it.
- **FR-002**: A value outside these limits MUST be refused with the message that the program already has for it. The person MUST see it
  before saving, and nothing is stored. The panel MUST NOT change the typed number by itself.
- **FR-003**: With an offline role the field MUST be off, and the limit is saved as 0. Saving another setting MUST keep a saved limit.
- **FR-004**: The field MUST say in plain words what the limit does: the role stops before a request that would pass it, the answers
  that were already paid for stay, and the rest of the role's work is done offline. It MUST have a spoken name and be reached by keyboard.
- **FR-005**: Every recorded attempt in "Cost and tokens" MUST show, for input and output apart, if it used more than its estimate: estimate,
  used, the excess in tokens and in percent. A call within its estimate says so. A call that can't be compared says "not known".
- **FR-006**: Under the attempts one sentence MUST give the overruns of the period as in User Story 2, scenario 4. Its figures and the rule of
  what can be compared MUST be those of `studio budget overruns`, from the same code.
- **FR-007**: Showing the panels MUST write nothing and contact no provider. Consent, setting money aside before a send, no resend and no
  silent switch stay as they are.

### Key Entities

- **Input limit of a role**: MG-1375's multiple in the saved settings of a role.
- **Call against its estimate**: input and output each with estimate, used tokens and excess; only for calls that were sent, came to an end and
  reported their usage.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted period every figure in the panel equals the answer key and the report of the command, for input and output.
- **SC-002**: A limit of 3 set in the panel is read back as 3 from the saved settings, and a loop with those settings stops at the limit. 65
  stores nothing.
- **SC-003**: The two planted faults of the acceptance (the estimate read as what was used; a value outside the limits stored) make the
  test fail.
- **SC-004**: The number of stored events is the same before and after the panels were read, and 0 requests leave the computer.

## Traceability

- AC-1 → User Story 2, FR-005, FR-006, SC-001. AC-2 → User Story 1, FR-001 to FR-003, SC-002. Both under
  `backlog.cap_0089.ac04_studio_overrun_view`.

## Dependencies

- MG-1375 (open): the limit in the tool loop, its way from the saved settings into each run, and the overrun report.

## Assumptions

- The person sets the limit per role and song, like the other limits of the panel. There is no limit for all roles together.
- Reading the overruns of real paid sessions is done by a person and is no part of the tests.
