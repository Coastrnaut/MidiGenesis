# Feature Specification: Songs in no index block the removal of a worktree

**Feature Branch**: `spec/uncertain-sends`

**Created**: 2026-12-25

**Status**: Draft. No wording for product users; the messages are for people and agents who maintain the repository.

**Input**: MG-4730 (lost work). Removing a worktree must not delete songs that no index lists. Look for song files git doesn't track, ignored folders included, and refuse
by name any that isn't in the backup with the same bytes. Never list or open the closed folders.

## Words

- **Song file**: a file ending in `.mid`, `.mgl` or `.mgchart`, in any letter case.
- **Index**: `songs/index.csv` of an experiment entry (MG-3456).
- **Closed folder**: a folder whose name holds the sealed word of the project. It is never listed or opened.
- **Guard**: `mg_repo_check song-backup-guard` (MG-1836).

## Facts at 59a1d5d98b

- The guard reads only what an index lists. Without an index it reports "OK 0 songs in 0 indexes" and the worktree is removed (self-test `no-index`,
  tools/repo_check/checks/song_backup_guard.cpp; case `noindex` in tests/repo_check/song_backup/song_backup.cmake).
- `cmake/worktree_cleanup.cmake` then runs `git worktree remove` without force. Git refuses when untracked files are there, but deletes **ignored** files without a
  word. Songs lie mostly in ignored folders such as `out/`.
- The guard passes a closed folder silently, and the removal deletes it.

| What else removes a worktree or its files | Guard today |
|---|---|
| tools/evidence/cleanroom.cpp:301-307: its own temporary worktree, with force, then the rest of the folder | none |
| tools/evidence/equiv_run.cpp:28-30: the same | none |
| scripts/experiments/evidence.py:1748 and scripts/experiments/e26/analysis.py:57: the same | none |
| A person or agent typing `git worktree remove`, as CLAUDE.md says | none |
| cmake/agent_slot.cmake, release: detaches only, deletes no worktree | not needed |
| cmake/idle_builds.cmake: deletes build folders in worktrees | none for songs |
| cmake/gate.cmake, prune of temporary folders: not worktrees; keeps protected entries | outside |

## Clarifications

### Session 2026-12-25

Writer's defaults, reversible; nobody could be asked.

- Q: What about song files that tests wrote into a build folder? → A: they are named like all others. The guard can't know who made a file. Whoever is sure deletes
  the build folder first.
- Q: Must the backup hold the file at the same place? → A: yes, the same path below the worktree, with the same SHA-256, as for indexed songs.
- Q: What about songs that git tracks? → A: they are safe when git has the same bytes. The normal removal already refuses changed ones.
- Q: What about a closed folder in the worktree? → A: if git tracks a folder of that name there, nothing changes. Otherwise the removal is refused, as its content can't
  be checked. The message doesn't give its name.
- Q: What do the evidence tools do when their own temporary worktree is refused? → A: they keep it, name the files, and finish their report as "worktree not removed".

## User paths

```text
PATH cleanup-unindexed-song
INPUT: a worktree with one .mid in an ignored folder, no index; run the cleanup
SEES: "MISSING out/x/a.mid absent", "nothing may be removed"
STORED: worktree and file as before
KILL: not needed; the check only reads and runs before the removal
NOT: "OK 0 songs in 0 indexes" followed by a removal
TEST: repo_check.cleanup_unindexed_songs (new)
```

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song in no index survives (Priority: P1)

Someone tidies up old worktrees. In one lies a song that a test session wrote to `out/`, and nobody made an index.

**Why this priority**: a deleted song can't be brought back, and may have been paid for.

**Independent Test**: real git worktrees in a temporary folder, real cleanup script.

**Acceptance Scenarios**:

1. **Given** one `.mid` in an ignored folder, no index and no backup of it, **When** the cleanup runs, **Then** it refuses, names the file, and the file is still there.
2. **Given** the same file in the backup with the same bytes, **When** the cleanup runs, **Then** the worktree is removed.
3. **Given** a backup file of the same size with other bytes, **When** the cleanup runs, **Then** it refuses and says that they differ.
4. **Given** `.mgl`, `.mgchart` and `.MID` files, **When** the cleanup runs, **Then** each is treated the same.
5. **Given** several such files, **When** the cleanup runs, **Then** every one is named.
6. **Given** a song that git tracks unchanged, **When** the cleanup runs, **Then** it needs no backup.

---

### User Story 2 - Closed folders stay closed (Priority: P1)

**Independent Test**: planted folders with the word in several letter cases, one of them made unreadable, and a record of every folder opened.

**Acceptance Scenarios**:

1. **Given** a closed folder with a song in it, **When** the guard runs, **Then** the folder is neither listed nor opened, and no output names it.
2. **Given** a closed folder that git doesn't track, **When** the cleanup runs, **Then** it refuses and says that a folder can't be checked.
3. **Given** a closed folder that git tracks, **When** the cleanup runs, **Then** the removal isn't stopped by it.

---

### User Story 3 - Every way of removal uses the guard (Priority: P2)

**Independent Test**: plant a song in the temporary worktree of each tool; search the code for removals.

**Acceptance Scenarios**:

1. **Given** a song that isn't backed up in the temporary worktree of an evidence tool, **When** the tool ends, **Then** the worktree stays and the song is named.
2. **Given** a build folder with a song outside its test output, **When** the tool for idle builds would delete it, **Then** it is kept and named.
3. **Given** a new line in the code that removes a worktree without the guard, **When** the checks run, **Then** one fails and names the line.

### Edge Cases

- A folder or file can't be read: refused, never "OK".
- Links and junctions aren't followed; the removal takes away only the link.
- An empty song file: treated like any other.
- File names with spaces, umlauts or a line break; paths over 260 characters.
- The list of tracked files is missing: every song file counts as untracked, which is the safe side.
- A file appears between check and removal: the time is short, and git refuses untracked files; for ignored files this remains and is stated.
- An index lists a song and the walk finds it too: named once.
- The backup folder is missing: refused as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The guard MUST find every song file in the worktree, ignored and hidden folders included, except in closed folders and git's own data.
- **FR-002**: Each found file that git doesn't track MUST be in the backup at the same path with the same SHA-256; otherwise the removal MUST be refused.
- **FR-003**: Every refused file MUST be named, with "absent" or "sha256 differs", in a fixed order and once.
- **FR-004**: A closed folder MUST be recognised by its name before it is listed or opened. No path in it MUST appear in the output, nor in the list that git is asked for.
- **FR-005**: A closed folder that git doesn't track MUST stop the removal.
- **FR-006**: What can't be read MUST lead to a refusal.
- **FR-007**: The checks on indexed songs, the exit codes and the rule "never force" of MG-1836 MUST stay. Its folder isn't edited; this feature replaces its row "no index | 0 |
  removed".
- **FR-008**: The evidence tools MUST call the guard before they remove a temporary worktree, and MUST keep it on a refusal.
- **FR-009**: The tool for idle builds MUST name and keep a build folder with song files outside `Testing/`, its temporary folders and test output folders listed in one
  place.
- **FR-010**: A check MUST fail when code under cmake/, tools/ or scripts/ removes a worktree without the guard.
- **FR-011**: The guard MUST only read, start no program and use no network. The list of tracked files comes from the cleanup script.
- **FR-012**: The advice after a refusal MUST say how to back up (MG-1807) and never suggest force.

### Messages

| Case | Text |
|---|---|
| Not in the backup | MISSING out/x/a.mid absent |
| Other bytes | MISSING out/x/a.mid sha256 differs |
| Summary | song backup guard: 1 of 4 songs not confirmed in the backup; nothing may be removed |
| Closed folder | REFUSED closed_folder (this worktree holds a folder that may not be opened, so its content can't be checked) |
| Not readable | REFUSED unreadable out/x |
| Success | song backup guard: OK 3 songs in 1 indexes, 2 songs in no index |
| Advice | Copy the named files to the same path in the backup, then run the cleanup again. |

### Key Entities

- **Found song**: path, tracked or not, in an index or not.
- **Backup copy**: same path, bytes, SHA-256.

## Tests and planted faults

Planted logs: `C:/GIT/MidiGenesis-tmp/spec-uncertain/planted/`.

| Point | Test | Planted fault that turns it red |
|---|---|---|
| US1-1, FR-001 | `repo_check.cleanup_unindexed_songs` | The walk over song files left out (today's state) |
| US1-2 | same | Every untracked song refused |
| US1-3, FR-002 | same | Only the size compared |
| US1-4 | `governance.song_backup_guard_selftest` | Endings compared with letter case; `.mgchart` left out |
| US1-5, FR-003 | same | Stop at the first |
| US1-6 | `repo_check.cleanup_unindexed_songs` | The list of tracked files ignored |
| US2-1, FR-004 | `governance.song_backup_guard_selftest` with a record of opened folders | The name looked at after the folder is opened; letter case respected |
| US2-1, list from git | `repo_check.cleanup_unindexed_songs` | The exclusion left out of the git call |
| US2-2, FR-005 | same | Passed over silently (today's state) |
| US2-3 | same | Every closed folder refused |
| US3-1, FR-008 | `evidence.temporary_worktree_songs` | The guard not called |
| US3-2, FR-009 | `build.idle_builds_songs` | The search left out |
| US3-3, FR-010 | `governance.worktree_removal_guarded` | A line `worktree remove --force` added in tools/ |
| FR-006 | `governance.song_backup_guard_selftest` | An error while listing ignored |
| FR-007 | `repo_check.cleanup_requires_song_backup` | An exit code changed |
| FR-011 | `governance.song_backup_guard_selftest` (hash of the backup) | A file written to the backup |
| FR-012 | `repo_check.cleanup_unindexed_songs` | The advice left out |

## Success Criteria *(mandatory)*

- **SC-001**: 0 untracked song files deleted without a copy of the same bytes, over all planted cases.
- **SC-002**: 0 closed folders listed or opened, counted by the record of opened folders.
- **SC-003**: 100 % of the code places that remove a worktree call the guard.
- **SC-004**: 100,000 files in a worktree are looked through in under 60 seconds, without the hashing of songs.

## Who owns what

| Feature | Owns |
|---|---|
| MG-4730 (this) | Songs in no index, closed folders at a removal, all ways of removal |
| MG-1836 (passed) | Indexed songs, the cleanup script and its exit codes |
| MG-1807 | The backup itself |
| MG-3456 | The index |
| MG-4426 | Temporary folders of the gate |

## Assumptions

- CLAUDE.md tells agents to run `git worktree remove`. The writer doesn't change it; the lead gets a proposed sentence.
- Commits that are only in a removed worktree are git's matter and outside.
