# Data Model: MG-4730

| Entity | Fields | Rules |
|---|---|---|
| Found song | path below the worktree, in Git, indexed | endings `.mid`, `.midi`, `.mgl`, `.mgchart`, `.mgproj`, `.mgarchive`, any letter case; no path with the closed word |
| Git's list | mode, object id, path | only ordinary files (mode 100644 or 100755) and SHA-1 ids; anything else doesn't count as in Git |
| Closed entry | path | goes only into the `--closed-out` file; a path with a semicolon, bracket or line break is refused by the guard |
| Verdict | in Git, confirmed, absent, sha256 differs | confirmed needs the same path, size and SHA-256 |

Exit codes: 0 all safe; 1 at least one song isn't; 2 refused (arguments, unreadable, closed name, link, malformed index).

| Record | New field | Only when |
|---|---|---|
| cleanroom-report.json | `worktree_kept`: list of lines | the check refused |
| run.json of `equiv run` | `worktrees_kept`: list of `{side, lines}` | the check refused |
| result of the evidence build | `worktree_kept`: list of lines | the check refused |
| arm in steps.json of E26 | `worktree_kept`: list of lines | the check refused |
