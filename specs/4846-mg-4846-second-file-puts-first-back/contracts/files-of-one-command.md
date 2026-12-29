# Contract: the files of one command

| Case | Exit: `chart-import`, `midi-export` | Exit: `recipes compose`, `preview` | Files |
|---|---|---|---|
| success | 0 | 0 | as before this feature |
| a file cannot be prepared or replaced | 6 | 3 | all as before; message ends `; no file was changed (NAMES)` |
| a file cannot be put back | 6 | 3 | message ends `; new: ...; as before: ...` and names the kept earlier content |
| all in place, the disk does not confirm it | 6 | 3 | all new; message ends `; all files are new (NAMES)` |

NAMES are the names as given on the command line, in the order of data-model.md, separated by a comma and a space. After a failed write the
standard output holds no `wrote` and no `manifest` line. Set rules:
`specs/4754-mg-4754-port-files-never-replace-silently/contracts/output-files.md`.
