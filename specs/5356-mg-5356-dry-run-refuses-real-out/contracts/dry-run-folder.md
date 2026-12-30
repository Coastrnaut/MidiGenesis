# Contract: a dry run and its output folder

| Command | Folder holds | Exit | Text |
|---|---|---|---|
| `mg_evidence run` with `--dry-run`, `--mock` or development binaries | a registered run, or a record of unknown kind | 7, `evidence.refused.out_holds_run` | "FOLDER holds the FILE of a registered run, or of one whose kind can't be read; nothing was changed. Name another --out folder." |
| `real_validation CMD --dry-run yes` | a run | 2 | `real.out_holds_run: FOLDER holds the FILE of a run; nothing was written. Name another --out folder for the dry run.` (as in MG-5229) |
| `real_validation CMD --dry-run yes --mock yes` | a run that isn't practice | 2 | the same |

After a refusal every file in the folder has the same bytes and no file was added. All other cases end as before.
