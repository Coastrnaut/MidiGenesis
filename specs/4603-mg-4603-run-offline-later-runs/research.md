# Research: MG-4603

- Decision: run on the choice. Rationale: the studio has no "run session" step, and the person's choice is explicit. Alternative: add
  a "run session" button (rejected: new UI text and a new flow beyond this fix).
- Decision: go through `launchAssignedTask`. Rationale: it already refuses done and in-progress tasks, stores the candidate and fails
  the task on error, so FR-003/FR-005 come from one place. Alternative: call the native engine directly from the panel (rejected:
  repeats the state rules).
- Decision: leave the handoff dialog to MG-2518. Rationale: its acceptance already asks for the launch step there.
