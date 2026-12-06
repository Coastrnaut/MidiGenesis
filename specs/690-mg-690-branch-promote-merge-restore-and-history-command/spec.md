# Feature Specification: Branch, promote, merge, restore and history commands

**Feature Branch**: `feat/mg-690-branch-commands`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-690 (R6-068) Branch, promote, merge, restore and history commands. Why: theme T15 (Scriptable studio CLI for experiments); informs paper reasons C09-R2, C09-R3, C07-R2 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: branch isolation, promotion and exact restoration are scriptable (C09-R2, C09-R3) with atomic commits (C07-R2). Basis: Missier et al. 2016, doi:10.1002/cpe.3035 (recorded provenance lets two runs be differenced). Acceptance scenarios: Promote, merge and restore from the studio family give the same revisions as the R6-025 commands and the studio path on fixtures; stale bases exit 7; merge with conflicts leaves the target branch unchanged; tests named here pass. Failure that must be detectable: A promotion happens without the explicit flag, a conflicted merge commits, or restore overwrites history. Any of these means not done."

## Clarifications

### Session 2026-12-05

- Q: Where does the command live? → A: `midigenesis_ws studio <group> <verb>`; logic in the Qt-free studio command library, persistent store injected by the `midigenesis_ws` studio host; `midigenesis` itself stays core-only. (FR-001.)
- Q: Dry run? → A: `--dry-run` runs the command against a copy of the song (in memory, or the R6-061 scratch copy of the project on the persistent host) and prints the proposed result and content hash; nothing is persisted and the exit code is the one the real run would give. (FR-010; US1 sc. 4 and 7.)
- Q: Autonomous promotion? → A: Never; the flag pair `--branch <name> --promote` names the branch and the action, recorded as a person action. (FR-002.)
- Q: Overlap with R6-025? → A: R6-025 owns the service-level promote and merge; this feature only exposes it in the studio family with the envelope, catalog and exit codes. (FR-006.)
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD. (FR-012.)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Merge and promote from the studio command family (Priority: P1)

An experiment runner (or a person at the command line) holding a song workspace wants to merge a branch into a named
target branch, or promote an assistant's candidate version into a named target branch, through the studio command
family (`midigenesis_ws studio branch merge` and `studio branch promote`, JSON in and out), with exactly the checks
and the stored result of the existing workspace commands `midigenesis_ws merge` / `midigenesis_ws promote` (R6-025)
and of the studio's own merge and promotion. Promotion is a person's action: it happens only when the command names
the target branch and the promotion explicitly (`--branch <name> --promote`).

**Why this priority**: persistence and branch-isolation experiments (C09-R2, C09-R3) script every studio action
through the studio command family; without merge and promote there, those experiments cannot run headless.

**Independent Test**: on fixture workspaces built once and copied byte for byte, run the studio family command on one
copy, the R6-025 command on a second copy and the studio's merge/promotion path on a third, and compare the stored
versions (content hash, score hash, operation, parent count, second parent, decision).

**Acceptance Scenarios**:

1. **Given** a fixture whose draft branch changed material that main did not change, **When** the runner calls
   `studio branch merge --branch main --from <draft> --base-revision <main head> --project DIR --json`, **Then** it
   exits 0, main has exactly one new version of kind merge, and its content hash, score hash, parent count and second
   parent equal those of the version stored by `midigenesis_ws merge` and by the studio merge path on identical copies.
2. **Given** a fixture with an assistant candidate on its own draft branch, **When** the runner calls
   `studio branch promote --branch main --promote --candidate <rev> --hash <hash> --base-revision <main head>`,
   **Then** it exits 0 and main has exactly one new version (kind merge, decision promote, candidate as second parent)
   equal to the one stored by `midigenesis_ws promote` and by the studio promotion path on identical copies.
3. **Given** the same candidate fixture, **When** the runner calls `studio branch promote` without `--promote`, or
   without `--branch`, **Then** it exits 2 (usage) and the workspace files are byte-identical before and after.
4. **Given** main and the draft changed the same note differently (or the draft changed material locked on main),
   **When** the runner calls `studio branch merge` (with or without `--dry-run`), **Then** it exits 7 with error code
   `ws.merge.conflicts`, the envelope's `result` lists every conflict as JSON (kind, identity, reason), and main's head
   and the workspace files are unchanged.
5. **Given** main moved after the runner read its head, **When** the runner calls merge or promote with the old
   `--base-revision`, **Then** it exits 7 with `ws.service.stale` and nothing is written.
6. **Given** a merge or promote without `--base-revision` and without `--dry-run`, **When** it runs, **Then** it exits
   2 (`studio.usage.base_revision`) and nothing is written.
7. **Given** a clean merge fixture, **When** the runner calls the merge with `--dry-run`, **Then** it exits 0, reports
   the result it would store (revision, content hash), and the workspace files are byte-identical before and after.

---

### User Story 2 - Restore and inspect revisions (Priority: P1)

A runner wants to restore a branch to the exact content of an earlier version and to read any version's facts, from
the studio family (`studio revision restore`, `studio revision show`). Restoring never removes or rewrites history: it
appends one new version whose content equals the chosen version.

**Why this priority**: exact restoration is the second half of C09-R3; an experiment differencing two runs needs to
return to a recorded state without losing the intervening versions.

**Independent Test**: on a fixture with several versions, restore an earlier version from the studio family on one
copy and through the studio restore path on another; compare the new versions and check every earlier version is
still present and unchanged.

**Acceptance Scenarios**:

1. **Given** a branch with versions v1..v3, **When** the runner calls `studio revision restore --branch main --target
   <v1>`, **Then** it exits 0, the branch has one new version v4 of kind restore whose content hash equals v1's, the
   history still lists v1, v2 and v3 unchanged, and v4 equals the version the studio restore path stores on an
   identical copy (content hash, score hash, operation, restore target).
2. **Given** a target whose content equals the head, **When** the runner restores it, **Then** it exits 7 with
   `ws.restore.nothing` and nothing is written.
3. **Given** a stale `--base-revision`, **When** the runner restores, **Then** it exits 7 with `ws.service.stale` and
   nothing is written.
4. **Given** an unknown target, **When** the runner restores, **Then** it exits 2 with `ws.restore.unknown` and
   nothing is written.
5. **Given** any version id, **When** the runner calls `studio revision show --revision <id>`, **Then** it exits 0 and
   reports the version's branch, sequence, content hash, score hash, operation, author, parents and restore target
   (if any), and an unknown id exits 2.

---

### User Story 3 - List, create, switch and compare branches (Priority: P2)

A runner wants to list branches, create a draft or alternative branch from a version, check a branch before working
on it ("switch"), and compare two versions, all from the studio family (`studio branch list|create|switch|diff`).

**Why this priority**: branch isolation (C09-R2) needs scripted branch creation and comparison; it builds on the same
store and service as stories 1 and 2.

**Independent Test**: on a fixture, create a branch, list branches, switch-check it and diff two versions; compare
with the workspace's stored branch records and the version diff the studio shows.

**Acceptance Scenarios**:

1. **Given** a workspace, **When** the runner calls `studio branch create --name idea --from main`, **Then** it exits
   0, a branch `idea` of kind draft exists whose head is main's head, and no version, head or content of any other
   branch changed.
2. **Given** an existing branch name (ignoring ASCII case) or an invalid name, **When** the runner creates it, **Then**
   it exits 2 with `ws.service.name` and nothing is written.
3. **Given** a workspace, **When** the runner calls `studio branch list`, **Then** it exits 0 and lists every branch
   with its id, name, kind, head, archived flag and head sequence.
4. **Given** a branch, **When** the runner calls `studio branch switch --branch idea`, **Then** it exits 0, reports
   the verified head, the undo/redo state and the pending work of that branch, and writes nothing; an unknown branch
   exits 2 (`ws.switch.unknown`) and an archived branch exits 7 (`ws.switch.archived`).
5. **Given** two versions, **When** the runner calls `studio branch diff --from <a> --to <b>`, **Then** it exits 0 and
   reports the same change counts and summary as the studio's version comparison; identical content gives an empty
   diff.

---

### User Story 4 - History list and search (Priority: P2)

A runner wants the version history of a branch and a filtered search over the whole history (author kind, role,
provider, model, time window, instrument, section, decision, branch) from the studio family (`studio history list`,
`studio history search`), so two runs can be differenced from recorded provenance.

**Why this priority**: recorded provenance (Missier et al. 2016) is what lets two experiment runs be differenced.

**Independent Test**: on a fixture with person and assistant versions and a restore, list and search the history and
compare with the stored version records.

**Acceptance Scenarios**:

1. **Given** a branch with N versions, **When** the runner calls `studio history list --branch main --limit 50`,
   **Then** it exits 0 and lists min(N, 50) versions newest first with sequence, revision, operation, author and hash.
2. **Given** a history with person and assistant versions, **When** the runner calls `studio history search --author
   agent`, **Then** it exits 0 and lists exactly the assistant-authored versions, newest first, with a cursor when more
   remain.
3. **Given** an invalid filter (unknown author kind, bad time, limit outside 1..1000), **When** the runner searches,
   **Then** it exits 2 (`ws.search.query`, or `studio.usage.params` when the option fails its schema) and nothing is
   written.

### Edge Cases

- Merge source already contained in the target: `ws.merge.nothing`, exit 7, nothing written.
- Unknown merge source or target branch: `ws.merge.unknown`, exit 2.
- No common ancestor: `ws.merge.no_ancestor`, exit 5.
- Candidate hash differs from the candidate's content: `ws.promote.hash`, exit 7; a person's version named as
  candidate: `ws.promote.candidate`, exit 7.
- A change inside a locked region of the target: a conflict of reason `locked` (`ws.merge.conflicts`), or `ws.merge.locked` when only the merged result touches the region; exit 7 either way, nothing written.
- Workspace open in another session: `ws.cli.in_use`, exit 7 for every writing command.
- Hosts without a persistent store (`midigenesis_studio_core`, or `--input FILE`): the commands run on an in-memory
  copy of the song; nothing is persisted.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio command family MUST offer `branch list`, `branch create`, `branch switch`, `branch promote`,
  `branch merge`, `branch diff`, `revision restore`, `revision show`, `history list` and `history search`, each
  answering with one `mg.studio.cli/1` envelope and exit codes from the R6-061 table only (no new code).
- **FR-002**: `branch promote` MUST refuse with exit 2 and write nothing unless the command names the target branch
  (`--branch <name>`) and the promotion (`--promote`) explicitly; the target is never defaulted; the stored version
  records the person as author of the promotion (never autonomous). Merge and restore are likewise committed as the
  person's actions, never as an assistant's.
- **FR-003**: `branch merge` MUST require the target branch named explicitly (`--branch`) and the source (`--from`);
  missing options exit 2 and write nothing.
- **FR-004**: `branch merge` and `branch promote` MUST require `--base-revision` (the revision id of the target branch
  head the runner read)
  unless `--dry-run` is given; a base that is not the target's head exits 7 with `ws.service.stale` and writes nothing.
- **FR-005**: While any conflict remains (both changed, locked material, plan change, missing track), merge and
  promote MUST exit 7 with `ws.merge.conflicts`, report every conflict as JSON in the envelope's `result`, and leave
  the target branch and the workspace unchanged.
- **FR-006**: Merge and promote MUST run through the same single merge-and-promote service path that
  `midigenesis_ws merge|promote` and the MCP tools `song.merge|song.promote` use, so their stored versions are equal
  (content hash, score hash, operation, parent count, second parent, decision); the studio family adds no second
  promotion or merge implementation.
- **FR-007**: `revision restore` MUST append exactly one new version (kind restore) whose content hash equals the
  target's, recording the target; it MUST never remove, rewrite or move back any version; equal content exits 7
  (`ws.restore.nothing`); a stale `--base-revision` exits 7.
- **FR-008**: `revision show`, `branch list`, `branch switch`, `branch diff`, `history list` and `history search` MUST
  write nothing.
- **FR-009**: `branch create` MUST add only a branch record (draft by default, alternative on request) whose head is
  the named source version (branch, revision id or named version); every other branch, version and content stays
  unchanged.
- **FR-010**: Every command MUST honour `--dry-run` (run on a copy; nothing persisted; same exit code as the real
  run) and `--json`.
- **FR-011**: Every command MUST be listed in the machine-readable catalog (`studio --help --json`) with parameter and
  output schemas, side-effect class, exit codes and at least one runnable example; the catalog page is regenerated.
- **FR-012**: The commands MUST work offline only: no provider, no network, no spend; outputs contain no credentials,
  prompts or transcripts.

### Key Entities

- **Branch**: a named line of versions (main, draft, alternative) with a head version.
- **Version (revision)**: an immutable stored state of the song with content hash, author, operation and parents.
- **Staged merge report**: target, incoming and ancestor versions, items taken, conflicts (kind, identity, reason),
  renumbered notes, and, after a commit, the stored version.
- **Candidate**: an assistant's saved version on a non-main branch, identified by version id and content hash.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On every merge and promote fixture (clean merge, candidate promotion), the version stored by the studio
  family equals the R6-025 command's and the studio path's on all six compared facts (100% agreement).
- **SC-002**: On the restore fixture, the restored version equals the studio restore path's version and 100% of the
  earlier versions remain present with unchanged content hashes.
- **SC-003**: 100% of the negative cases (promote without the flag or the branch, stale base, conflicted merge,
  locked region, wrong candidate hash, nothing to restore, unknown target) refuse with the documented code and leave
  the workspace byte-identical (persistent host) or every branch head unchanged (in-memory host).
- **SC-004**: The two named tests `core.r6_studio_branch` and `cli.r6_studio_branch` pass, and the existing R6-025
  tests (`cli.r6_ws_promote_merge`, `mcp.r6_promote_merge`) stay green.

## Assumptions

- R6-025 (MG-654) defines the merge and promote checks and diagnostics; this feature exposes them in the studio family.
- The studio's branch switch is view state only; on the command line "switch" verifies the target and reports its
  state, and writes nothing.
- Offline only; 0 USD; no provider is contacted.
