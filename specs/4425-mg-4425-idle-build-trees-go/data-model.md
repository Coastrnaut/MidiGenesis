# Data Model: MG-4425

## Work folder (from `git worktree list --porcelain`)

| Field | Source | Rule |
|---|---|---|
| path | `worktree` line | first one is the main checkout: kept |
| branch | `branch` line, or none | none: idle rule only |
| locked | `locked` line | kept |
| moved | oldest entry of the branch's log differs from the tip | needed for "merged" |
| work | changed or unknown files; `MERGE_HEAD`, `CHERRY_PICK_HEAD`, `REVERT_HEAD`, `rebase-merge`, `rebase-apply` | kept |

## Build tree

| Field | Source |
|---|---|
| path | `<work folder>/build/<name>` with `CMakeCache.txt` |
| home | `CMAKE_HOME_DIRECTORY` in the cache; must be the work folder |
| last use | newest time of the files in research.md R4 |
| size | sum of the file sizes, links not followed |
| protected | number of entries with a protected name (topmost ones; nothing below is looked at) |
| marker | `mg-removal-started`, only during a removal |

States: kept, would go (dry run), removed, partly removed (protected entries left), incomplete (something could not be
removed; exit code 1).

## Token record `<token folder>/<token>.owner`

Line 1: the folder the command was started in. Line 2: the command. Written after the token is taken, removed before it
is given back. A record of a process that was killed stays, but counts only while the lock is held.
