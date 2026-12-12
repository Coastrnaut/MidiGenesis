# Contract: `mg_repo_check search`

`mg_repo_check search (--text <plain text> | --name <part of a file name>) [--under <folder>] [--ignore-case] [--root <dir>]`

`--under` is relative to the root, with `/` or `\`. `--name` compares with the file name, not the folder names.

```text
docs/a.txt:3:the matching line
1 match in 412 files (7 skipped, 2 holdout entries left out)
```

| Case | Output | Exit |
|---|---|---|
| ran, matches or none | matches, then the summary (`0 matches in <n> files ...`) | 0 |
| no file was searched | `nothing searched: <start folder> holds no searchable file` | 2 |
| start folder not found | `nothing searched: no folder <start folder>` | 2 |
| root or start folder at or below a left-out folder, or start folder outside the root | `refused: start folder is in a holdout location` or `refused: start folder is outside the repository` | 2 |
| neither or both of `--text` and `--name`, empty text | usage | 2 |

`mg_repo_check search --self-test`: prints `search self-test: OK` after the planted cases of spec US1 and US2.
