# Contract: `mg_repo_check search`

`mg_repo_check search (PATTERN | --text TEXT | --name PART) [--under FOLDER] [--ignore-case] [--root DIR]`

Searches the files git tracks. `PATTERN` and `TEXT` are the same plain text; use `--text` when it starts with a dash.
`--under` is relative to the root, with `/` or `\`. `--name` compares with the file name, not the folder names.

```text
docs/a.txt:3:the matching line
1 match in 412 files
not searched: untracked and ignored files; 7 tracked files skipped (binary, link, missing or unreadable); 2 holdout paths; 0 key files
```

| Case | Output | Exit |
|---|---|---|
| matches | the matches, the number of matches, then `not searched: ...` | 0 |
| no match | `no match in <n> files`, then `not searched: ...` | 1 |
| no file was searched | `nothing searched: no searchable tracked file below <start folder>`, then `not searched: ...` | 2 |
| git gives no list | `nothing searched: git did not list the tracked files` | 2 |
| root or start folder with a holdout name | `refused: the root or the start folder is in a holdout location` | 2 |
| start folder outside the root | `refused: the start folder is outside the repository` | 2 |
| root cannot be resolved | `refused: the root folder cannot be resolved` | 2 |
| root is not a checkout of this repository | `refused: the root is not the top folder of a full checkout of this repository` | 2 |
| `--name` with a folder | `refused: --name takes a file name; give the folder with --under` | 2 |
| `--files` (a list from the caller) | `refused: the file list always comes from git` | 2 |
| none or several of PATTERN, `--text`, `--name`; empty text; unknown option | usage | 2 |

Other lines: `warning: cannot read <path>`, and after a name search `note: <n> folder names also contain this; --name
looks at file names only`.

`mg_repo_check search --self-test`: prints `search self-test: OK` after the planted cases of spec US1 and US2.
