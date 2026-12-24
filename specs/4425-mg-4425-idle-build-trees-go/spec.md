# Feature Specification: Build output of finished or idle work folders goes with one command

**Feature Branch**: `feat/mg-4425-4426-cleanup`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4425 (reserved, C:/GIT/MidiGenesis-tmp/alloc-after-q.md): "build output of merged or idle work folders is
listed (dry run by default) and removed on request by a cmake script; never with uncommitted changes, a running program
or agent, protected names, or a path that a script in cmake/ names (mg_job_run.exe, mg_ledger.exe); build slots unused
for 3 days count as idle". Reason: on 2026-12-23 the owner had to order a manual clean-up of the whole disk; about 25
work folders held a full build of 16 to 20 GB each.

Words used here:

- **work folder**: a folder that Git lists as a worktree of this repository.
- **build tree**: a folder `build/<name>` in a work folder that was configured for exactly that work folder.
- **protected name**: a file or folder name that contains "holdout", and the work folder names `gate`, `reserve-build`,
  `k4-p1`, `integ-q-merge`, `freeze-mg769` and `rc1-exec`, upper or lower case for all of them. The work folder names protect
  only work folders at the top level; inside a build tree only names that contain "holdout" count, as the script does.

## Clarifications

### Session 2026-12-23

Autonomous run: each question was answered with the recommended default, recorded here; the first one was answered by
the lead.

- Q: A test program's own object folder carries a protected name, so nearly every build tree holds one. Does such a
  tree stay whole? → A (lead, 2026-12-23): No. The entry with the protected name stays with everything below it,
  untouched and unopened; the rest of the tree goes; the report gives the number of kept entries and says that the
  folder therefore still exists. Links are never followed. A work folder itself goes only through Git's own command
  (FR-010, FR-011, FR-012).
- Q: How long after a merge does a tree go? → A: After 2 hours without use, because an agent often corrects something
  right after the merge; 3 days for everything that is not merged (FR-004).
- Q: Is a branch without any commit of its own "merged"? → A: No, it was only just made; the 3 days hold (FR-004).
- Q: What if a held build token has no record of its folder (an older copy of the token script)? → A: Nothing is
  removed until it is free (FR-008).
- Q: Does the tool's own note file `.specify/feature.json`, which many agents leave changed, count as uncommitted work?
  → A: Yes. The rule has no exceptions; the line names the file, so it is quickly put back (FR-006).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what could go (Priority: P1)

The lead runs one command and reads, for each build tree of each work folder, whether it could go or is kept, how many
GB it holds and why. Nothing on the disk changes.

**Why this priority**: the list alone answers "why is the disk full", and nobody trusts a removal they could not read
first.

**Independent Test**: on a small made-up repository with work folders of each kind, run the command and compare the list
and every file before and after.

**Acceptance Scenarios**:

1. **Given** a work folder whose branch is contained in main and whose build tree has not been used for 2 hours,
   **When** the command runs without options, **Then** the list has one line "would go" with the build tree, its size in
   GB and the reason "branch ... is merged into main", and every file is still there.
2. **Given** a work folder whose branch is not merged, everything committed, not used for 3 days, **When** the command
   runs, **Then** its line says "would go" with the reason "not used for ...".
3. **Given** the same folder used an hour ago, **When** the command runs, **Then** its line says "kept" and "used ... ago".
4. **Given** a branch that was made from main a moment ago and has no commit of its own, **When** the command runs,
   **Then** it does not count as merged.

### User Story 2 - Remove exactly the listed ones (Priority: P1)

The lead runs the same command with the option to delete. The build trees that the list called "would go" are removed;
all others stay. The last line says how many GB came free.

**Why this priority**: a list alone frees no disk space.

**Independent Test**: the same made-up repository, run with the option; compare what is left with the list before.

**Acceptance Scenarios**:

1. **Given** the list of story 1, **When** the command runs with the delete option, **Then** exactly the "would go"
   trees are gone; the work folders, their branches, their other files and everything else under `build/` are unchanged.
2. **Given** a removal that was broken off halfway, **When** the command runs again, **Then** the rest of that tree is
   recognised and removed.
3. **Given** a gate is running, **When** the command runs with the delete option, **Then** it removes nothing and says why.

### User Story 3 - Work and protected things are never lost (Priority: P1)

Whatever else is true, the command leaves alone what somebody still needs and says so in the list.

**Why this priority**: one lost piece of work costs more than all the space gained.

**Independent Test**: one planted case for each rule, each of which would be deleted if that rule were missing.

**Acceptance Scenarios**:

1. **Given** a merged, idle folder with a changed tracked file, or with a file unknown to Git, or in the middle of a
   merge, **When** the command deletes, **Then** its build tree stays and the line names the first such file or the merge.
2. **Given** a program started from the build tree is running, **Then** the tree stays; the line names the program.
3. **Given** a build or test started in that folder holds a build token, **Then** the tree stays; the line says so.
4. **Given** a token is held and nobody knows by which folder, **Then** no tree is removed.
5. **Given** the main checkout, the folder the command is run from, a folder that Git has locked, or a folder with a
   protected name, **Then** its build trees stay.
6. **Given** a build tree that contains an entry with a protected name, **When** the command deletes, **Then** that entry
   and everything below it are untouched and were never opened, the rest of the tree is gone, and the line says how
   many such entries were kept and that the folder therefore still exists.
7. **Given** a link in the build tree that points outside it, **When** the tree is removed, **Then** the place the link
   points to is unchanged.
8. **Given** a folder under `build/` that is not a build tree of this work folder, for example one with hand-made
   scripts, **Then** it stays and is listed as "not a build tree".

### Edge Cases

- A work folder that Git lists but that no longer exists: skipped without an error.
- A build tree whose configuration names another folder (copied or moved): kept, the line says so.
- A file name that the command cannot read safely (it contains a semicolon): the tree is kept, the line names the folder.
- A file that cannot be removed: the rest goes, the line says how many entries are left, the command ends with an error.
- No work folder has a build tree: one line says so.
- A quiet stretch for timing runs is on: neither listing nor removal starts, because both load the disk.
- A host on which running programs cannot be recognised: listing works, deletion is refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One command MUST list every build tree of every work folder of this repository except the main checkout,
  each with "would go" or "kept", its path and the reason; a tree that would go also with its size in GB (1 decimal).
- **FR-002**: Without the delete option the command MUST NOT change, create or remove any file.
- **FR-003**: Only with the delete option MUST it remove the trees that it lists as going, each checked again right
  before its removal, and end with the number of trees and GB removed.
- **FR-004**: A tree goes when the folder's branch is contained in the base branch (main unless another is named), the
  branch has moved since it was made, and the tree was last used at least 2 hours ago; or when folder and tree were
  last used at least 3 days ago. Both times can be set. "Used" means: built, tested, configured, committed or checked out.
- **FR-005**: A folder on no branch (a released build slot) MUST count as idle only, never as merged.
- **FR-006**: A tree MUST be kept while its folder has changed files, files unknown to Git, or a merge, rebase, revert
  or cherry-pick that is not finished.
- **FR-007**: A tree MUST be kept while a program from it runs.
- **FR-008**: A build or test started through the build token MUST record the folder it was started in for as long as it
  holds the token. A tree MUST be kept while its folder holds a token, and every tree while a held token has no record.
- **FR-009**: The build trees of the main checkout (other scripts start programs from there), of the folder the command
  runs in, of folders locked in Git and of folders with a protected name or below one MUST be kept. More names can be
  added for one run.
- **FR-010**: An entry whose name contains "holdout" inside a tree MUST NOT be opened, listed below or removed. The rest of the
  tree goes; the line MUST give the number of such entries and say that the folder still exists because of them.
- **FR-011**: Links and junctions MUST NOT be followed, neither for the size nor for the removal.
- **FR-012**: Only folders directly under `build/` that are configured for this very work folder count as build trees;
  others are kept and listed. No source file, branch or work folder is ever removed by this command.
- **FR-013**: With the delete option the command MUST refuse to start while a gate runs; with and without it while a
  quiet stretch is on. The refusal names the reason.
- **FR-014**: When something cannot be determined (Git fails for a folder, a name cannot be read safely), the tree MUST
  be kept with that reason, and the other folders are still handled.
- **FR-015**: The build guide MUST name the command, both times, the delete option and what is never removed.

### Key Entities

- **Work folder**: path, branch or none, locked or not, changed files, time of last commit or checkout.
- **Build tree**: path, the folder it is configured for, time of last use, size, number of protected entries inside.
- **Token record**: which folder holds which build or test token.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a made-up repository with at least one folder per rule, the removal takes exactly the trees expected and
  leaves every other file byte for byte unchanged (100% of the planted cases).
- **SC-002**: For each "never" rule there is a planted case that is deleted when that one rule is taken out, so its test
  fails without the rule.
- **SC-003**: The list and the removal agree: every tree listed as going is gone after the removal, and no other.
- **SC-004**: One command answers which build output can go; no path has to be typed by hand.
- **SC-005**: docs/guides/build.md names the command, both times, the delete option and what is never removed (FR-015).

## Assumptions

- Files inside a build tree can be made again by building; nobody keeps songs or scripts there by hand. Folders beside
  the build trees can hold such files, which is why they are never touched (FR-012).
- The command is run by the lead or the helper at a heartbeat or after a merge; it starts nothing by itself in the
  background.
- Removing work folders and branches stays a separate step (`git worktree remove`, which refuses by itself).
- MG-4426 (temporary folders of tests and the gate) is a separate feature.
- Which public page names this behaviour, and does it change with this feature? `docs/guides/build.md` (the warm build
  slots and the build token); it changes (FR-015). No page of the program for musicians changes.
