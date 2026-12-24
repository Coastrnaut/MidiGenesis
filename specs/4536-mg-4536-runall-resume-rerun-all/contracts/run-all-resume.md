# Contract: `mg_evidence run-all --resume <run folder>` (changed by MG-4536)

| Case | Exit | Visible result | Stored |
|------|------|----------------|--------|
| plan.json `rerun_all` true, nothing else changed | as the run ends (0 when complete) | summary `rerun_all: true` | finished entries reused, folders and files unchanged; resume.json lists them in `reused` |
| plan.json `rerun_all` false or absent | as before | summary `rerun_all: false` | as before |
| plan.json missing, not a JSON object, or `rerun_all` not a boolean | 7 | `refused: ... plan.json ...`, code `evidence.refused.plan_unreadable` | nothing removed or written in the run folder |
| registry changed since the run (MG-971 JRS-013) | 0 | every stage runs again | resume.json `rerun` names every stage |
| `--resume` with `--rerun-all`, `--out` or `--dry-run` | 2 | `--resume excludes --out, --dry-run and --rerun-all` | nothing |
