# Contract: midigenesis_ws_mcp --grant-merge BRANCH

| Case | Exit | stderr | stdout |
|------|------|--------|--------|
| path-like name | 2 | `--grant-merge '<name>' is path-like (empty, . or .. segment, or a leading or trailing /)` | empty |
| no such (or archived) branch | 2 | `--grant-merge: no branch '<name>' in this workspace` | empty |
| existing branch | as before | ready line | replies |

# Contract: mgl.lint
Invalid plan (unreadable, or a lint error such as a duplicate theme name): `ok:false`, `errors >= 1`, findings with `rule`, `severity`, `line`.
