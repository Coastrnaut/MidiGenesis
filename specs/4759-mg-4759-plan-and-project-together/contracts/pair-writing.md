# Contract: files that one command writes together

## `mgl patch` and `mgl fill`

| Case | Exit | Files |
|---|---|---|
| success | 0 | plan, project and `project.bak` as before this feature |
| `--out-plan` = `--out-project`, `--out-plan` = project or patch file, `--out-project` = plan or patch file | 2 | nothing written |
| `--out-plan` = plan, `--out-project` = project | 0 | both replaced; a note on standard error names the backup |
| a file cannot be prepared or replaced | 3 | all as before, an older `project.bak` included; message ends `; both files are as before` |
| the plan cannot be put back | 3 | message ends `; 'PLAN' is new and couldn't be put back, 'PROJECT' is as before; the next 'mgl patch' or 'mgl fill' with these two files finishes the save` |
| the older backup cannot be put back | 3 | the reason also holds `; the backup 'PROJECT.bak' was changed and couldn't be put back` |

The two files are saved by MG-5271's `savePlanAndProject` (`src/core/plan_project_pair.cpp`). It keeps no copy of the earlier plan on the
disk: after a stop between the two files the plan is new, and the next patch or fill finishes the save.

## `mgl compile`, `mgl import`, `generate`

| Case | Exit | Files |
|---|---|---|
| success | 0 | as before this feature |
| a file cannot be prepared or replaced | 3 | all as before; message ends `; no file was changed` |

Not covered here: `preview`, `recipes compose`, `chart-import`, `midi-export` for a chart. MG-4846 writes their files together. `render --ab` already puts both files back.

The set rules are those of `specs/4754-mg-4754-port-files-never-replace-silently/contracts/output-files.md`.
