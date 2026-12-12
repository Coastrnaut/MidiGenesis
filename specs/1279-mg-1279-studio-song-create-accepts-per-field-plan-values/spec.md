# Feature Specification: `studio song create` accepts per-field plan values

**Feature Branch**: `feat/mg-1258-1280-plan`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1279. `studio song create` accepts `--accept-plan-value <field>`, takes the plan value for the named field only, and records the decision and its source. Nearest MG-674 (pass; scope names the flag), MG-696 (pass). AC-1: The flag takes the plan value for the named field only [pass: mock plan tempo differs from brief; --accept-plan-value tempo: plan tempo adopted, metre conflict keeps the brief value and is reported / fail: flag parsed but ignored, or a flag accepting every conflicting field]. AC-2: decision and source recorded in the revision and run manifest [pass: manifest names field=tempo, source=accept_plan_value / fail: no source, or memory only]. AC-3: unknown field refused with the field named [pass: --accept-plan-value key exits 2 naming key / fail: silent acceptance]. Owner FC-039: unstated tempo and metre are left out of the plan prompt; don't reintroduce them. Offline, mock provider only."

**Background**: MG-674 added the plan-versus-brief decision to the planner: a plan whose tempo or metre differs from the
brief keeps the brief value unless an explicit approval names the field, and the adoption record lists each decision with
its source. Its scope names the CLI flag `--accept-plan-value <field>` on the studio song commands, but the headless flow
of MG-696 (`studio song create`) never offered it: the review step always restores the brief's values and the adoption
records no decision. This feature adds the flag to that command.

## Clarifications

### Session 2026-12-12

Resolved by the lead agent under the autonomous-run rule (documented reversible defaults; no question was asked).

- Q: Does one flag take one field, or a list? → A: One field per flag; the flag can be repeated (FR-001).
- Q: Is the British spelling `metre` accepted as a field name? → A: No; the field names are the planner's `tempo` and
  `meter`, matched exactly, and any other name is refused naming it (Edge Cases, FR-002).
- Q: Where is the "run manifest" of this command? → A: The flow's durable run record on the draft branch plus the
  command result; no new file is written (Assumptions, FR-005).
- Q: What happens to a flag on a resumed flow whose plan is already adopted? → A: Refused with exit 2, nothing changed
  (FR-007).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD; the plan prompt is unchanged (owner FC-039) (FR-008, FR-009).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Take the plan's value for one named field (Priority: P1)

An experiment runner scripts `studio song create --brief brief.json --provider mock:<script> --until generate
--accept-plan-value tempo`. The brief says 84 BPM in 4/4; the mock plan says 140 BPM in 3/4. The generated draft uses
140 BPM (the plan's tempo, because the flag names tempo) and 4/4 (the brief's metre, because the flag does not name
metre). The result names both conflicts and what was decided for each.

**Why this priority**: AC-1; the flag is the scripted form of the person's per-field choice.

**Independent Test**: `core.studio_song_accept_plan_value` runs the command in-process on an in-memory song with a
scripted mock plan.

**Acceptance Scenarios**:

1. **Given** a brief at 84 BPM and 4/4 and a mock plan at 140 BPM and 3/4, **When** `song create --until generate
   --accept-plan-value tempo` runs, **Then** it exits 0, the generation plan and the draft head use 140 BPM and 4/4, and
   `result.plan.decisions` holds `tempo: plan_accepted (accept_plan_value)` and `meter: brief_kept (default)`.
2. **Given** the same brief and plan, **When** the command runs without the flag, **Then** the draft uses 84 BPM and 4/4
   and both decisions are `brief_kept (default)`.
3. **Given** the same brief and plan, **When** the flag is given twice (`--accept-plan-value tempo --accept-plan-value
   meter`), **Then** both plan values are taken, each recorded with source `accept_plan_value`; one flag never takes a
   field it does not name.
4. **Given** a plan that agrees with the brief on tempo, **When** `--accept-plan-value tempo` is given, **Then** nothing
   changes, no decision is recorded for tempo and the result warns that tempo had no conflict.

---

### User Story 2 - The decision and its source are durable (Priority: P1)

After the run, the decision and its source can be read back from the song: from the adoption record of the draft's
revision and from the flow's run record (the manifest `studio song status` and a resumed run read).

**Why this priority**: AC-2; a decision kept only in memory cannot be audited.

**Independent Test**: the same test reopens the song after the run and reads the adoption record and the flow record.

**Acceptance Scenarios**:

1. **Given** the run of US1 scenario 1, **When** the song's plan adoption record is read, **Then** it lists `tempo`
   with brief 84, plan 140, decision `plan_accepted`, source `accept_plan_value`, and `meter` with decision
   `brief_kept`, source `default`.
2. **Given** the same run, **When** the flow record is read (and `studio song status` is run), **Then** it holds the
   same decision list (field, brief, plan, decision, source).

---

### User Story 3 - An unknown field is refused, naming it (Priority: P1)

A runner mistypes the field: `--accept-plan-value key`. The command refuses before anything is saved or sent, names
`key`, and lists the fields that can be accepted (tempo, meter).

**Why this priority**: AC-3; a silently ignored flag would look like a decision that never happened.

**Independent Test**: the same test runs the command with `--accept-plan-value key` and checks exit 2, the code, the
message and that the song is unchanged.

**Acceptance Scenarios**:

1. **Given** any valid brief, **When** `song create --accept-plan-value key` runs, **Then** it exits 2 with code
   `studio.usage.accept_plan_value`, the message names `key` and the accepted fields, no draft branch is created and no
   provider is called.
2. **Given** a flow that already reached generate (its plan adopted), **When** it is resumed with a flag, **Then** it
   exits 2 with `studio.usage.accept_plan_value` saying the plan was already adopted with its recorded decisions; nothing
   changes.

### Edge Cases

- The flag with `--until brief` or `--until plan`: accepted and validated (unknown fields still refused) but no
  decision is made until the review step; `--until review` reports the decisions the generate step would record.
- A flow stopped at review (`--until review`) and resumed to generate: the flags of the resuming call decide when
  given (the review decisions are recomputed and the recorded ones replaced before adoption); without flags the
  recorded list is reused unchanged. Only a flow whose plan was already adopted refuses a flag (FR-007).
- Offline (no `--provider`): the built-in planner follows the brief, so there is normally no conflict; a named field
  then only warns "no conflict".
- A plan value that cannot be applied (malformed): the decision is `brief_kept` with source `invalid_plan_value`, as
  the planner defines it.
- The field name is matched exactly (`tempo`, `meter`); `metre` is refused like any other unknown name, naming it.
- FC-039 (owner): tempo and metre the brief does not state are not added to the plan prompt; this feature does not
  change the prompt.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio song create` MUST accept `--accept-plan-value FIELD`, repeatable; FIELD is `tempo` or `meter`.
- **FR-002**: Any other FIELD MUST be refused before anything is saved or sent: exit 2, code
  `studio.usage.accept_plan_value`, the message naming the field and the accepted fields.
- **FR-003**: At the review step, for each plan-versus-brief conflict, the reviewed plan MUST take the plan's value
  exactly when the flag names that field, and keep the brief's value otherwise.
- **FR-004**: At the generate step the plan MUST be adopted with those decisions so the song's adoption record lists,
  for every conflict, field, brief value, plan value, decision (`plan_accepted` / `brief_kept`) and source
  (`accept_plan_value` / `default` / `invalid_plan_value`).
- **FR-005**: The same decision list MUST be written to the flow's run record before the command returns and reported
  in `result.plan.decisions` (from review on) and by `studio song status`.
- **FR-006**: A named field without a conflict MUST change nothing and be reported as a warning.
- **FR-007**: Resuming a flow whose plan was already adopted with a flag MUST be refused (exit 2) and change nothing.
- **FR-008**: The plan prompt MUST stay unchanged (owner FC-039: unstated tempo and metre stay out of it).
- **FR-009**: Offline only in tests: the in-process mock provider; zero outbound connections, 0 USD.

### Key Entities

- **Conflict**: a field (tempo or meter) whose value in the plan differs from the value in the brief.
- **Plan value decision**: field, brief value, plan value, decision, source (the MG-674 record).
- **Flow run record**: the flow's durable record on its draft branch (the run manifest of `studio song create`).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With the flag naming tempo, the draft has the plan's tempo and the brief's metre (2 of 2 fields as chosen).
- **SC-002**: The decision for the named field reads `source = accept_plan_value` in both the adoption record and the
  run record after reopening the song.
- **SC-003**: An unknown field exits 2, names the field, and leaves 0 new branches and 0 provider calls.

## Assumptions

- "Run manifest" is the flow's durable run record and the command result; `studio song create` writes no other
  manifest file.
- Field names follow the planner's existing ones (`tempo`, `meter`).
- Reversible lead default: a late flag on an adopted flow is refused rather than ignored.
