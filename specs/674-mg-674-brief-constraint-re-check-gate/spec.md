# Feature Specification: Brief-constraint re-check gate

**Feature Branch**: `feat/mg-674-755-checks-and-bench`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-674 (R6-017), preamble S1. Brief-constraint re-check gate. Why: theme T4; informs paper reasons C06-R2, C06-R4, C12-R4, C01-R3 (moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: revisions cannot silently undo satisfied constraints (C06-R2) and plan drift is visible (C01-R3). Acceptance: A revision that breaks a satisfied constraint is refused with the field named; a plan-vs-brief tempo conflict is reported; with no approval the brief value is kept; a scripted approver in the tests (flag set) gets the plan value and the decision is recorded; no step waits for a person. Failure: A breaking revision commits, or a plan tempo overrides the brief without the divergence notice Round 5 added (c6c4fc05)."

**Ledger scope**: Before committing a revision re-check every previously satisfied brief constraint (tempo, key, length, sections) with the adherence instrument; when an accepted plan's tempo or metre differs from the brief, record a visible conflict instead of replacing silently. The decision is an explicit, scriptable approval: the API field `acceptPlanValue` (CLI flag `--accept-plan-value <field>` on the studio song commands) accepts the plan value; without it the brief value is kept and the conflict is reported. The decision and its source are recorded in the revision and the run manifest. Acceptance: `ctest --preset windows-msvc-release -R "^(core\.r6_recheck_gate|core\.r6_plan_brief_conflict|core\.r6_plan_brief_scripted_approval)"` passes. Predecessor MG-668 (adherence instrument, pass).

## Clarifications

### Session 2026-12-05

- Q: How can a plan value override the brief? → A: Only through the explicit `acceptPlanValue` field or `--accept-plan-value` flag, recorded in the revision and manifest; the documented default for experiments is no flag (brief value kept, conflict reported) (FR-006, FR-007).
- Q: Is there an interactive prompt? → A: None in this feature; the GUI may offer the same choice later through the same field, and tests use a scripted approver (FR-008).
- Q: Are providers called? → A: None in tests; mock replies (FR-009).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A revision cannot silently undo a satisfied brief constraint (Priority: P1)

An agent or experiment runner revises a song (a critique round or any proposed revision) against a brief that states tempo, key, length and sections. Before the revision is committed, every brief constraint the song satisfied before the revision is measured again on the revised song with the adherence instrument. If the revision breaks one, the revision is refused and the refusal names the field(s).

**Why this priority**: C06-R2 says revisions do not undo satisfied constraints; today nothing checks it.

**Independent Test**: `core.r6_recheck_gate` builds a song that satisfies a brief, then revised copies that break exactly one field each (tempo, key, length, sections), and one that changes only notes inside the constraints.

**Acceptance Scenarios**:

1. **Given** a song that satisfies the brief's tempo, key, length and sections, **When** a revision changes the tempo outside the tolerance, **Then** the gate refuses with code `orch.recheck.broken` and the message and result name `tempo`.
2. **Given** the same song, **When** a revision moves the notes so that the realised key no longer matches, or drops bars, or changes a section's bar count, **Then** the gate refuses naming `key`, `length` or `sections` respectively.
3. **Given** a song that did NOT satisfy the brief's tempo before the revision, **When** the revision leaves the tempo unsatisfied, **Then** the gate does not refuse for `tempo` (only previously satisfied constraints are protected) and reports it as `unsatisfied_before`.
4. **Given** a revision that keeps every satisfied constraint, **When** the gate runs, **Then** it accepts and lists the re-checked fields.
5. **Given** a critique iteration run with a brief, **When** a round's candidate would break a satisfied constraint, **Then** the round is rejected (rolled back) with the reason naming the field, and the iteration result records the re-check of each round.

---

### User Story 2 - A plan-vs-brief tempo or metre conflict is visible and the brief wins by default (Priority: P1)

A planner (model or mock) proposes a plan whose tempo (or metre) differs from the brief. The conflict is reported (the Round 5 divergence notice) and, when nobody chose otherwise, the brief's value is kept in the plan that is adopted.

**Why this priority**: C01-R3 (plan drift visible); the failure line names a silent override.

**Independent Test**: `core.r6_plan_brief_conflict` with a scripted mock planner reply whose tempo differs from the brief.

**Acceptance Scenarios**:

1. **Given** a brief at 84 BPM and a mock plan reply at 140 BPM, **When** the reply is checked, **Then** a tempo conflict is reported with both values and the notice text, and the draft keeps 84 BPM.
2. **Given** that conflict and no approval value, **When** the conflicts are resolved and the plan is adopted, **Then** the adopted plan keeps 84 BPM and the recorded decision for `tempo` is `brief_kept` with source `default`.
3. **Given** an approval value naming a field that is not a conflict field (not `tempo` or `meter`), **When** the conflicts are resolved, **Then** the request is refused with code `orch.llmplan.accept_field` and nothing is adopted.

---

### User Story 3 - A scripted approver can take the plan value, and the decision is recorded (Priority: P1)

An experiment script sets the approval value for `tempo` (the API field `acceptPlanValue`). The adopted plan uses the plan's tempo, and the decision and its source are recorded in the adoption record of the revision and in a manifest-ready decision list. No step waits for a person.

**Why this priority**: The acceptance requires a scripted path and a recorded decision.

**Independent Test**: `core.r6_plan_brief_scripted_approval` in an in-memory workspace with a scripted mock planner.

**Acceptance Scenarios**:

1. **Given** the 84 vs 140 BPM conflict and `acceptPlanValue = [tempo]`, **When** the plan is adopted, **Then** the adopted plan uses 140 BPM, the metre (also in conflict, not named) keeps the brief's value, and the adoption record lists for each conflict field the decision (`plan_accepted` / `brief_kept`) and the source (`accept_plan_value` / `default`).
2. **Given** the same run, **When** the decision list is rendered for a run manifest, **Then** it holds the same decisions and sources as the adoption record (field, brief value, plan value, decision, source).
3. **Given** the whole flow, **When** it runs, **Then** it completes without any interactive prompt (scripted provider, scripted approval value).

### Edge Cases

- A brief that states none of tempo, key, length, sections: the gate has nothing to protect and accepts (listing no field).
- A field the brief states but the song before the revision did not satisfy: not protected (US1 scenario 3).
- A revision that fixes a previously unsatisfied field: accepted.
- Several fields broken at once: all are named, in the fixed order tempo, metre, key, length, sections.
- An approval value naming the same field twice is treated once; an empty list means no approval.
- The plan value itself malformed (not a number / not a metre): the brief value stays and the decision is `brief_kept` with source `invalid_plan_value`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The re-check MUST measure the brief's stated fields tempo, metre, key, length and sections on the song before and after a revision with the MG-668 adherence instrument (the same field rules and tolerances as its score check: tempo within 0.5 BPM, metre exact, key from the notes only, length within one bar, sections count and bars per section equal).
- **FR-002**: A field satisfied before and not after MUST make the gate refuse the revision with code `orch.recheck.broken`; the refusal MUST name every broken field.
- **FR-003**: Fields unsatisfied before the revision MUST NOT cause a refusal; the result lists each field as `kept` (satisfied before and after), `broken` (satisfied before, not after), `unsatisfied_before` (not satisfied before or after), `fixed` (not satisfied before, satisfied after) or `not_stated` (the brief does not state it).
- **FR-004**: The critique iteration MUST, when given a brief, run the re-check on each round's candidate before accepting it and reject a round that breaks a satisfied field, recording the re-check per round in its result.
- **FR-005**: A plan whose tempo or metre differs from the brief MUST be reported as a conflict (brief value, plan value, notice text); without approval the brief value MUST be kept.
- **FR-006**: The approval MUST be an explicit list of field names (`acceptPlanValue`; values `tempo`, `meter`); an unknown name MUST be refused with `orch.llmplan.accept_field`. The approval name `meter` is the Round 5 conflict field name (c6c4fc05); the re-check names the same musical field `metre`, as the MG-668 instrument does.
- **FR-007**: Each conflict MUST produce one decision {field, brief, plan, decision (`brief_kept` | `plan_accepted`), source (`default` | `accept_plan_value` | `invalid_plan_value`)}; the decisions MUST be recorded in the adoption record of the revision and be available as a JSON list for the run manifest.
- **FR-008**: No step of the gate or the approval MAY wait for a person; the tests use the mock provider and a scripted approval value.
- **FR-009**: The gate and the approval are part of the Qt-free core; offline; no provider contact in tests; records hold field names and values only (no prompt text, no credentials, no absolute paths). The refusals are core error codes; no CLI command and no CLI exit code is added in this feature.

### Key Entities

- **Brief targets**: the brief's stated tempo, metre, key, length (bars) and sections.
- **Re-check result**: per field the status before/after and the verdict; the list of broken fields.
- **Plan-brief decision**: field, brief value, plan value, decision, source.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Each of the 5 single-field breaks (tempo, metre via tempo-map change, key, length, sections) is refused naming exactly that field; a two-field break names both.
- **SC-002**: A revision that keeps every satisfied field is accepted (0 false refusals in the test set).
- **SC-003**: With no approval, the adopted plan keeps 100% of brief values in conflict; with `tempo` approved, exactly the tempo takes the plan value.
- **SC-004**: Adoption record and manifest list hold identical decisions for every conflict.
- **SC-005**: The three named tests pass with no interactive step.

## Assumptions

- "Revision" means a candidate change before it is committed: a critique-iteration round and any revision checked through the gate function; the gate is the check, callers refuse on it.
- The CLI flag `--accept-plan-value <field>` belongs to the studio song commands, which arrive with the headless song flow feature (MG-696, pending); this feature delivers the API field and the recorded decision that the flag will set (reversible lead decision).
- Metre in the brief is protected like tempo; metre is a conflict field as in Round 5 (`meter`).
- Offline only, zero outbound connections, 0 USD. Evidence: the three test logs under `.autonomy/evidence/MG-674/`.
