# Contract: files that one command writes together

## `mgl patch` and `mgl fill`

| Case | Exit | Files |
|---|---|---|
| success | 0 | plan, project and `project.bak` as before this feature |
| `--out-plan` = `--out-project`, `--out-plan` = project or patch file, `--out-project` = plan or patch file | 2 | nothing written |
| `--out-plan` = plan, `--out-project` = project | 0 | both replaced; a note on standard error names the backup |
| a file cannot be prepared or replaced | 3 | all as before; message ends `; no file was changed` |
| a file cannot be put back | 3 | message ends `; new: ...; as before: ...` and names the kept earlier copy |

## `mgl compile`, `mgl import`, `generate`

| Case | Exit | Files |
|---|---|---|
| success | 0 | as before this feature |
| a file cannot be prepared or replaced | 3 | all as before; message ends `; no file was changed` |

Not covered: `preview`, `recipes compose`, `chart-import`, `midi-export` for a chart. When their second file fails, the first is already
new, and an older file of that name is lost without a word. `render --ab` already puts both files back.

The set rules are those of `specs/4754-mg-4754-port-files-never-replace-silently/contracts/output-files.md`.
