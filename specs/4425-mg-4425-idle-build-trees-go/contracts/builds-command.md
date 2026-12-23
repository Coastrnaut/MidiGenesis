# Contract: `ACTION=builds`

```text
cmake -DACTION=builds [-DDELETE=ON] [-DBASE=main] [-DMERGED_HOURS=2] [-DIDLE_HOURS=72] [-DPROTECT=<name>,<name>]
      -P cmake/agent_slot.cmake
```

Standard output, one line for each tree, then the sum:

```text
builds: dry run, nothing is removed (-DDELETE=ON removes the trees marked "would go")
would go  18.3 GB  <tree>  branch feat/x is merged into main, last used 5 h ago
would go  17.9 GB  <tree>  last used 4 d ago; 2 entries with a protected name stay, so the folder stays too
kept      <tree>  changed files: 3, first: src/a.cpp
builds: 2 would go (36.2 GB), 1 kept
```

With `-DDELETE=ON` the words are `removed` in place of `would go`, and the sum is `builds: 2 removed (36.2 GB), 1 kept`.
`incomplete` replaces `removed` when entries could not be removed; the line gives their number.

| Reason for "kept" | When |
|---|---|
| `the folder this command runs in` | own folder |
| `locked in Git` | `git worktree lock` |
| `protected name: <name>` | folder, a folder above it, or `build/<name>` itself |
| `not a build tree of this folder` | no cache |
| `configured for another folder: <path>` | cache of another folder |
| `a build token is held and has no record of its folder` | older token script |
| `holds a build token` | record inside this folder or a command that names it |
| `unfinished <merge, rebase, cherry-pick or revert>` | Git state |
| `changed files: <n>, first: <path>` | changed or unknown to Git |
| `last used <time> ago` | younger than its limit |
| `a file name in <folder> can't be read safely` | semicolon in a name |
| `a program in it is running: <file>` | write probe or `/proc` |
| `Git can't read this folder` | any Git failure |
| `a link, not a build tree of this folder` | `build/<name>` is a link |
| `a gate has started` | with DELETE, a gate began after the command |

The main checkout is not listed. Exit codes: 0 done; 1 usage error, refusal (gate running with DELETE, quiet stretch, host
without a way to see running programs with DELETE) or an incomplete removal.
