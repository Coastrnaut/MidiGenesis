# Feature Specification: MG-128 End-to-end hybrid composition

**Feature Branch**: `main` (spec directory `128-mg-128-end-to-end-hybrid-composition`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-128 End-to-end hybrid composition: Run configured local planner plus approved optional neural backend, compare to algorithmic baseline. Acceptance: Actual model identity and runtime recorded; offline fallback validated; missing model remains blocked not claimed."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Which model? → A: None: no model is approved or configured, so the feature is blocked; the offline fallback is validated.

### Session 2026-11-30

- Note: round-2 scope (MG-138) removed the optional neural backend; the "hybrid" path is now the LLM
  planner (structured plan with bounded repair and offline fallback, MG-173/178) composed by the offline
  engine, compared with the algorithmic baseline for the same brief and seed.
- Note: real evidence was recorded with the owner's local model on 2026-11-30. Owner approvals given in chat
  that day: run MG-128 with the local model; model `qwen/qwen3.8-27b` loaded in LM Studio at
  `http://127.0.0.1:1234` (OpenAI-compatible); license apache-2.0 on the official Hugging Face card
  `Qwen/Qwen3.8-27B` (verified by the lead); loopback calls only, no remote host, no API keys, no Claude
  calls, no downloads. Result: model identity and runtime recorded; all three plans were schema-valid but
  rejected semantically (invented engine ids), so every brief fell back offline (evidence:
  `.autonomy/evidence/MG-128/real-run/20261130T180734Z/`). The earlier "no model, blocked" answer is superseded.
- Note: the finding of that run (engine ids never listed to the model) was fixed under MG-173 (amendment
  2026-11-30, engine catalogue: allowed ids per role in the prompt, engine enum in the schema, repair turn naming
  the bad id and the valid ids). The real run was repeated with the same model, briefs and settings after the fix;
  the earlier run stays as the "before" evidence (see `tasks.md` T008 for the "after" evidence path).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - End-to-end hybrid composition (Priority: P1)

A hybrid composition uses an approved local model for planning/phrases with algorithmic fallback.

**Why this priority**: Release-readiness requirement.

**Independent Test**: Fallback validated by test_llm_client offlineFallback, test_ai and cli.prompt; real model run blocked.

**Acceptance Scenarios**:

1. **Given** no endpoint configured, **When** a prompt composition runs, **Then** the algorithmic planner is used and labelled

### Edge Cases

- Failures report a typed error and never leave partial output in place of earlier valid output.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Actual model identity and runtime MUST be recorded for a real run.
- **FR-002**: The offline fallback MUST work.
- **FR-003**: A missing model MUST be reported as blocked.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Fallback verified; real run blocked.

## Assumptions

- Measurements and checks run on the reference Windows 11 x64 host; other environments are reported as not tested.
