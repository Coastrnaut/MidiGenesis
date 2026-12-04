# Feature Specification: CLI and MCP promote and merge

**Feature Branch**: `feat/mg-654-cli-mcp-promote-merge`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-654 (R6-025) CLI and MCP promote and merge. Why: theme T14 (Persistence measurement); informs paper reasons C09-R3 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: persistence experiments can be scripted (C09-R3). Acceptance scenarios: Promote and merge from CLI give the same revisions as the GUI path on fixtures; stale revisions are refused. Failure that must be detectable: CLI result differs from GUI path."

## Clarifications

### Session 2026-12-04

- Q: Is promotion ever autonomous? → A: No; the command requires an explicit flag naming the branch, as user promotion. (`--into BRANCH` on the command line; `--grant-merge BRANCH` at MCP host launch plus a matching `into` argument; FR-003, FR-008.)
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD. (FR-011.)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Merge a branch into a named target from the command line (Priority: P1)

A person or an experiment runner holding a song workspace wants to merge a draft or alternative branch into a named
target branch (normally `main`) from the workspace command line `midigenesis_ws`, with exactly the checks and the
result the studio's "Merge from branch" gives: a preview that writes nothing, a conflict report, refusal of locked
material, refusal of a stale target, and on acceptance one merge version whose content equals the version the studio
would store.

**Why this priority**: persistence experiments (C09-R3, theme T14) need to script merges without the GUI; without a
scripted merge that matches the studio, no persistence run can include merges.

**Independent Test**: on fixture workspaces, run `midigenesis_ws merge` (preview, then apply with the previewed target
token) on one copy and the studio merge path on an identical copy, and compare the resulting versions.

**Acceptance Scenarios**:

1. **Given** a fixture workspace whose draft branch changed material that main did not change, **When** the person runs
   `midigenesis_ws merge DIR --from <draft> --into main` without `--apply`, **Then** the command exits 0, reports the
   target token, the incoming version, the items that would be taken and an empty conflict list, and the workspace
   files are byte-identical before and after.
2. **Given** the same fixture and the target token from the preview, **When** the person runs
   `midigenesis_ws merge DIR --from <draft> --into main --base <token> --apply`, **Then** the command exits 0 and main
   has one new version of kind merge whose content hash, score hash and parent count equal those of the version the
   studio merge path stores on an identical fixture copy, with the incoming version as second parent.
3. **Given** a fixture where main moved after the preview, **When** the person applies with the old token, **Then** the
   command exits 7 with diagnostic `ws.service.stale` and nothing is written (main head unchanged).
4. **Given** a fixture where the draft changed a note of a track that is locked on main, **When** the person previews
   and then applies, **Then** the preview lists a conflict with reason `locked`, the apply exits 7 with
   `ws.merge.conflicts` and nothing is written.
4a. **Given** a fixture where the draft changed a note inside a section (a locked region) that is locked on main,
   **When** the person previews or applies, **Then** both exit 7 with `ws.merge.locked` and nothing is written.
5. **Given** a fixture where main and the draft changed the same note differently, **When** the person applies,
   **Then** the command exits 7 with `ws.merge.conflicts`, the conflict report names the note with reason
   `both_changed`, and nothing is written.
6. **Given** any merge command without `--into`, or `--apply` without `--base`, **When** it runs, **Then** it exits 2
   (usage) and nothing is written.

---

### User Story 2 - Promote an assistant candidate from the command line (Priority: P1)

A person or experiment runner wants to accept an assistant's saved candidate version into a named target branch from
the command line, with the studio's "Promote candidate" checks: the candidate must be an assistant's version whose
content equals the hash the person reviewed, the result is staged as a three-way merge, conflicts and locked material
are refused, a stale target is refused, and the stored version equals the one the studio would store.

**Why this priority**: autonomous and collaborative sessions leave work on draft branches; scripting their explicit
promotion is the second half of the persistence experiments.

**Independent Test**: on fixture workspaces with a candidate, run `midigenesis_ws promote` on one copy and the studio
promotion path on an identical copy and compare the resulting versions.

**Acceptance Scenarios**:

1. **Given** a fixture with an assistant candidate on a draft branch, **When** the person runs
   `midigenesis_ws promote DIR --candidate <rev> --hash <hash> --into main` without `--apply`, **Then** it exits 0,
   reports the staged changes and the target token, and writes nothing.
2. **Given** the same fixture and token, **When** the person applies with `--base <token> --apply`, **Then** it exits 0
   and main has one new version (kind merge, decision promote, candidate as second parent) whose content hash and score
   hash equal the version the studio promotion path stores on an identical copy.
3. **Given** a hash that differs from the candidate's content, **When** the person runs promote, **Then** it exits 7
   with `ws.promote.hash` and nothing is written.
4. **Given** a candidate revision authored by the person (not an assistant), **When** the person runs promote,
   **Then** it exits 7 with `ws.promote.candidate` and nothing is written.
5. **Given** main moved after the preview, **When** the person applies with the old token, **Then** it exits 7 with
   `ws.service.stale` and nothing is written.

---

### User Story 3 - Merge and promote through the MCP song tools under an explicit launch grant (Priority: P2)

A person who drives MidiGenesis through an MCP client (for example Claude Code over local stdio) wants the same merge
and promotion from the song-workspace MCP host, but only when they explicitly allowed it when starting the host by
naming the target branch (`midigenesis_ws_mcp --workspace DIR --grant-merge <branch>`). The tools `song.merge` and
`song.promote` must refuse without that grant, refuse any other target branch, refuse stale tokens, and report
conflicts, with the same stored result as the command line.

**Why this priority**: experiment runners and agents script the studio over MCP; the grant keeps promotion a person's
explicit decision.

**Independent Test**: in-process MCP server over a fixture workspace; call the tools with and without the grant and
compare the stored version with the command-line/studio result on an identical fixture.

**Acceptance Scenarios**:

1. **Given** a host started without `--grant-merge`, **When** a client lists the tools and calls `song.merge` or
   `song.promote`, **Then** neither tool is listed, the call is refused (unknown tool, or `mcp.permission.denied` where
   the tools are registered without the `project.mutate` grant) and nothing is written.
2. **Given** a host granted `--grant-merge main`, **When** a client calls `song.merge` with `into` = `main`, the target
   token from `song.read` and `apply` = true on a clean merge, **Then** main has one new merge version whose content
   hash equals the command-line result on an identical fixture.
3. **Given** the same grant, **When** a client names another target branch, **Then** the call is refused with
   `mcp.song.merge_target` and nothing is written.
4. **Given** the same grant, **When** a client applies with an old target token, **Then** the call is refused with
   `ws.service.stale` and nothing is written.
5. **Given** the same grant and a conflicting or locked change, **When** a client applies, **Then** the call is refused
   with `ws.merge.conflicts`, the result names each conflict, and nothing is written.
6. **Given** the same grant and an assistant candidate, **When** a client calls `song.promote` with the candidate's
   revision, hash, `into` = `main` and the token, **Then** main has one new promote version equal to the command-line
   result; a wrong hash is refused with `ws.promote.hash`.
7. **Given** the same grant, **When** a client calls either tool with `apply` = true and no `base_revision`, **Then**
   the call is refused with `mcp.song.base_required` and nothing is written.

### Edge Cases

- Incoming already contained in the target: refused with `ws.merge.nothing` (exit 7), nothing written.
- Unknown source branch, revision or version name: `ws.merge.unknown` (exit 2).
- Branches without a common ancestor: `ws.merge.no_ancestor` (exit 5).
- Workspace open in another session: `ws.cli.in_use` (exit 7) for `--apply`; preview still reads read-only.
- Malformed token passed to `--base`: refused (exit 2) before anything is written.
- Plan changes on the incoming side are never merged: reported as a `plan_not_merged` conflict.
- A change inside a locked region (locked section) cannot be staged at all: `ws.merge.locked` (exit 7) for preview and
  apply alike, as in the studio.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `midigenesis_ws merge DIR --from SOURCE --into TARGET [--base TOKEN --apply] [--json]` MUST stage a
  three-way merge of SOURCE (branch, revision id or named version) into TARGET (branch) and, without `--apply`, write
  nothing and report: target branch, target token, base (common ancestor) revision, incoming revision, items taken,
  conflicts (kind, identity, reason) and renumbered note ids; a preview exits 0 even when it lists conflicts (the
  verdict is in the report, not the exit code).
- **FR-002**: `midigenesis_ws promote DIR --candidate REV --hash HASH --into TARGET [--base TOKEN --apply] [--json]`
  MUST verify that REV is an assistant's version whose content hash equals HASH, stage it against TARGET and, without
  `--apply`, write nothing and report as FR-001.
- **FR-003**: Both commands MUST require `--into` naming the target branch explicitly (no default, no autonomous
  promotion); `--apply` MUST require `--base`; missing or malformed flags exit 2 and write nothing.
- **FR-004**: With `--apply`, both commands MUST refuse with `ws.service.stale` (exit 7) when `--base` differs from the
  target's current head token, and MUST refuse with `ws.merge.conflicts` (exit 7) while any conflict remains (including
  `locked` and `plan_not_merged`); a refusal writes nothing.
- **FR-005**: With `--apply` and no refusal, the command MUST store exactly one version as the person (the same
  compare-and-commit the studio uses), of kind merge with the incoming or candidate version as second parent and a
  merge or promote decision, and MUST report the new revision id, its token, sequence, content hash and score hash.
- **FR-006**: For identical fixture workspaces and inputs, the version stored by the command line MUST have the same
  content hash, score hash, kind, parent count, second parent and decision kind as the version the studio path stores.
- **FR-007**: Writes MUST take the project lock and pass the workspace health guard like every other write command;
  previews MUST open read-only and leave the workspace files byte-identical.
- **FR-008**: The MCP host `midigenesis_ws_mcp` MUST accept `--grant-merge BRANCH`; only with it are `song.merge` and
  `song.promote` permitted, and only for `into` equal to BRANCH (otherwise `mcp.song.merge_target`). Without the grant
  the tools are not offered (the default tool listing is unchanged) and a call is refused (unknown tool, or
  `mcp.permission.denied` by the permission policy where they are registered); nothing is written.
- **FR-009**: `song.merge` and `song.promote` MUST apply the same staging, hash, stale, conflict and lock checks as
  FR-001..FR-005, take `apply` (default false = preview only) and `base_revision` (required when applying, otherwise
  `mcp.song.base_required`), store the version as the person (whose launch grant named the branch), have
  closed input schemas that name no path, actor or file, and store the same version as the command line for identical
  inputs.
- **FR-010**: Diagnostic codes MUST map to the existing exit-code table (0, 2, 3, 4, 5, 6, 7); no new exit code.
- **FR-011**: Nothing in this feature contacts a provider or opens a network connection; mg_core is unchanged and stays
  Qt-free; the MCP tools stay Qt-free.

### Key Entities

- **Target token**: the revision token of the target branch head the person reviewed (printed by the preview, by
  `midigenesis_ws history --json` and by `song.read`).
- **Candidate**: an assistant's saved version (author `agent:<role>`) on a non-main branch, identified by revision id
  and content hash.
- **Staged merge preview**: target branch and token, ancestor, incoming revision, taken items, conflicts, renumbered ids.
- **Merge or promote version**: the single stored version (kind merge, parents, decision, content and score hash).
- **Merge grant**: the target branch the person named when starting the MCP host.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On every fixture of the named tests (at least one clean merge and one clean promotion), the command-line
  version equals the studio-path version on all six compared fields (content hash, score hash, kind, parent count,
  second parent, decision kind): 100% agreement.
- **SC-002**: 100% of stale-token, conflict, locked-region, wrong-hash and missing-flag cases are refused with the
  stated diagnostic and exit code and leave the target head unchanged.
- **SC-003**: Every preview leaves the workspace database file byte-identical (SHA-256 before = after).
- **SC-004**: The MCP tools are refused in 100% of calls without the grant or with another target branch, and with the
  grant store a version equal to the studio path on an identically built fixture (envelope hash, score hash, operation,
  parent count, second parent's content hash, decision kind), which SC-001 ties to the command line.
- **SC-005**: Named tests `cli.r6_ws_promote_merge` and `mcp.r6_promote_merge` pass; evidence (command, exit code, log
  sha256, revision, cli transcript) is under `.autonomy/evidence/MG-654/` and contains no credentials or provider data.
  Traceability: User Stories 1 and 2 (and the `--grant-merge` host flag) are covered by `cli.r6_ws_promote_merge`;
  User Story 3 by `mcp.r6_promote_merge`.

## Assumptions

- "The GUI path" means the studio's merge and promotion functions (stage, then the person's compare-and-commit on the
  target branch); the tests call that path directly on an identical fixture copy rather than driving widgets.
- Revision ids and timestamps differ between runs by design; equality is judged on content and structure (FR-006).
- Conflict resolution stays in the studio; the command line and MCP report conflicts and refuse.
- Offline only, 0 USD; no provider, network or credential involvement.
- Predecessor R6-001 (Round 6 bootstrap) is merged.
