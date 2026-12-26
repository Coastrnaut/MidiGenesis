# Data Model: MG-4730

| Entity | Fields | Rules |
|---|---|---|
| Found song | path below the worktree, tracked, indexed | endings `.mid`, `.mgl`, `.mgchart`, any letter case; no path with the closed word |
| Tracked list | paths, separated by a zero byte | made by the script in a temporary file, deleted afterwards |
| Verdict | absent, sha256 differs, confirmed | confirmed needs the same path, size and SHA-256 |

Exit codes: 0 all confirmed; 1 at least one song isn't; 2 refused (arguments, unreadable, closed folder, malformed index).
