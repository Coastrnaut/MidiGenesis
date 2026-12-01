# Feature Specification: MG-555 Guided workflow

**Feature Branch**: `worktree-agent-ad2e94b6b074f298b` (spec directory `555-mg-555-guided-workflow`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-555 Guided workflow: Test approval at each stage, rejection and resume. Acceptance: Main branch changes only when authorized; all decisions saved. Preserve existing functionality and approved Round 3 decisions."

**Context**: In guided mode every plan and every proposed change needs the musician's explicit approval
(AutoCreator section 6). The AI composer's Approvals tab (MG-454, docked by MG-465) is where the musician approves or
rejects plans and candidates. This journey drives that tab through a guided song session: plan approval, then
candidate rejection, a close and reopen, then candidate approval, an attempt to approve a candidate that became stale
(refused by the studio) and its rejection. The agent side (tasks that produce
candidates) is a scripted mock in the harness, labelled as such: no provider is involved. Results are scripted
automation of the UI, not a usability result.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. No owner blocker identified.

- Q: Where is "main" read from? → A: From the song workspace service of the open studio (branch main head token and song), not from the document's displayed song, so an approval made through the Approvals tab is seen even if a view lags; whether the studio's own song view follows the approval is reported as an observation.
- Q: How are decisions shown to be saved? → A: After the reopen, the session's decision events are read from the workspace database: subject, choice, actor and candidate for each, in order; the four expected decisions must all be present and by the person.
- Q: How is the scripted mock agent labelled and counted? → A: As steps with method `mock` and zero interactions, detail starting "MOCK agent (scripted, no provider)"; they are attempted steps (an agent failure is an error) but never user input.
- Q: What does the agent produce? → A: One added bass note per task in that task's bars, stored as a candidate through the product's ingestion and candidate storage, never written to main.
- Q: What happens when a candidate's base is no longer the head of main? → A: Observed while implementing: after one approval the other candidates prepared against the earlier head are listed as STALE and the studio refuses to approve them (AutoCreator section 5 allows refusal or a revalidated disjoint rebase). The journey records the attempt as an expected refusal (main unchanged, no decision stored) and the person then rejects that candidate.
- Q: How does the musician reach the Approvals tab? → A: View > Composer workbench, then the Approvals tab by pointer when it is in view, otherwise Ctrl+Tab in the AI composer tabs until it is shown (each press counted).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Approve the plan, then approve or reject each change (Priority: P1)

The musician opens the Approvals tab, approves the session's plan, then (after the scripted agent produced three
candidates) rejects one. The song's main branch changes only with the approval of a candidate.

**Independent Test**: Oracles read the main branch head before and after each step and the session's stored
decisions.

**Acceptance Scenarios**:

1. **Given** a guided session waiting for plan approval, **When** the musician approves the plan, **Then** the decision
   is saved and main is unchanged.
2. **Given** candidates waiting, **When** the agent produced them, **Then** main is unchanged.
3. **Given** a waiting candidate, **When** the musician rejects it, **Then** main is unchanged.
4. **Given** a waiting candidate after the reopen, **When** the musician approves it, **Then** main gets exactly one new
   version, and a candidate prepared against the earlier head is shown as stale; **When** the musician tries to approve
   it, **Then** the studio refuses (main unchanged, no decision stored) and the musician rejects it.

---

### User Story 2 - Resume later (Priority: P1)

The musician closes the studio with a candidate still waiting, reopens the song, finds the candidate still waiting in
the Approvals tab with all earlier decisions kept, and approves one.

**Independent Test**: After reopening, the stored decisions equal those before closing, the waiting candidate is listed,
and its approval adds one version to main.

### Edge Cases

- The Approvals tab is out of view in the AI composer tab row: the musician reaches it with the keyboard (counted).
- A decision is refused by the studio: the step fails with the studio's reason.
- An unexpected dialog or a network object fails the run.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Setup (untimed) MUST store a song on main and create a guided song session with a plan; the scripted mock
  agent MUST be the only producer of candidates and MUST be labelled MOCK in the report.
- **FR-002**: The journey MUST approve the plan and reject one candidate through the Approvals tab with real input, then
  after a close and reopen approve one candidate, attempt to approve the candidate that became stale (an expected refusal)
  and reject it.
- **FR-003**: Oracles MUST compare the main head before and after every step: unchanged after plan approval, mock agent
  work, rejections and the refused stale approval; exactly one new version after the candidate approval.
- **FR-004**: Oracles MUST read the session's stored decisions at the end: plan approve, candidate reject, candidate
  approve, candidate reject - all by the person, in order (the refused attempt stores no decision).
- **FR-005**: Acceptance records `main_only_when_authorized` and `decisions_saved` per run.

### Key Entities

- **Decision record**: subject (plan or patch), choice, actor, candidate (patches).

## Success Criteria *(mandatory)*

- **SC-001**: Both acceptance conditions met in every recorded run.
- **SC-002**: Main changes exactly once per run (the candidate approval) and never otherwise.
- **SC-003**: Four decisions stored per run; the two made before closing are still stored after the reopen.
- **SC-004**: Counts identical across runs; the checker accepts the record.

## Assumptions

- No in-app executor runs guided tasks offline on this build, so a scripted mock agent advances tasks and stores
  candidates through the same session and candidate services the product uses; it is never presented as a model.
- The guided session targets main (guided mode changes the target branch only through approvals).
- Non-goals: provider calls, plan editing journeys (MG-452 panel), participant studies.
