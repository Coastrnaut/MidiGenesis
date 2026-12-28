# Contract: the check, the guard and their callers

## One check for every place that removes a worktree

```text
cmake -DCHECK_ONLY=ON -DWORKTREE=DIR -DCHECK=<mg_repo_check> [-DBACKUP=DIR] [-DGIT=<git>] -P cmake/worktree_cleanup.cmake
cmake                 -DWORKTREE=DIR -DCHECK=<mg_repo_check>  -DBACKUP=DIR  [-DGIT=<git>] -P cmake/worktree_cleanup.cmake
```

| Exit | Check only | Cleanup |
|---|---|---|
| 0 | safe; nothing was removed | removed |
| 1 | at least one song isn't safe, each one named | the same, nothing removed |
| 2 | refused | the same, nothing removed (or `remove_incomplete`) |

Every caller treats any answer other than 0 as "don't remove", also when the program, the script, Git or CMake can't be started. Without `BACKUP` (check only) each song that isn't
in Git is "absent". The lines go to standard error, as before.

## Steps of the script, in this order

1. Find the reachable commit. If the folder isn't a worktree of its own, there is no list from Git (every song needs the backup).
2. Ask Git for the songs and song indexes of that commit, with the closed word left out, into a temporary folder of its own.
3. Call the guard once with `--tracked`, `--test-output` and `--closed-out`.
4. For each closed entry in the `--closed-out` file ask Git, in this order: is it tracked and is none of it hidden from Git's look (`assume-unchanged`, `skip-worktree`)? Is
   it the same as in the reachable commit? Is there nothing else in it? The first "no" refuses; an untracked entry is never looked into.
5. Delete the temporary folder, on every way out.
6. Only then, and not with `CHECK_ONLY`: the normal removal, and a look whether the folder is gone.

## The guard

```text
mg_repo_check song-backup-guard --worktree DIR (--backup DIR | --no-backup) [--tracked FILE] [--test-output NAME,NAME] [--closed-out FILE] [--self-test]
```

- `--tracked`: output of `git diff-tree -r -z` from the empty tree to the reachable commit. A list that can't be read is refused.
- `--closed-out`: the guard writes closed entries there, one path on each line, and says nothing about them. Without it the guard itself refuses (exit 2).
- Exit codes as before: 0 all safe, 1 at least one isn't, 2 refused. The guard starts no program.

| Worktree | Backup | Exit | Worktree after the cleanup |
|---|---|---|---|
| song not in Git, no index | absent | 1 | unchanged |
| song not in Git, no index | same bytes | 0 | removed |
| song not in Git, no index | other bytes, or a copy broken off | 1 | unchanged |
| tracked song, in Git | any | 0 | removed |
| tracked song, changed (also with `assume-unchanged`) | absent | 1 | unchanged |
| song in a commit that no branch or tag contains | absent | 1 | unchanged |
| no song at all | any | 0 | removed |
| closed folder, not tracked | any | 2 | unchanged |
| closed folder, tracked, nothing else in it | any | as for the rest | as for the rest |
| closed folder, tracked, with a changed, untracked or ignored file | any | 2 | unchanged |
| song file with a closed name, not in Git | any | 2 | unchanged |
| junction, or an entry of unknown kind | any | 2 | unchanged; the target as well |
| something unreadable | any | 2 | unchanged |
| index in Git, unchanged, also a file that is only named like one | any | its rows aren't asked for | as for the rest |
| such a file, changed or not in Git | any | 2, `REFUSED malformed_index <path>` | unchanged |

This table replaces the row "no index" of MG-1836's contract; all its other rows stay.

## Test output folders

One list, `MG_TEST_OUTPUT_FOLDERS` in `cmake/song_folders.cmake`, used by the cleanup and by `cmake/idle_builds.cmake`:

`Testing`, `artifacts`, `cli-artifacts`, `cli_generate_seed_determinism`, `evidence`, `ledger_cpp`, `oracles`, `r6-recorded`, `r8_baseline_repeatable`, `r8_musical_baseline`, `repo_check`,
`test-temp`, `tests`, `x1_census`, `x1_census_negative`, `x8_census`

They count only directly in a build tree (see Words). Measured on 2026-12-25: they hold all but about 380 of 161,093 song files in the build folders of about 48 worktrees, and every closed
folder found there in 12 build trees looked through. Tests write these folders and write them again. Everything else in a build tree is checked like the rest of the worktree, so the rule
is the same for both tools.
