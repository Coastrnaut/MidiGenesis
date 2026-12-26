# Contract: the guard and its callers

```text
mg_repo_check song-backup-guard --worktree DIR --backup DIR [--tracked FILE] [--closed-out FILE] [--tracked-closed yes] [--self-test]
mg_repo_check song-backup-guard --worktree DIR --list-only
```

| Worktree | Backup | Exit | Worktree afterwards |
|---|---|---|---|
| untracked song, no index | absent | 1 | unchanged |
| untracked song, no index | same bytes | 0 | removed |
| untracked song, no index | other bytes | 1 | unchanged |
| tracked song, unchanged | any | 0 | removed |
| no song at all | any | 0 | removed |
| closed folder, not tracked | any | 2 | unchanged |
| closed folder, tracked | any | as for the rest | as for the rest |
| something unreadable | any | 2 | unchanged |

This table replaces the row "no index" of MG-1836's contract; all its other rows stay. `--list-only` prints the found songs and exits 1 when there is one.
Every caller treats an exit other than 0 as "don't remove".
