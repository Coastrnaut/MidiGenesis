# Feature Specification: AI song creation flow

**Feature Branch**: `592-mg-592-ai-song-creation-flow`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-592 AI song creation flow: Brief, LLM plan, plan review, full-song generation through the roles and approval, in one guided flow from the start screen. Acceptance: Real-provider plan in the song session (closes the MG-466 divergence); every step saved before display. Preserve existing functionality and approved Round 3 decisions."

**Sequencing note**: built after MG-593 (LLM planning in song sessions), which the plan lists after this feature; MG-593 is the planning engine this flow uses (lead instruction 2026-12-01, recorded divergence). The start screen (MG-586), the Claude and local connection (MG-587..MG-589) and the connection status and fallback notice (MG-590) are built in parallel; this feature offers an entry point and a provider seam they plug into.

## Clarifications

### Session 2026-12-01

Answered autonomously with documented, reversible defaults (owner rule "work autonomously"); no owner approval claimed.

- Q: Where does the step guide live without adding a new dock? → A: As the first AI composer tab, "Compose with AI" (catalogued), because new docks would bypass the panel catalogue owned by MG-584; the existing panels stay where they are.
- Q: How can "real-provider plan" be demonstrated without real calls? → A: The flow sends through the same provider source the studio uses for real chains (a mock is injected at the seam and labelled mock); the real run is MG-606/MG-607 with the owner cap. Evidence never calls the mock run real.
- Q: When does generation use a provider? → A: When the approved plan came from the model, the composer session is started with provider use on (its own consent and budget rules apply); an offline-fallback plan generates offline.
- Q: What counts as the fallback announcement being shown? → A: The step tab's status line naming the reason, visible on screen, plus an MG-537 alert; only then is Continue offline enabled for the offline planner.
- Q: Does the flow store its own state? → A: No; the step is derived from the brief draft, the plan attempts and their adoption, and the composer session record, so there is a single authority for each step.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Compose a song with AI end to end (Priority: P1)

From the start screen the person chooses "Compose with AI". One guided path leads through five steps: write the brief, get the AI plan, review (and optionally edit) the plan, generate the full song through the roles, approve the changes. Each step names where the person is ("Step 3 of 5: Plan review") and what to do next.

**Why this priority**: the owner's Round 4 goal: one obvious path to an AI-generated song from the first screen.

**Independent Test**: in an offscreen studio over a real song workspace with a scripted mock provider (labelled mock), run the flow from the entry point to approval; each step's record exists in the workspace before the step's result is shown; the generated changes are approvable and one approval changes the song.

**Acceptance Scenarios**:

1. **Given** an open song and a connected model, **When** the person chooses Compose with AI, **Then** the AI composer opens on the "Compose with AI" step tab and the Brief tab is ready.
2. **Given** a brief, **When** the person asks AI for a plan, **Then** the brief is saved, the request recorded, the checked plan stored, and only then shown in the plan card and opened in the plan editor.
3. **Given** a reviewed plan, **When** the person approves it, **Then** the plan is saved as the person's plan, a song session is started from it, and generation through the roles begins from that plan.
4. **Given** finished generation, **When** the person views the changes, **Then** every staged change is listed for approval (stored before listed) and approving one changes the song by exactly one version.

---

### User Story 2 - AI unavailable: announced offline path (Priority: P1)

No model is connected, the request fails, or the model's plan is refused twice. The flow announces it in the step tab ("AI planning is not available: <reason>") and offers "Continue offline"; nothing switches silently.

**Independent Test**: with no provider, Ask AI for a plan stores nothing but the brief, shows the reason and the Continue offline button; continuing offline stores an offline-sourced proposal; generation then runs without any provider.

**Acceptance Scenarios**:

1. **Given** no connected model, **When** the person asks for a plan, **Then** the reason is announced (also to assistive technology) and no plan is made until the person chooses Continue offline.
2. **Given** an offline plan, **When** it is approved, **Then** generation runs with the built-in engines and says so.

---

### User Story 3 - Reopen continues where the saved work is (Priority: P2)

The person closes the studio after the plan was stored. On reopen, Compose with AI shows Step 3 with the stored plan; nothing is sent.

**Independent Test**: reopen the workspace; the flow's step equals the durable records (brief only -> step 2, proposal -> step 3, adopted -> step 4/5); provider call count 0.

### Edge Cases

- No song open: the flow says to open or create a song first; nothing is written.
- Brief empty or invalid (artist imitation): the brief is not saved and nothing is asked; the brief's own reason is shown.
- Edited plan that no longer validates as MGL: approval refused with reasons; nothing stored.
- The flow is busy (request in flight or generation running): other actions refused with a reason; Cancel step available.
- Cancel during the request: the provider is asked to cancel; the recorded request keeps an unknown outcome; nothing is resent.
- Restored composer session with open proposals: the existing replace prompt applies before a new generation replaces it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A single entry point "Compose with AI" opens the flow (for the start screen, menus and command palette); it shows the AI composer and the step tab.
- **FR-002**: The flow has five steps (Brief, AI plan, Plan review, Generate the song, Approve) shown as text with current, done and to-do states (not colour alone).
- **FR-003**: The brief MUST be saved before any plan is requested (brief save-before-dispatch rule).
- **FR-004**: The plan MUST come from the connected model through the song-session planner (MG-593); the stored proposal is shown only after it is stored.
- **FR-005**: The proposal MUST be shown in the existing plan card and opened in the existing plan editor for review and edits.
- **FR-006**: Approval MUST adopt the reviewed plan (saved plan, started session, plan approval) and start generation through the roles from the approved plan's MGL with the existing composer session; changes are staged and persisted before they are listed.
- **FR-007**: Approval of changes MUST use the existing composer Session view and Approvals tab; nothing is applied without the person.
- **FR-008**: When no model is connected, the request fails, or the plan is refused, the flow MUST announce the fallback with its reason (visible text and an assistive-technology notice) and offer Continue offline; the offline plan is made only on that choice.
- **FR-009**: The provider used by the flow MUST come from a replaceable source (seam for MG-587..MG-590); by default the composer session's provider with its consent handling.
- **FR-010**: On (re)open the step MUST be derived from the durable records; reopening never contacts a provider.
- **FR-011**: Every control of the step tab has an accessible name and a keyboard path; the step tab is part of the AI composer catalogue.
- **FR-012**: Existing panels, their behaviour and the composer session's legacy entry points (start from brief, start from MGL plan panel) remain unchanged.

### Non-functional Requirements

- **NFR-001**: Provider sends and role generation run off the GUI thread; stores happen on the GUI thread.
- **NFR-002**: Zero network in automated tests (scripted mocks labelled mock).
- **NFR-003**: Qt-free logic (step derivation, generation plan text) lives in the core.

### Non-goals

- The start screen itself (MG-586), connection setup (MG-587..MG-589), the persistent connection status (MG-590).
- New review or approval panels; contextual AI actions (MG-594); the AI activity view (MG-595).
- Real provider runs (MG-606/MG-607).

### Key Entities

- **Flow step**: derived from durable records (brief draft, plan attempt, adoption, composer session).
- **Generation plan**: the reviewed plan written back as MGL for the roles.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: From the entry point a person reaches a stored, reviewable AI plan in 3 actions (Compose with AI, Ask AI for a plan, review shown) given a brief.
- **SC-002**: 100% of steps (brief, plan request, plan, adoption, staged changes) are durable before their result is displayed.
- **SC-003**: 0 offline plans without an announced fallback; 0 provider contacts on reopen.
- **SC-004**: The song changes only through the person's approval (main unchanged until an approval).

## Assumptions

- MG-586 will call the flow's entry point from its "Compose with AI" button; until then the entry point is reachable from the AI composer's step tab.
- The composer session (MG-221/MG-330) is the role generation path for an MGL plan; the durable song session started at adoption records the plan's tasks and approval.
