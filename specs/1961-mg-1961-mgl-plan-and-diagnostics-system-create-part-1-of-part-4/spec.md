# Feature Specification: Staged fix of a refused plan

**Feature Branch**: `feat/r7-g050-mgl`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1961 (CAP-0408 split, artifact refused plan fix review). AC-4: "When a plan is refused with an announced
fix, the fix is applied as a staged proposal and kept for the person's review. Test ai.refused_plan_fix_staged [fail: The
fix is applied silently to the song.]"

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended option, recorded as a reversible lead decision.

- Q: Who may stage a fix? → A: Any actor (the system after a refusal, or the person), since staging changes no song; only the person adopts it (existing person-only repair).
- Q: Which fix is announced when the first error has no fix but a later one does? → A: The first error diagnostic, in the checker's order, that carries an offered fix; its first fix.
- Q: Is there a size limit on the staged text? → A: The same 64 KiB limit as a person's repair; a larger staged text is refused with `orch.llmplan.repair_text` and nothing is stored.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A refused plan's offered fix is staged for review, never applied to the song (Priority: P1)

The model's plan for a song session was refused, and the checker offers a fix for its first error (for example an
unknown engine name with a did-you-mean). Staging the fix produces the corrected plan text as a staged proposal: it is
recorded and shown to the person, the attempt stays refused, and the song does not change.

**Why this priority**: it is the whole acceptance criterion; the failure mode is a silent change of the song.

**Independent Test**: a scripted mock provider returns a plan with a misspelled engine twice (first reply and repair turn),
so the attempt is refused; staging its fix returns the corrected text and records one staged-fix event; the song's head
revision, tracks and notes are unchanged and the attempt is still refused.

**Acceptance Scenarios**:

1. **Given** a refused attempt whose kept plan has an offered fix, **When** the fix is staged, **Then** the corrected text
   (the offered edit applied to a copy) is returned and kept, an event records the attempt, the diagnostic code, the
   fix's rationale and the hashes of the refused and staged text, and the attempt's status is still refused.
2. **Given** the same, **When** the fix is staged, **Then** the song's head revision, track count and notes equal those
   before, and no request is sent.
3. **Given** a staged fix, **When** the person repairs the refused plan with the staged text, **Then** the existing
   person-only repair accepts it as a proposed plan (the person's own choice).

### User Story 2 - Nothing staged where nothing is offered (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a refused attempt whose kept plan has no offered fix, **When** staging is asked, **Then** it is refused
   with the stable code `orch.llmplan.no_fix` and nothing is stored.
2. **Given** an attempt that is not refused (proposed or unknown), **When** staging is asked, **Then** it is refused
   (`orch.llmplan.not_refused`, `orch.llmplan.unknown`) and nothing is stored.
3. **Given** a read-only workspace, **When** staging is asked, **Then** it is refused and nothing is stored.

### Edge Cases

- The fix is the first offered fix of the first error diagnostic, in the checker's order, that carries a fix; one fix per call.
- A staged text over 64 KiB is refused (`orch.llmplan.repair_text`).
- A staged text that still fails the checks is still kept for review; the staged-fix event records whether the staged
  text passes the same checks the person's repair applies (`passes`), so the person sees it before choosing.
- Staging twice records two events; the last staged text is the one returned each time (same input gives same output).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The planner MUST offer a call that stages the announced fix of a refused attempt: the first offered MGL fix
  of the first error diagnostic (checker order) that carries one, over the kept refused plan text; any actor may stage.
- **FR-002**: Staging MUST apply the fix to a copy of the text only, keep the staged text as a local draft and record one
  event `plan.llm.fix_staged` with attempt, code, rationale, `passes`, and the hashes of the refused and the staged text.
- **FR-003**: Staging MUST NOT change the song (head revision, tracks, notes), MUST NOT change the attempt's status
  (refused) and MUST NOT send anything.
- **FR-004**: The staged text MUST be returned for review; the song takes it only when the person repairs the refused plan
  with it through the existing person-only repair.
- **FR-005**: Staging MUST be refused with a stable code when the attempt is unknown, not refused, has no kept text, has no
  offered fix, or the workspace is read-only; nothing is stored then. Codes: `orch.llmplan.unknown`,
  `orch.llmplan.not_refused`, `orch.llmplan.no_fix` (no kept text, no offered fix, or the fix does not apply),
  `orch.llmplan.repair_text` (staged text over 64 KiB), `ws.service.read_only`.
- **FR-006**: No fix is applied to any plan or song without this call.
- **FR-007**: The CTest test `ai.refused_plan_fix_staged` MUST pass with scripted mock replies only and MUST catch the
  planted fault "the fix is applied silently to the song".

### Key Entities

- **Staged fix**: attempt id, diagnostic code, rationale, staged text, `passes`, hashes of refused and staged text.
- **Staged-fix event**: `plan.llm.fix_staged`, payload as above (text only by hash; the text is a local draft blob).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After staging, 0 new song revisions, 0 changed notes, attempt status refused, 1 staged-fix event.
- **SC-002**: The staged text differs from the refused text exactly by the offered edit.
- **SC-003**: Each refusal case of FR-005 yields its code and stores 0 events.
- **SC-004**: The planted fault makes `ai.refused_plan_fix_staged` fail.

## Assumptions

- "Announced fix" means a fix the checker offers with its diagnostic (MG-750 fixers); a refusal reason alone is not a fix.
- No studio command or MCP tool is added in this part; the planner call is the product capability, and later parts may
  surface it.
- Mock providers only; no provider is contacted.
