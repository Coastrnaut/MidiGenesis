# Feature Specification: After a run, check its calls and models against the frozen plan and registration

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1833 (ledger AC-2, CAP-0328 part 2, owner-start): "After a run it compares every recorded call's argv,
order and count in the run manifest with the frozen plan, and wire-log requested and served model ids and effort with
the registration. The timeout is checked from the recorded command line, since the wire log does not store it. A
mismatch marks not_run provenance_mismatch; records are read only." The ledger names no test for this item.

On main: the operator records each run step's call (program, configuration, arguments, exit) and the plan lists each
step's command line (MG-956/957); the evidence kit's fidelity check compares the requested, pinned and served model and
effort of each attempt record with the pins (MG-1044), and reads the wire log for timing; the freeze rule FZ-06 says
the command lines are compared with the frozen plan, but no check does that comparison and none gives the
`provenance_mismatch` verdict for a run.

Smallest testable reading (stated because the ledger text is short): a read-only evidence command run after a run
folder is complete, comparing (1) the run's recorded calls with the frozen plan's steps, (2) each wire-log call's
requested model, served model and effort (from the per-attempt records, or from a legacy paid-lane wire log) with the
registration, and (3) the timeout value on each recorded command line
with the registration's timeout. Any mismatch gives the verdict `not_run` with reason `provenance_mismatch` and lists
each mismatch. Proposed test name (the ledger gives none): `evidence.provenance_check`.

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: How is a timeout read from a command line? → A: The value after the `--timeout` argument (or in
  `--timeout=N`) of each recorded call; a call with no timeout argument is a mismatch, and two different values on one
  line is a mismatch.
- Q: What exit code does the check use? → A: 0 for pass; 5 for `not_run provenance_mismatch` (report written first);
  7 for malformed inputs (no report), matching the other evidence commands.
- Q: Are the expected exit codes of plan steps compared too? → A: Yes: a recorded exit that is not in the step's
  expected exits is a mismatch of kind `exit`.
- Q: Where is the report written? → A: Only to the `--out` file the caller names; nothing in the run folder changes.

### Session 2026-12-23

- Q: Which acceptance scenario proves the `exit` mismatch that SC-002 counts? → A: The independent reader's repair
  (reader aa4d, requirements.md R09): User Story 2 scenario 6 (a recorded exit not among the step's expected exits).
- Q: Which choices did the implementation make where this spec was silent? → A: Reversible defaults of the build
  agent: an empty wire log counts as missing (`not_checked`, never a pass); when the plan step has a `config`, a config
  difference is reported as kind `argv`; an argv mismatch names the first differing index (for example `argv[4]`).
- Q: Where do each call's requested model, served model and effort come from, since research found that wire logs do
  not carry `model_requested`, `model_served` or `effort`? → A: Research's answer through the lead (code at
  dbccf0228a): from the per-attempt records (`--attempt-records`: each line's `attempt_id` and its `context` with
  `model_requested`, `model_served` as a list and `effort`, the names kit fidelity reads), joined to the wire log by
  `attempt_id` or `request_id` (a kit or studio wire log carries no model or effort). A legacy paid-lane wire log (lines
  with `event`) gives the requested model as the dispatch line's `model` and the served model as the result line's
  `response_model`, joined by `id`; it has no effort, so the effort rule is not checked for it. A rule without a source
  is listed as not checked and never passes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A run that followed its plan passes (Priority: P1)

The research lead runs the check on a finished run folder. Every call matches the frozen plan in order and count, every
wire-log call used the registered model and effort, and every command line carries the registered timeout. The check
passes and changes nothing.

**Why this priority**: the check must not reject faithful runs.

**Independent Test**: a synthetic run folder that matches its plan and registration: verdict pass, every input file
byte-identical afterwards.

**Acceptance Scenarios**:

1. **Given** a matching run, **When** the check runs, **Then** the verdict is pass with the counts compared.
2. **Given** the check has run, **When** the inputs are compared with copies taken before, **Then** they are identical.

---

### User Story 2 - Any drift marks the run not run (Priority: P1)

A run whose calls, models, effort or timeout drifted from the plan is marked `not_run` with reason
`provenance_mismatch`, and the report names each difference, so it cannot be counted as evidence by mistake.

**Why this priority**: the acceptance item.

**Independent Test**: one planted drift per kind; each gives `not_run provenance_mismatch` naming that drift.

**Acceptance Scenarios**:

1. **Given** one call argument differs from the plan, **When** checked, **Then** the report names the step and the
   differing argument.
2. **Given** two calls swapped, **When** checked, **Then** the order mismatch is named.
3. **Given** one extra or one missing call, **When** checked, **Then** the count mismatch is named with both counts.
4. **Given** an attempt record whose served model differs from the registered model, **When** checked, **Then** that
   attempt and both model ids are named; the same for the requested model and for effort, and the same for a legacy
   paid-lane wire log's dispatch `model` and result `response_model`.
5. **Given** a command line whose timeout differs from the registration (or has none), **When** checked, **Then** the
   step and both values are named.
6. **Given** a recorded call whose exit is not among its plan step's expected exits, **When** checked, **Then** the
   report names the step, the expected exits and the recorded exit (kind `exit`).

### Edge Cases

- A wire log missing, or no source for the models or the effort (no attempt records and no legacy wire log; a legacy
  wire log has no effort): those rules are reported as not checked, and the verdict is `not_run` with reason
  `provenance_mismatch` (missing evidence is never a pass).
- An attempt record with no wire line of its `attempt_id` (or `request_id`): a mismatch of kind `wire_missing`.
- A call that failed, so that it has no served model (an empty `model_served` list, or a legacy call whose result line is
  missing or names no model): a mismatch of kind `call_failed` that names the call. The other calls are compared as usual.
- An unreadable or malformed input: refused with a typed error; no verdict is written.
- Secret-like values in a command line: never printed (shown as a placeholder), as in the existing evidence commands.
- Runs with mock models: checked the same; the registration says which model id is expected.
- Song kinds: not applicable (this checks experiment run records, not songs).
- The check never starts a program, sends a request or reads credentials.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The check MUST compare the run's recorded calls with the frozen plan's steps: same count, same order, and
  identical command lines (program, configuration and every argument), and each recorded exit within the step's
  expected exits.
- **FR-002**: The check MUST compare each call's requested model id, every served model id and effort with the
  registration, read from the per-attempt records' `context` (joined to the wire log by `attempt_id` or `request_id`)
  or, for a legacy paid-lane wire log, from its dispatch `model` and result `response_model` joined by `id`; a rule with
  no source is not checked.
- **FR-003**: The check MUST compare the timeout given on each recorded command line with the registration's timeout;
  a missing timeout is a mismatch.
- **FR-004**: Any mismatch, a missing wire log, or any rule not checked MUST give the verdict `not_run` with reason `provenance_mismatch`,
  listing every mismatch (kind, step or call, expected, found); otherwise the verdict is `pass`.
- **FR-005**: The check MUST only read its inputs and write only its own report; it MUST NOT start programs, contact a
  provider or read credentials, and MUST NOT print secret-like values.
- **FR-006**: Malformed inputs MUST be refused with a typed error and no report. A failed call is not a malformed input.
- **FR-007**: A failed call MUST be named in the report and MUST NOT hide the findings of the other calls (research,
  2026-12-25; before, one failed call refused the whole check and no report was written).

### Key Entities

- **Recorded call**: step number, program, configuration, arguments, exit.
- **Plan step**: step number, command line, expected exit.
- **Attempt record**: attempt id, requested model, served models, effort (from its `context`).
- **Wire-log line**: attempt id or request id (kit, studio); or, legacy, call id with dispatch model or result
  response model.
- **Registration**: model id, effort, timeout.
- **Provenance report**: verdict, reason, counts compared, mismatch list.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The matching fixture gives `pass`; all input files byte-identical afterwards.
- **SC-002**: 9 of 9 planted drifts (argument, order, extra call, missing call, exit, requested model, served model,
  effort, timeout) give
  `not_run provenance_mismatch`, each naming its own drift.
- **SC-003**: A fixture without a wire log gives `not_run provenance_mismatch` with the model rules marked not checked;
  a legacy wire log with matching models gives `not_run provenance_mismatch` with only `effort` not checked.
- **SC-004**: A run with one failed call and one other drift gives a report that names both, for attempt records and for a
  legacy wire log.

## Assumptions

- Fixtures are synthetic dev fixtures under the evidence test resources; no real run, holdout or paid record is read.
- The recorded calls are the run's attempt records of kind "call" (as the operator writes them), the frozen plan is
  the plan's step list, and the registration is the run's pinned model/effort/timeout record; the model and effort
  field names are those kit fidelity reads from the attempt records (confirmed by research, 2026-12-23).
- The ledger names no test for AC-2; `evidence.provenance_check` is proposed and needs a ledger wording note.
- Hooking the check into the run finish (so a run is marked automatically) is outside this item; the lead allocates a
  later id for it if wanted.
