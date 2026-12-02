# Feature Specification: MG-556 Collaborative workflow

**Feature Branch**: `worktree-agent-ad2e94b6b074f298b` (spec directory `556-mg-556-collaborative-workflow`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-556 Collaborative workflow: Test milestone-based draft generation with partial approval. Acceptance: Draft persists and main remains protected. Preserve existing functionality and approved Round 3 decisions."

**Context**: In collaborative mode the musician approves the plan and milestones; agents work safely on an isolated
draft branch within that policy, and main changes only by the musician's explicit merge after every milestone is
approved (AutoCreator section 6). This journey drives the AI composer's Run policy and Approvals tabs: approve the plan,
choose collaborative with suggested milestones, approve the first milestone after the agent finishes it, let the
agent stage results on the draft, close and reopen, and approve only part of the remaining milestones. The agent side
is a scripted MOCK in the harness (no provider), labelled as such. Results are scripted automation of the UI, not a
usability result.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. No owner blocker identified.

- Q: How is "main remains protected" observed? → A: Main's head token and version count, read from the workspace service, are identical at every check from the start of the timed part to the end, including after the reopen.
- Q: How is "draft persists" observed? → A: Before closing, the draft's head token and the session's staged results (task, candidate, draft version) are recorded; after reopening they are read again from the workspace database and must be identical; the draft must hold one version per staged result above its starting version.
- Q: Which milestones? → A: The studio's own suggestion in the Run policy tab (Suggest milestones), applied as shown; the journey approves the first two milestones in order and leaves the rest unapproved (partial approval).
- Q: What does the MOCK agent do per milestone? → A: Finishes the milestone's non-musical tasks, and for bass tasks stores one candidate and stages it through the product's collaborative staging (auto-staged when its base is the draft head); labelled "MOCK agent (scripted, no provider)".
- Q: Is a merge into main attempted? → A: No; with milestones left unapproved the studio would refuse it, and no merge control is reachable in the shell for collaborative sessions on this build; protection is shown by main never changing.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Milestones with partial approval (Priority: P1)

The musician approves the plan, chooses collaborative with the suggested milestones and applies it, approves the first
milestone when its work is done, and later approves the second milestone but not the rest.

**Independent Test**: Oracles read main and the draft from the workspace after every step; main never changes; the
milestone states follow the decisions.

### User Story 2 - The draft persists (Priority: P1)

Results staged on the draft survive a close and reopen: the draft head and its staged results are identical after the
reopen, and the musician can continue reviewing.

**Independent Test**: The draft head and the list of staged results are read before closing and after reopening and
compared.

### Edge Cases

- A tab is out of view in the AI composer tab row: reached with Ctrl+Tab (counted).
- A milestone decision is refused: the step fails with the studio's reason.
- An unexpected dialog or a network object fails the run.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Setup (untimed) MUST store a song on main, create a draft branch from main and a collaborative session on
  that draft with a plan.
- **FR-002**: The journey MUST approve the plan (Approvals tab), choose collaborative with the suggested milestones and
  apply (Run policy tab), approve the first milestone after the MOCK agent finished its tasks, and approve the second
  milestone after the reopen while leaving the later milestones unapproved.
- **FR-003**: The MOCK agent MUST stage results on the draft only through the product's collaborative staging and be
  labelled MOCK.
- **FR-004**: Oracles MUST check after every step that main's version is unchanged, and that the draft gained one
  version per staged result.
- **FR-005**: Oracles MUST check that the draft head and the staged results are identical before closing and after
  reopening.
- **FR-006**: Acceptance records `draft_persists` and `main_protected` per run.

### Key Entities

- **Milestone**: name, tasks, state (locked, open, review, approved).
- **Staged result**: task, candidate, draft version.

## Success Criteria *(mandatory)*

- **SC-001**: Both acceptance conditions met in every recorded run.
- **SC-002**: Main's version is identical at every check of every run.
- **SC-003**: Two milestones approved and at least one left unapproved at the end of every run (partial approval).
- **SC-004**: Counts identical across runs; the checker accepts the record.

## Assumptions

- No in-app executor runs collaborative tasks offline on this build; the scripted MOCK agent advances tasks and stores
  and stages candidates through the product's session, candidate and collaborative services.
- Merging the draft into main is out of scope: with milestones left unapproved it would be refused, and the journey
  checks protection rather than promotion (promotion is MG-557's autonomous journey).
- Non-goals: provider calls, plan editing, participant studies.
