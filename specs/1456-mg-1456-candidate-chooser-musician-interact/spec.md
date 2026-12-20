# Feature Specification: Candidate chooser interactions (archive order, recovered candidates, staged register fix, empty panel)

**Feature Branch**: `feat/g-candidate-chooser`

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-1456 (CAP-0135, candidate chooser, musician: interact). AC-1: The candidate browser can
list the diverse-archive candidates in archive order, and auditioning one changes no branch. AC-2: A recovered candidate
(from an interrupted session) is shown apart from held drafts, keeps its source assignment, and needs explicit
promotion. AC-3: For a register band overlap finding, Stage fix adds a register change as a pending proposal; it lints
clean and the original stays until approval. AC-4: An empty candidate panel offers an action that starts candidate
generation for the current selection."

## Clarifications

### Session 2026-12-20

- Q: Where does the candidate browser get the diverse archive from? → A: The host hands the browser the archive report
  of an autonomous run (MG-764 buildArchive output); the browser shows it in a separate "Diverse archive" view and never
  rebuilds or reorders it. Without a report the view is empty and says so.
- Q: What does "audition" do in this feature? → A: It reads the entry's version and hands its song to the host's player
  (a signal carrying the version id); it writes nothing, so the check is that every branch head and the event count stay
  the same.
- Q: Which candidates count as recovered? → A: Stored candidates with no decision whose task is Interrupted or Uncertain
  (the MG-357 restart rule) in a session that is not cancelled or completed. Held drafts stay the WaitingApproval items.
- Q: What does promoting a recovered candidate do? → A: Only on the person's explicit action, it creates a new draft
  branch "recovered/<task key>" (then -2, -3 when taken) whose head is the candidate's own stored version, as the
  person; the session's branch and the task's state are unchanged. Agents and the system are refused.
- Q: How is the register for the staged fix chosen? → A: For the first band overlap finding, the planner's suggested
  REGISTER for either part is tried first, then the second part moved by one octave up, one down, two up, two down, then
  the same for the first part; the first plan whose lint has no band overlap for that pair is staged. The proposal is
  the compiled plan on a new draft branch "fix/register-<track>" (an MGL compile version); approval is the existing
  branch promotion. Refused: no attached plan, finding absent, no band clears it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Browse the diverse archive in its own order (Priority: P1)

After an autonomous search, the musician opens the candidate browser and sees the diverse archive: the best song first,
then the songs kept for being different, in the archive's order. Auditioning one plays it without touching any branch.

**Independent Test**: give the browser an archive of three songs stored as versions; check the listed order equals the
archive order, then audition each and check every branch head and the event count are unchanged.

**Acceptance Scenarios**:

1. **Given** an archive with a best entry and two entries kept for difference, **When** the browser shows it, **Then**
   the rows are in archive order with their place, how each was kept (best or for difference) and its version.
2. **Given** a listed archive song, **When** the musician auditions it, **Then** its song is handed to the player and no
   branch head, version or event changes.

### User Story 2 - Recovered candidates stay apart (Priority: P1)

A session was interrupted (the app stopped while a task was running). Its stored candidate comes back as a recovered
candidate: the inbox shows it in its own list, apart from the drafts held for review, with the task, role and source it
was made under; it is never approved or merged by itself; the musician promotes it explicitly to a branch of its own.

**Independent Test**: store a candidate for a running task, recover the session after a restart, and check the inbox's
held list and recovered list, the shown assignment, that nothing moved, and that an explicit promotion makes a new branch.

**Acceptance Scenarios**:

1. **Given** an interrupted session with a stored candidate of a task that never reached approval, **When** the inbox is
   read, **Then** the candidate is in the recovered list only, with its task, role, provider profile and model.
2. **Given** that candidate, **When** the inbox is read again or the workspace reopened, **Then** it is still unapproved
   and no branch head moved.
3. **Given** that candidate, **When** the musician promotes it, **Then** a new branch holds its version and the session's
   branch is unchanged.

### User Story 3 - Stage a register fix (Priority: P2)

The plan's linter warns that two sustained harmony parts share one register band. The musician chooses "Stage fix": a
register change for one of the parts is stored as a pending proposal. It lints clean, and the song's current plan stays
as it was until the musician approves the proposal.

**Independent Test**: a planted plan with two overlapping pad parts; stage the fix; check the proposal lints without the
band finding, the current version is unchanged, and the proposal is a separate pending version.

**Acceptance Scenarios**:

1. **Given** a plan with a band overlap finding for two parts, **When** the fix is staged, **Then** a pending proposal
   holds the plan with one part's REGISTER moved, and linting it reports no band overlap.
2. **Given** the staged fix, **When** the song is read, **Then** its current version and plan are unchanged.
3. **Given** a plan without that finding, **When** a fix is asked for, **Then** it is refused with a reason and nothing is
   stored.

### User Story 4 - Start from an empty panel (Priority: P2)

**Independent Test**: open the candidate browser on a song with no candidates and a selection; the panel offers
"Generate candidates for the selection", and choosing it asks the host to start generation for that selection.

**Acceptance Scenarios**:

1. **Given** no stored candidates and a current selection, **When** the panel is shown, **Then** it offers an enabled
   action naming the selection, and choosing it requests generation for exactly that selection.
2. **Given** stored candidates, **When** the panel is shown, **Then** the action is not offered.

### Edge Cases

- An archive entry whose version cannot be read: listed with the reason, audition refused.
- An interrupted session without stored candidates: nothing in the recovered list.
- No selection: the empty panel's action asks for the whole song.
- A band finding whose parts cannot be moved to a free band: the fix is refused with a reason.
- A recovered candidate that was decided or whose task moved on since the inbox was read: promotion is refused as gone.
- A branch name already taken ("recovered/<task key>", "fix/register-<track>"): the next free suffix -2, -3 is used.
- The compile of a staged fix fails after its draft branch was made: the error is reported; the branch holds only the
  unchanged head version and the current branch is untouched.
- Several band findings: only the first (lint order) is fixed per request; the person stages again for the next.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The candidate browser MUST list a given diverse archive in archive order with each entry's place, how it
  was kept (best or for difference), its version and its highest similarity to the songs kept before it, in a view
  separate from the stored-candidate table.
- **FR-002**: Auditioning an archive entry MUST only read its version; no branch, version or event is written.
- **FR-003**: The approval inbox MUST list stored, undecided candidates of Interrupted or Uncertain tasks of sessions
  that are not cancelled or completed in a separate recovered list, never among the held drafts, each with its task,
  role, provider profile, model label and mock flag.
- **FR-004**: A recovered candidate MUST never be approved, merged or promoted without the person's explicit promotion;
  promotion creates a new draft branch "recovered/<task key>" whose head is the candidate's stored version,
  leaves every other branch and the task's state unchanged, and is refused for agents and the system.
- **FR-005**: Staging a register fix MUST take a band overlap finding of the song's plan, move one of the two parts'
  REGISTER to a band where the finding is gone (order of tries in Clarifications), and store the compiled changed plan
  as a pending proposal on a new draft branch "fix/register-<track>", leaving the current version unchanged; the
  proposal MUST lint without a band overlap finding for that pair.
- **FR-006**: The fix MUST be refused, storing nothing, when the song has no plan, the finding is not present, or no
  band removes it.
- **FR-007**: An empty candidate panel MUST offer an action that requests candidate generation for the current
  selection (the whole song without one); the action is not offered when candidates exist.
- **FR-008**: Every new action has visible words, an accessible name and an Alt shortcut that no other button of the
  same panel uses: "Generate candidates for the selection (Alt+G)" and the audition action "Audition (Alt+L)" in the
  candidate browser; "Promote to a branch (Alt+O)" in the approval inbox, whose recovered list carries the heading
  "Recovered after an interruption (not approved; promote to review)". Each row's state is a word in its text, never
  colour alone.
- **FR-009**: Only the person may promote a recovered candidate or stage a register fix; promotions and staged fixes are
  recorded with the person as author.

### Key Entities

- **Archive row**: place, version, how kept, distance, readable or not.
- **Recovered candidate**: the candidate record with its task assignment and session.
- **Staged register fix**: track, old and new band, proposal version and branch.

## Success Criteria *(mandatory)*

- **SC-001**: Archive rows match the archive order 100% and audition changes 0 heads and 0 events.
- **SC-002**: The recovered candidate appears in the recovered list and 0 times among held drafts; 0 automatic
  approvals.
- **SC-003**: The staged proposal has 0 band overlap findings and the current version is byte-identical before and after.
- **SC-004**: The empty panel's action requests generation for exactly the current selection.

## Assumptions

- The diverse archive is the MG-764 archive of an autonomous run; its songs are stored versions.
- "Pending proposal" means a version on its own draft branch, promoted or discarded by the person, as for candidates.
- Generation itself is started by the host (the studio) when the panel asks; this feature adds the request.
- Fixtures are synthetic; no song is copied.
