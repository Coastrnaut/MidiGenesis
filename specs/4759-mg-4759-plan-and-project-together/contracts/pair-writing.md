# Contract: `mgl patch` and `mgl fill` outputs

| Case | Exit | Files |
|---|---|---|
| success | 0 | plan, project and `project.bak` as before this feature |
| `--out-plan` = `--out-project`, `--out-plan` = project or patch file, `--out-project` = plan or patch file | 2 | nothing written |
| `--out-plan` = plan, `--out-project` = project | 0 | both replaced |
| a file cannot be prepared or replaced | 3 | all as before; message ends `; no file was changed` |
| a file cannot be put back | 3 | message ends `; new: ...; as before: ...` and names the kept earlier copy |

The set rules are those of `specs/4754-mg-4754-port-files-never-replace-silently/contracts/output-files.md`.
