# Feature Specification: Songs in no index block the removal of a worktree

**Feature Branch**: `feat/mg-4730-safe-removal`

**Created**: 2026-12-25

**Status**: Repaired after the outside judge's report of 2026-12-25 (6 blocking points). No wording for product users; the messages are for people and agents who maintain the
repository.

**Input**: MG-4730 (lost work). Removing a worktree must not delete songs that no index lists. Look for song files, ignored folders included, and refuse by name any that
neither Git nor the backup has with the same bytes. Never list or open the closed folders. Every place that removes a worktree uses the same check.

## Words

- **Song file**: a file ending in `.mid`, `.midi`, `.mgl`, `.mgchart`, `.mgproj` or `.mgarchive` (the whole song in one file), in any letter case.
- **Index**: `songs/index.csv` of an experiment entry (MG-3456).
- **Closed name**: a name that holds the sealed word of the project, in any letter case. **Closed folder**: a folder with a closed name. The guard never lists or opens one.
- **Guard**: `mg_repo_check song-backup-guard` (MG-1836).
- **Reachable commit**: the commit of the worktree when a branch, remote branch or tag contains it; otherwise its nearest ancestor that one of them contains.
- **In Git**: the reachable commit has a file at the same path with exactly the same bytes. The one allowed difference is Git's own line-end conversion, and only when it can
  be undone exactly (every line of the file ends with CR LF, and the file with LF alone is the commit's).
- **Build tree**: a real folder `build/<name>` of the worktree whose `CMakeCache.txt` was made for this worktree.
- **Test output folder**: a folder directly in a build tree whose name is in the list in the contract.
- **Link**: a symbolic link or a Windows junction.

## Facts at 59a1d5d98b, and measured on 2026-12-25

- The guard reads only what an index lists. Without an index it reports "OK 0 songs in 0 indexes" and the worktree is removed (self-test `no-index`,
  tools/repo_check/checks/song_backup_guard.cpp; case `noindex` in tests/repo_check/song_backup/song_backup.cmake).
- `cmake/worktree_cleanup.cmake` then runs `git worktree remove` without force. Git refuses when untracked files are there, but deletes **ignored** files without a
  word. Songs lie mostly in ignored folders such as `out/`.
- Git can be told not to look at a tracked file (`assume-unchanged`), and `--force` skips its check, so "Git would have refused" isn't enough for a changed tracked song.
- The guard passes a closed folder silently, and the removal deletes it. Git itself tracks 5 closed folders in every worktree, so refusing for each of them without
  looking further would stop every removal.
- Git tracks 1,567 song files and one index (a test file) in every worktree. The guard asks for the songs of that index in the backup, so today it can refuse a clean worktree.
- Git 2.55 for Windows doesn't follow a junction when it removes a worktree: the songs behind it stay, Git reports success, and the junction and the folders above it
  stay on disk.
- 161,093 song files lie in the build folders of about 48 real worktrees. All but about 380 lie in the 14 folders into which the tests write. The others were made by hand in
  folders such as `ctl-dev` or directly in the build tree.

| What else removes a worktree or its files | Guard today |
|---|---|
| tools/evidence/cleanroom.cpp:301-307: its own temporary worktree, with force, then the rest of the folder | none |
| tools/evidence/equiv_run.cpp:28-31: the same, in a destructor | none |
| scripts/experiments/evidence.py:1748 and scripts/experiments/e26/analysis.py:57: the same | none |
| A person or agent typing `git worktree remove`, as CLAUDE.md says | none |
| cmake/agent_slot.cmake, release: detaches only, deletes no worktree | not needed |
| cmake/idle_builds.cmake: deletes build folders in worktrees | none for songs |
| cmake/gate.cmake, prune of temporary folders: not worktrees; keeps protected entries | outside |

## Clarifications

### Session 2026-12-25

Answers 1 to 5 are the lead's rulings on the judge's six blocking points; the rest are reversible defaults, as nobody could be asked.

- Q: When is a song safe? → A: when it is in Git (see Words) or was backed up and the backup was checked (same path, same SHA-256). It doesn't matter whether the song is
  tracked, untracked or ignored. A changed tracked song isn't safe, and force doesn't get past that.
- Q: What about a closed folder? → A: the removal is refused when Git doesn't track the folder, or when it holds anything that Git doesn't have. The message says so without the
  folder's name or content. Only Git compares its own tracked closed folders, as it does at every removal; the answer is yes or no.
- Q: How do the other places use the guard? → A: `cmake/worktree_cleanup.cmake` gets one check-only mode, and every place calls it. A refusal has its own result, which
  isn't a failure of the run.
- Q: Which folders with test songs are exempt? → A: only the test output folders in a build tree, from one list used by the cleanup and by the tool for idle builds. Tests write
  these songs, and running the tests makes them again. The list doesn't cover the build tree itself, `Release/` or a folder made by hand.
- Q: What about files with a closed name, and links? → A: a song file with a closed name is treated like a closed folder. A link is never followed. A junction, or anything
  else that is neither a file, a folder nor a symbolic link, stops the removal, because Git doesn't take it away; a symbolic link goes as a link. When unsure, refuse.
- Q: Must the backup hold the file at the same place? → A: yes, the same path below the worktree, with the same SHA-256, as for indexed songs.
- Q: Why also `.midi` and `.mgproj`? → A: the program reads and writes both as songs (src/cli/ws_cli.cpp). A song workspace (a folder with a database) isn't recognised by its
- Q: Why also `.mgarchive`? → A: `midigenesis_ws export` writes the whole song into that one file, so losing it can lose the song (outside reader, 2026-12-26).
  ending and stays outside; see Assumptions.
- Q: What about an index that is in Git? → A: Git keeps it, so its list isn't asked for in the backup. The songs beside it are checked like all others.
- Q: What do the evidence tools do without a backup folder? → A: every song that isn't in Git is refused. They keep the worktree and name the files.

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
3. **Given** a backup file of the same size with other bytes, or a copy that was broken off, **When** the cleanup runs, **Then** it refuses and says that they differ.
4. **Given** `.midi`, `.mgl`, `.mgchart`, `.mgproj`, `.mgarchive` and `.MID` files, **When** the cleanup runs, **Then** each is treated the same.
5. **Given** several such files, **When** the cleanup runs, **Then** every one is named.
6. **Given** a song that is in Git, **When** the cleanup runs, **Then** it needs no backup.
7. **Given** a tracked song whose bytes were changed, also when Git was told not to look at it, **When** the cleanup or its check-only mode runs, **Then** it refuses and
   names the song.
8. **Given** a song in a commit that no branch or tag contains, **When** the cleanup runs, **Then** it refuses and names the song.
9. **Given** test songs in a test output folder of a build tree, **When** the cleanup runs, **Then** they don't stop it. **Given** a song elsewhere in the same build tree,
   or a folder that only looks like a build tree, **Then** the song is named and the removal refused.
10. **Given** a junction to a folder with a song, **When** the cleanup runs, **Then** it refuses and names the junction, and the song behind it is still there.

---

### User Story 2 - Closed folders stay closed (Priority: P1)

**Independent Test**: planted folders with the word in several letter cases, one of them holding a file that would stop the guard if it were read, and a record of every folder
opened.

**Acceptance Scenarios**:

1. **Given** a closed folder with a song in it, **When** the guard runs, **Then** the folder is neither listed nor opened, and no output names it.
2. **Given** a closed folder that git doesn't track, **When** the cleanup runs, **Then** it refuses and says that a folder can't be checked.
3. **Given** a closed folder that git tracks and that holds nothing else, **When** the cleanup runs, **Then** the removal isn't stopped by it.
4. **Given** the same folder with one ignored, untracked or changed file, **When** the cleanup runs, **Then** it refuses and names neither folder nor file.
5. **Given** a song file with a closed name that isn't in Git, **When** the cleanup runs, **Then** it refuses without the name.

---

### User Story 3 - Every way of removal uses the guard (Priority: P2)

**Independent Test**: plant a song in the temporary worktree of each tool; search the code for removals.

**Acceptance Scenarios**:

1. **Given** a song that isn't safe in the temporary worktree of an evidence tool, **When** the tool ends, **Then** the worktree stays, the song is named, and the tool's own
   verdict is the same as without the song.
2. **Given** a build tree with a song outside its test output folders, **When** the tool for idle builds would delete it, **Then** it is kept and the song is named.
3. **Given** a new line in the code that removes a worktree without the check, **When** the checks run, **Then** one fails and names the line.
4. **Given** that the check can't run (program, script or Git missing), **When** a tool would remove its worktree, **Then** the worktree stays.

### Edge Cases

- A folder or file can't be read: refused, never "OK".
- An empty song file: treated like any other.
- File names with spaces, umlauts or a line break; paths over 260 characters. A closed name with a semicolon, bracket or line break is refused without asking Git.
- Git's list is missing or can't be read: no song counts as in Git, which is the safe side.
- A folder that isn't a worktree of its own (a worktree that was made only in part): the same.
- A closed folder inside a test output folder: not looked for, as these folders aren't entered. Tests make such names themselves.
- A symbolic link to a song: passed over. The removal takes away only the link.
- A file appears between check and removal: the time is short, and git refuses untracked files; for ignored files this remains and is stated.
- An index lists a song and the walk finds it too: named once.
- The backup folder is missing: refused as today.
- Git reports success but the folder is still there: the cleanup says so and doesn't call it removed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The guard MUST find every song file in the worktree, ignored and hidden folders included, except in closed folders, git's own data and test output folders.
- **FR-002**: Each found song MUST be in Git or in the backup at the same path with the same SHA-256; otherwise the removal MUST be refused. This holds for tracked,
  untracked and ignored songs alike, and before every forced removal.
- **FR-003**: Every refused song MUST be named, with "absent" or "sha256 differs", in a fixed order and once.
- **FR-004**: A closed name MUST be recognised before the entry is listed or opened. No closed name and no path in a closed folder MUST appear in the output, nor in the list of
  songs that git is asked for.
- **FR-005**: A closed folder, or a song file with a closed name, MUST stop the removal when git doesn't track it or when it holds anything that isn't in the reachable commit.
  When git doesn't track it, git isn't asked to look into it either.
- **FR-006**: What can't be read, and any entry that is neither a file, a folder nor a symbolic link, MUST lead to a refusal. Links MUST never be followed, neither by the
  check nor by the removal.
- **FR-007**: The checks on indexed songs, the exit codes and the rule "never force" of MG-1836 MUST stay. Its folder isn't edited. This feature replaces its row "no index | 0 |
  removed", exempts an index that is in Git, and changes the self-test cases `no-index` (new success line) and `holdout-not-entered` (exit 2 instead of 0).
- **FR-008**: `cmake/worktree_cleanup.cmake` MUST have one check-only mode with the same answer as the cleanup, that removes nothing. The four evidence places MUST call it before
  every forced removal and before deleting the rest of the folder, and MUST keep the worktree on every answer other than "safe". They MUST NOT try again after a refusal.
- **FR-009**: The refusal MUST have its own result in each evidence tool (table "Results of a refusal"). It MUST NOT count as a failed step or build, and MUST be printed.
- **FR-010**: The tool for idle builds MUST name and keep a build tree with song files outside the test output folders.
- **FR-011**: A check MUST fail when code under cmake/, tools/ or scripts/ gets a new line that removes a worktree. It counts, in each file that speaks of worktrees, the
  lines with git's removal and with deletion of whole folders, against a reviewed list with a reason for each file.
- **FR-012**: The guard MUST only read, start no program and use no network. Git's list comes from the cleanup script. The guard writes only the file that the script asks for with
  the closed names; it lies in a temporary folder of the script's own, which is deleted on every way out.
- **FR-013**: The advice after a refusal MUST say how to back up (MG-1807) and never suggest force.

### Messages

| Case | Text |
|---|---|
| Neither in Git nor in the backup | MISSING out/x/a.mid absent |
| Other bytes in the backup | MISSING out/x/a.mid sha256 differs |
| Summary | song backup guard: 1 of 4 songs not confirmed in the backup; nothing may be removed |
| Closed name | REFUSED closed_name (this worktree holds a folder or song file that may not be opened, and Git doesn't have all of it; it was not looked at) |
| Not readable | REFUSED unreadable out/x |
| Junction or unknown entry | REFUSED link out/x (it is not followed; take the link itself away first) |
| Success | song backup guard: OK 3 songs in 1 indexes, 2 songs in no index, 1567 songs in Git |
| Check-only, safe | worktree_cleanup: safe to remove \<folder> (checked only, nothing was removed) |
| Folder still there | REFUSED remove_incomplete (Git took the worktree off its list, but \<folder> is still there; look at what is left) |
| Advice after MISSING | Copy the named files to the same path in the backup, then run the cleanup again. |
| Idle builds | kept, holds songs: out/a.mid, b.mgl (the first 5, then "and N more") |
| Evidence tools | worktree kept: \<folder>, followed by the lines above |

"Songs in no index" counts songs that needed the backup; songs in Git are counted apart.

### Results of a refusal

| Place | Result |
|---|---|
| Clean room | `worktree_removed: false` and `worktree_kept` with the lines; the outcome of the comparison and the exit code stay |
| Old and new run (`equiv run`) | `worktrees_kept` with side and lines in run.json; also printed when the run itself failed; the exit code stays |
| Evidence build | outcome `built` as before, plus `worktree_kept`; printed also when the build failed |
| Experiment E26 | `worktree_kept` in the arm; not a failed step. The entry is frozen: only new runs change, no recorded run and no hash |

Without a refusal every record keeps its present bytes.

### Key Entities

- **Found song**: path, in Git or not, in an index or not.
- **Backup copy**: same path, bytes, SHA-256.
- **Closed entry**: folder or song file; its name goes only to the cleanup script.

## Tests and planted faults

Planted logs: `C:/GIT/MidiGenesis-tmp/w-4730/planted/`.

| Point | Test | Planted fault that turns it red |
|---|---|---|
| US1-1, FR-001 | `repo_check.cleanup_unindexed_songs` | The walk over song files left out (today's state) |
| US1-2 | same | Every untracked song refused |
| US1-3, FR-002 | same | Only the size compared |
| US1-4 | `governance.song_backup_guard_selftest` | Endings compared with letter case; `.mgchart` left out; `.mgarchive` left out |
| US1-5, FR-003 | same | Stop at the first |
| US1-6 | `repo_check.cleanup_unindexed_songs` | Git's list ignored |
| US1-7 | same | A tracked song counted as safe by its path alone |
| US1-8 | same | The worktree's own commit used although nothing contains it |
| US1-9 | `governance.song_backup_guard_selftest` | The home folder in the cache not compared; the whole build tree exempt |
| US1-10, FR-006 | `repo_check.cleanup_unindexed_songs` | The junction passed over |
| US2-1, FR-004 | `governance.song_backup_guard_selftest` with a record of opened folders | The name looked at after the folder is opened; letter case respected |
| US2-1, list from git | `repo_check.cleanup_unindexed_songs` | The exclusion left out of the git call |
| US2-2, FR-005 | same | Passed over silently (today's state) |
| US2-3 | same | Every closed folder refused |
| US2-4 | same | Only "tracked" asked, not the content |
| US2-5 | same | Only folder names looked at |
| US3-1, FR-008, FR-009 | `evidence.temporary_worktree_songs` | The check not called; the refusal counted as a failed step |
| US3-2, FR-010 | `governance.r6_agent_slot_builds` | The search left out |
| US3-3, FR-011 | `governance.worktree_removal_guarded_selftest` | A line `worktree remove --force` added in tools/; a `remove_all` added in cleanroom.cpp |
| US3-4 | `evidence.temporary_worktree_songs` | A missing program read as "safe" |
| FR-006 | `governance.song_backup_guard_selftest` | An error while listing ignored |
| FR-007 | `repo_check.cleanup_requires_song_backup` | An exit code changed |
| FR-012 | `governance.song_backup_guard_selftest` (hash of the backup), `repo_check.cleanup_unindexed_songs` (temporary folder gone) | A file written to the backup |
| FR-013 | `repo_check.cleanup_unindexed_songs` | The advice left out |

## Success Criteria *(mandatory)*

- **SC-001**: 0 songs deleted that are neither in Git nor in the backup with the same bytes, over all planted cases.
- **SC-002**: 0 closed folders listed or opened by the guard, counted by the record of opened folders.
- **SC-003**: 100 % of the code places that remove a worktree call the check.
- **SC-004**: 100,000 files in a worktree are looked through in under 60 seconds, without the hashing of songs.

## Who owns what

| Feature | Owns |
|---|---|
| MG-4730 (this) | Songs in no index, closed folders at a removal, all ways of removal |
| MG-1836 (passed) | Indexed songs, the cleanup script and its exit codes |
| MG-1807 | The backup itself |
| MG-3456 | The index |
| MG-4425 (passed) | The other rules of the tool for idle builds |
| MG-4426 | Temporary folders of the gate |

## Assumptions

- CLAUDE.md tells agents to run `git worktree remove`. The writer doesn't change it; the lead gets a proposed sentence.
- A commit that only the removed worktree holds is Git's matter; its songs are checked all the same (US1-8). Whoever deletes a branch afterwards is outside this feature.
- Song workspaces (folders with a database), rendered audio and logs aren't song files here. The lead is told.
