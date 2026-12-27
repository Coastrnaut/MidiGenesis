# Feature Specification: MG-2468 Extends MG-367 Guided mode

**Feature Branch**: `feat/spec-ahead-6` (spec folder `2468-mg-2468-extends-mg-367-guided-mode`)

**Created**: 2026-12-22

**Status**: Draft (spec-ahead: specify..tasks and analyze only; implement waits for the group's build slot)

**Input**: User description: "MG-2468 Extends MG-367 Guided mode. Rule-8 addition to the passed MG-367. Source R8-195 (codex-wave-009:394, :395). AC-1 edit candidate before acceptance @ review-screen; AC-2 run analysis automatically in guided mode @ studio-screen; AC-3 refusal for a revised plan under the old approval, approve-then-revise, re-approval after a same-title plan revision (residual of CX013-0162); AC-4 main-token guard exercises guided ingestion, future-policy and mode transition matrix verified (residual of R-IDEA-6129). Group R7-G115 studio window and piano roll."

**Dependency**: MG-367 (guided mode, pass). Reads MG-363 candidate storage, MG-454 approval inbox, MG-357 task lifecycle, MG-359 session service, MG-458 run policy. No unpassed predecessor.

## Clarifications

### Session 2026-12-22

Each answer is a reversible default taken in the autonomous run (recommended option); none is an owner approval.

- Q: Where does the person's edit of a candidate live before approval? → A: As a person-authored version on the original candidate's own draft branch, stored as a new MG-363 candidate record with an optional `edited_from` member (the original record hash), written only when set so older records keep their exact bytes and hashes. Never on main or the target branch.
- Q: How does the decision log show an approved edit? → A: The existing `mg.mode.decision/1` event gains an optional `edited_from` member (written only when set): `candidate` names the edited record, `edited_from` the original. A missing member means the MG-367 route (no edit).
- Q: When does the automatic analysis run and is it stored? → A: On every review-screen refresh, for each waiting candidate of a guided session; it reads the evaluation already stored with the candidate and runs the existing lock check offline. It is held in memory only; nothing new is stored and no record is rewritten.
- Q: Which modes and moves does the transition matrix cover? → A: The three session modes (guided, collaborative, autonomous) times every MG-357 task-lifecycle move, each cell allowed, refused with its code, or gated on an approval; the matrix is a documented table in the contract and the test walks it cell by cell.
- Q: How does the person start an edit from the review screen? → A: An "Edit candidate" button with the keyboard equivalent Alt+I on the approval inbox opens a modal "Edit candidate" dialog with the studio's layered piano-roll editor on a copy of the selected candidate; Save stores the edit as a person version on the candidate's own draft branch; Approve (Alt+A) then decides the edit and "Discard edit" (Alt+Y) drops it. Alt+E is not used because it is the Edit menu's menu-bar letter (refused by the keymap); Alt+I and Alt+Y are free in the inbox and in the menu bar (F, E, G, T, N, V, H).
- Q: What does "Discard edit" store? → A: An MG-509 `candidate.rejected` record for the edited candidate (rationale "edit discarded"), written by the person; no version, no task move, no decision event. The edit's material is kept (reversible with MG-509 reinstate). A rejected original candidate cannot be edited (`cand.edit.not_waiting`). (Added 2026-12-22 when the committed text was re-read: the discard path had no stored form.)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Edit a candidate before I accept it (Priority: P1)

A musician in a guided session sees a candidate (a role's proposed change) waiting in the review screen. The change is nearly right, but one note is wrong. Instead of rejecting it or asking the role to try again, the musician opens the candidate for editing, fixes the note, and approves the edited version. The song gains the edited change, and the decision log names both the role's original candidate and the person's edit, so nobody can mistake the edited version for the role's own output.

**Why this priority**: AC-1 of the ledger item. Without it, a nearly right candidate costs a full revision round (and possibly provider calls).

**Independent Test**: Store a mock role candidate for a guided task waiting approval. Open it for editing, change one note, approve. The target branch gains exactly one version whose content is the edited candidate; the decision record names the original candidate record hash and the edited candidate record hash; the original candidate is still stored unchanged. With the planted fault (MG-367 behaviour reverted: approval accepts only the original candidate), the test fails.

**Acceptance Scenarios**:

1. **Given** a guided task waiting approval with a stored candidate, **When** the person edits the candidate and approves the edit, **Then** the target branch gains one version equal to the edited content, the task becomes succeeded, and the decision names the original and the edited candidate.
2. **Given** the person edited a candidate, **When** they discard the edit, **Then** the edit is marked rejected (an MG-509 rejection of the edited record, its material kept), nothing is stored on the target branch, the task does not move, and the original candidate still waits for a decision.
3. **Given** an edited candidate whose base is no longer the head of the target branch, **When** the person approves it, **Then** the approval is refused as stale, nothing is written and the edit is kept for the person.
4. **Given** an edit that breaks a track, chord or note lock, **When** the person approves it, **Then** it is refused with the lock named, nothing is written.
5. **Given** an agent or the system, **When** it tries to edit or approve an edited candidate, **Then** it is refused before anything is written.

---

### User Story 2 - Analysis runs by itself in guided mode (Priority: P1)

In a guided session, each new candidate arriving in the studio's review screen is analysed automatically: the existing offline symbolic analysis (change counts, footprint and the baseline symbolic measures already kept with the candidate, plus the lock check) is shown next to the candidate without the person pressing a button. Analysis is offline only; it never contacts a provider and never decides anything.

**Why this priority**: AC-2 of the ledger item. The person needs the facts before deciding; guided mode asks for a decision on every patch.

**Independent Test**: Open the studio offscreen on a guided session, store a mock candidate, refresh the review screen. Without any click the candidate row shows its analysis summary (change counts, tracks touched, lock check result, symbolic measures or "measures not available"). Zero provider calls are recorded. With the planted fault (analysis only on request, as in MG-367), the test fails.

**Acceptance Scenarios**:

1. **Given** a guided session and a new candidate, **When** the review screen refreshes, **Then** the analysis summary of that candidate is shown in words without any user action.
2. **Given** a session in collaborative or autonomous mode, **When** a candidate arrives, **Then** that mode's existing behaviour is unchanged (no automatic analysis is added there by this feature).
3. **Given** a candidate whose stored analysis is missing (stored before this feature), **When** it is shown, **Then** the analysis is computed offline from the stored candidate and base, and the stored record is not rewritten.
4. **Given** the analysis fails (a damaged candidate), **Then** the row says why in words and the candidate can still be rejected, never approved by default.

---

### User Story 3 - Plan revisions need a new approval (Priority: P2)

A plan approval belongs to exactly the plan the person saw. When the plan is revised, even if its title is unchanged, the old approval does not carry over: no task starts under the revised plan until the person approves it again. Approving and then sending the plan back for revision withdraws the approval.

**Why this priority**: AC-3 (residual of CX013-0162). MG-367 binds approvals to the plan digest but the approve-then-revise and same-title cases were not tested.

**Independent Test**: Approve a plan, revise it (same title, one task changed), try to start a task: refused with `orch.guided.plan_pending`. Approve the revised plan: the start is accepted. Separately: approve, then record a revise decision on the same plan: the next start is refused.

**Acceptance Scenarios**:

1. **Given** an approved plan, **When** the plan is changed and keeps its title, **Then** a task start is refused until the person approves the new plan.
2. **Given** an approved plan, **When** the person records a revise decision on it, **Then** the plan counts as not approved and starts are refused.
3. **Given** a re-approval of the revised plan, **Then** starts are accepted and both approvals are in the decision log, each with its own plan digest.

---

### User Story 4 - The main branch is never touched by guided ingestion (Priority: P2)

Every ingestion of a role result in a guided session (store the candidate, list it, analyse it, edit it) leaves the main branch and the session's target branch exactly as they were until the person approves. The mode transition matrix (which task moves each mode allows) and the run policy a task keeps are checked for every mode, including a policy version newer than the one the task was started under.

**Why this priority**: AC-4 (residual of R-IDEA-6129).

**Independent Test**: Record the main branch token, ingest three mock candidates in a guided session, edit one, analyse all: the main token and the target branch head are unchanged. A table-driven check walks every (mode, from-state, to-state) move and compares the result with the documented matrix; a task started under policy version N keeps it when version N+1 is saved.

**Acceptance Scenarios**:

1. **Given** a guided session, **When** candidates are ingested, analysed and edited, **Then** the main branch token is unchanged byte for byte.
2. **Given** each session mode, **When** every task move is tried, **Then** the outcome matches the documented matrix in every cell.
3. **Given** a task under policy version N, **When** a newer policy version is saved, **Then** the task still decides with version N and the newer version applies only to tasks started afterwards.

### Edge Cases

- An edit that leaves the candidate identical to the original is treated as the original (no edited record is stored).
- Two edits of the same candidate: only the newest edit that is neither decided nor discarded is offered; earlier edits stay stored and are listed as superseded.
- Editing an edit: the person may open an edited candidate again; the new edit names the same original (`edited_from` always names the role's own candidate, never another edit).
- A candidate stored before this feature has no "edited from" field: it takes the MG-367 route unchanged and replays byte-identically.
- Projects and sessions stored before this feature reopen and replay unchanged; no stored record is rewritten.
- A read-only workspace refuses edits and decisions.
- A closed (cancelled or completed) session refuses edits (`orch.session.closed`).
- Automatic analysis never queues, sends or retries provider work, never makes a decision, and stores nothing (held in memory only).
- The edited content passes the same validation as a role result (range, lengths, locks) before it is stored.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In a guided session, the person MUST be able to open a stored candidate of a task waiting approval for editing (Edit candidate, Alt+I, in the review screen), change its notes on the candidate's own draft branch, and store the edit as a new candidate record whose `edited_from` member names the original candidate record hash.
- **FR-002**: An edited candidate MUST be validated like a role result (note range, lengths, track/chord/note locks) before it is stored; invalid edits are refused with the reason and nothing is stored.
- **FR-003**: Approving an edited candidate MUST commit it through the person's compare-and-commit against the original candidate's base version; a stale base is refused and nothing is written.
- **FR-004**: The decision record of an approved edit MUST name the original candidate record hash, the edited candidate record hash and the actor (always the person); the original candidate MUST stay stored unchanged.
- **FR-005**: Only the person may edit a candidate or decide an edited candidate; agents and the system are refused before anything is written.
- **FR-006**: In a guided session, on every refresh, the review screen MUST show each waiting candidate's offline analysis (added/removed/modified counts, tracks touched, lock check, symbolic measures or "not available") without any user action.
- **FR-007**: The automatic analysis MUST be offline: zero provider calls, no queued or retried work, no decision, no write to the target or main branch.
- **FR-008**: A plan approval MUST apply only to the plan digest it was given for; a revised plan (any change, including one that keeps its title) MUST be unapproved until approved again, and a revise decision after an approval MUST withdraw that approval.
- **FR-009**: Ingesting, storing, listing, analysing and editing candidates in a guided session MUST leave the main branch token and the target branch head unchanged until a person's approval.
- **FR-010**: The task-move rules of the three session modes (guided, collaborative, autonomous) over every task-lifecycle move MUST be written down as one matrix and checked cell by cell; a task MUST keep the run policy version it started under when a newer version is saved.
- **FR-011**: Records stored before this feature MUST load and replay unchanged; a missing "edited from" field MUST take the MG-367 route.
- **FR-012**: The edit and analysis surfaces MUST have keyboard equivalents and accessible names, and every state (edited, stale, lock refused, analysis unavailable) MUST be stated in words, not by colour alone. Closing the edit dialog (Save, Cancel or Escape) MUST return focus to the inbox row it was opened from. Any new menu item or shortcut MUST be added to keyboard.md and pass the menu-letter checks.
- **FR-014**: The feature MUST add no provider path, fallback, provider switch or resend: editing, analysis and the matrix contact no provider, and the existing consent rules are unchanged.
- **FR-013**: No test MAY make a provider call or spend; mock candidates are labelled mock and never count as real model output.

### Key Entities

- **EditedCandidate**: a candidate record (MG-363) with one added field naming the record hash of the candidate it was edited from; provenance role is the original role, actor of the edit is the person.
- **CandidateAnalysis**: the offline summary shown for a candidate: change counts, tracks touched, lock check result, symbolic measures (or not available), and the reason if analysis failed.
- **ModeTransitionMatrix**: for each session mode, each task move and whether it is allowed, refused (with code) or gated on approval.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the edit scenario the target branch gains exactly 1 version, equal to the edited content, and the original candidate stays stored with its hash unchanged.
- **SC-002**: 100% of waiting candidates in a guided session show an analysis summary without a click; 0 provider calls are made.
- **SC-003**: 100% of task starts after a plan revision (same title or not) are refused until re-approval.
- **SC-004**: The main branch token is unchanged across 100% of guided ingestion, analysis and edit steps.
- **SC-005**: Every cell of the mode transition matrix matches the observed outcome (0 mismatches).
- **SC-006**: Each planted fault (MG-367 behaviour reverted for AC-1 and AC-2; approval carried across a revision; ingestion writing main) makes its test fail.

## Assumptions

- "Review screen" is the studio's approval inbox in the review hub (MG-454); "studio screen" is the studio window showing the guided session (MG-3775 plan section states).
- The analysis is the existing MG-363 candidate evaluation plus the existing lock check; no new metric is added (decision 325: no metric registry rows), and nothing changes what the CHART reads.
- The edit uses the existing layered piano-roll editor in a dialog on a copy of the candidate; the saved edit is a person-authored version on the candidate's own draft branch, never on main or the target branch, and the studio's open document is not changed.
- The tests named in the ledger (`backlog.r8_195.ac01`, `backlog.r8_195.ac02`) are the acceptance tests for AC-1 and AC-2.
- Splits are proposed if the feature exceeds about 3 hours (see Notes).

## Notes

- Proposed split if the build estimate exceeds 3 hours: MG-2468a core (edited candidate record, decision fields, plan-revision and main-token tests, transition matrix: FR-001..005, 008..011) and MG-2468b studio surfaces (edit from the review screen, automatic analysis display: FR-006, 007, 012).
