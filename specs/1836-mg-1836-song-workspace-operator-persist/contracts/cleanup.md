# Contract: song-backup-guard and worktree_cleanup.cmake

`mg_repo_check song-backup-guard --worktree DIR --backup DIR [--self-test]`
`cmake -DWORKTREE=DIR -DBACKUP=DIR -DCHECK=<mg_repo_check> -P cmake/worktree_cleanup.cmake`

| Case | Guard exit | Worktree |
|------|-----------|----------|
| all listed songs present, same hash | 0 | removed (normal removal) |
| no index | 0 (0 songs) | removed |
| any absent or differing | 1, every file named | unchanged |
| malformed index, holdout path, missing backup, overlap | 2 | unchanged |
| normal removal refuses (uncommitted changes) | script exit 2 `remove_refused` | unchanged |

The backup is only read. Nothing outside WORKTREE is removed. No network.
