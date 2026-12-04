# Feature Specification: Drafts and provenance: promote merges, approvals name their author, compose rounds run

**Feature Branch**: `feat/mg-834-drafts-provenance`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-834 (R6-258). Drafts and provenance: promote merges, approvals name their author, compose rounds run. Why: theme T33 (End-user reliability); informs paper reasons C09-R3, C19-R1, C06-R1 (inventory.md; moves no claim reason). Who: the person using the MidiGenesis studio GUI. Behaviour: promoting a draft never loses work, the record says who made each change, and revision rounds run. Failure that must be detectable: promotion drops a main edit, an offline change is credited to a provider, or compose rounds stop silently."

Source findings: RP-178 bug audit, area 5 (F5-07 promote replaces main, F5-08 approval provenance, F5-09 compose rounds never run).

## Clarifications

### Session 2026-12-04

- Q: Does autonomous mode change? → A: Unchanged: it still works on a draft branch and needs explicit promotion by the person.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Promoting a draft keeps my later main edits (Priority: P1)

The person runs an autonomous or collaborative session that works on a draft branch. While it runs, they keep editing
main (for example they add a note). When they promote the draft from the studio's Run controls, the draft's changes
are merged into main against the version both share (the same three-way merge the `midigenesis_ws promote` command
and Edit > Merge from branch use). Their own main edits stay in the song. When the draft and main changed the same
material differently, nothing is overwritten: the promotion is refused and the conflicts are listed so the person can
resolve them.

**Why this priority**: losing the person's own work silently is the most serious failure in this feature.

**Independent Test**: `gui.r6_promote_merges_main_edits` forks a draft, commits a different change on the draft, edits
main after the fork, promotes through the studio promotion path and checks main's head.

**Acceptance Scenarios**:

1. **Given** a session draft forked from main and a note added to main after the fork, **When** the person promotes the
   draft, **Then** main's new version contains both the draft's changes and the note added on main.
2. **Given** a session draft and an unchanged main since the fork, **When** the person promotes the draft, **Then**
   main's new version has exactly the draft's content (earlier behaviour kept).
3. **Given** a draft and main that changed the same note differently after the fork, **When** the person promotes the
   draft, **Then** the promotion is refused with `ws.merge.conflicts`, main is unchanged, and the message names the
   number of conflicts and the conflicting items.
4. **Given** the promotion confirmation in the Run controls, **When** the person reads it, **Then** it says that the
   draft is merged into main, that main edits made since the draft started are kept, and that conflicts stop the
   promotion; it is reachable and answerable by keyboard and has an accessible name.

---

### User Story 2 - Each approved change names who made it (Priority: P2)

The person runs a composer session with an AI provider connected. Some roles use the provider; others run offline
(the provider budget ran out, the role fell back, or the role never consults a provider). When the person approves a
change, the version records the author of that change: the provider and model for a change the provider made,
"offline engine" for a change the offline engines made, and "person" for a change the person submitted.

**Why this priority**: wrong provenance misleads the person and research about which changes a real model made.

**Independent Test**: `core.r6_approval_provenance` runs a session with a scripted mock provider limited to one
provider call, so later roles run offline, and approves an offline-made proposal and a provider-made proposal.

**Acceptance Scenarios**:

1. **Given** a session with a scripted provider and a provider call budget of 1, **When** a role that ran offline
   proposes a change and the person approves it, **Then** the stored version records author "offline engine" (profile
   `offline`), not the session's provider.
2. **Given** the same session, **When** the person approves a change made with the provider's answer, **Then** the
   stored version records that provider and model.
3. **Given** a session without any provider, **When** the person approves a change, **Then** it records "offline
   engine".
4. **Given** a proposal the person submitted to the session, **When** it is approved, **Then** it records author
   "person" and no provider.

---

### User Story 3 - Compose revision rounds run, and a stop says why (Priority: P3)

The person runs `midigenesis_ws compose DIR --rounds 2 --seed 7`. At least one critique/revision round runs on the
default song and a kept revision is saved on its own draft branch for review. When rounds stop, the output (text and
JSON) prints the stop reason, its detail (for example `orch.revision.infeasible` with the number of findings left) and
how many rounds ran, instead of an internal code alone.

**Why this priority**: the option looked like it worked while doing nothing; it is visible but less harmful than
data loss or wrong provenance.

**Independent Test**: `cli.r6_compose_rounds_run` runs compose on fresh workspaces and checks the JSON and text output.

**Acceptance Scenarios**:

1. **Given** a fresh workspace, **When** the person runs `compose --rounds 2 --seed 7 --json`, **Then** the review stage
   has at least one job, at least one kept round, a non-empty draft branch, `rounds_run` is at least 1 and main is
   unchanged.
2. **Given** any compose run with `--rounds N > 0`, **When** the rounds stop, **Then** the JSON report carries
   `critique_stop`, `critique_detail` and `rounds_run`, and the text output prints the stop reason, its detail and
   "<rounds run> of <N> rounds ran".
3. **Given** a run whose rounds stop because no revision is feasible, **When** it finishes, **Then** the detail names
   `orch.revision.infeasible` and the number of findings left; the command never reports success without these fields.
4. **Given** `--rounds 0`, **When** compose runs, **Then** no review stage is added and the output reports no critique
   stop (unchanged behaviour).

### Edge Cases

- The draft is already contained in main (nothing to promote): refused with the existing "nothing to merge" refusal;
  main is unchanged.
- Main moved again between staging and committing the promotion: the existing stale refusal applies; nothing is written.
- The draft changes material locked on main: the promotion is refused (locked conflict) and main is unchanged; locks
  match tracks by identity (MG-829).
- The draft changed the plan while main did not: a fast-forward promotion keeps the draft's plan; when both moved, a
  plan change is reported as a conflict, as the shared merge does.
- A role step that consulted the provider but fell back to offline output: its proposals are "offline engine".
- A restored (saved) proposal is approved after reopening: the author stored with its candidate is used.
- `compose --rounds` on a song with no findings: the stop is `no_findings` with its detail and 0 rounds run.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Promoting a session draft into main from the studio MUST merge the draft into main against their common
  ancestor with the same three-way merge as `midigenesis_ws promote` and Edit > Merge from branch.
- **FR-002**: A promotion MUST keep every main change made after the draft's fork that the draft did not also change.
- **FR-003**: When the merge has conflicts, the promotion MUST be refused with `ws.merge.conflicts`, MUST NOT write
  main, and MUST report the number of conflicts and the conflicting items (kind and identity) to the person.
- **FR-004**: When main has not moved since the draft's fork, the promotion MUST give main exactly the draft's content
  (one merge version with the draft head as second parent and a promote decision, as before).
- **FR-005**: The Run controls' promotion confirmation MUST describe the merge (main edits kept, conflicts stop the
  promotion) and MUST remain keyboard operable with an accessible name; refusals MUST be shown as text, not by colour.
  No new control is added: the existing "Promote draft..." button keeps its mnemonic and accessible name, and only its
  confirmation, success and refusal texts change.
- **FR-006**: Every composer-session proposal MUST carry its author: provider (with provider name and model), offline
  engine, or person.
- **FR-007**: A proposal MUST be credited to the provider only when the proposed change was made from the provider's
  answer; proposals made by offline engines (including after a fallback, a spent provider budget, or roles that never
  consult a provider) MUST be credited to "offline engine".
- **FR-008**: Approving a proposal MUST record its author with the new version; "offline engine" MUST be recorded
  with profile `offline` and never with a provider profile; a scripted mock provider's change is recorded with the
  mock profile and is never presented as a real model.
- **FR-009**: Candidates saved for a session's staged proposals MUST record the same author as the proposal.
- **FR-010**: `midigenesis_ws compose --rounds N` (N 1..3) MUST run at least one round on the default song with
  `--seed 7`, producing at least one review job and one kept revision on its own draft branch; main stays unchanged.
- **FR-011**: The compose report MUST include `critique_detail` (the stop detail) and `rounds_run`, in JSON and in text,
  whenever `--rounds` is above 0; text output MUST print "<rounds run> of <N> rounds ran".
- **FR-012**: A stop for infeasible revisions MUST print `orch.revision.infeasible` and the number of findings left.
- **FR-013**: The feature MUST NOT add exit codes or error codes; compose keeps its existing exit codes, and a stopped
  round is reported in the output (stop, detail, rounds run), not as a command failure.
- **FR-014**: The feature MUST stay offline: zero outbound connections, no provider spend, scripted providers only in
  tests, no credentials in tests or evidence; the core stays Qt-free.

### Key Entities

- **Session draft**: the branch a session works on; it forks from main and is promoted by the person.
- **Promotion**: the person's merge of a draft head into main, with its conflicts.
- **Proposal author**: who made a session proposal: provider (name, model), offline engine, or person.
- **Compose report**: the result of `compose`, including the review stage, critique stop, its detail and rounds run.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of the promotion test cases a main edit made after the fork is either present after promotion or
  the promotion is refused with the conflicts listed (0 silent losses), checked by `gui.r6_promote_merges_main_edits`.
- **SC-002**: 0 offline-made proposals are recorded with a provider author in `core.r6_approval_provenance`, and 100%
  of provider-made proposals record the provider and model.
- **SC-003**: `compose --rounds 2 --seed 7` reports at least 1 review job, at least 1 kept round and a non-empty draft
  branch; 100% of compose runs with rounds above 0 report stop reason, detail and rounds run
  (`cli.r6_compose_rounds_run`).
- **SC-004**: The three named tests pass in the Release suite and the Qt-free core build passes (gate).

## Assumptions

- Autonomous mode is unchanged: it works on a draft branch and needs explicit promotion by the person.
- Offline only: zero outbound connections, 0 USD.
- "Review job" means one evaluated critique round of the compose review stage; "draft branch" means the branch of the
  newest kept round.
- Evidence is written to `.autonomy/evidence/MG-834/drafts-provenance.md` (command, exit code, log sha256, revision).
- Out of scope: Debug builds, paid or live-local providers, the paper, the ledger and owner review.
