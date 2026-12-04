# CLI contract: MG-652

All commands: `python -I scripts/<tool> ...`; exit 0 = no finding, 1 = findings, 2 = usage, repository or ledger error.
One finding per line (`<CODE> <id> <path|detail>`), then a summary line `<tool>: OK|FAIL ...`. Offline.

| Command | Options | Findings |
|---|---|---|
| `premerge_check.py check` | `--repo DIR`, `--branch REF` (HEAD), `--base REF` (main), `--ledger-ref REF` (base), `--ledger FILE`, `--feature ID` (repeatable), `--all`, `--from N` (644), `--json` | STALE, UNTICKED |
| `premerge_check.py order BRANCH...` | `--repo DIR`, `--base REF` | none (prints order; exit 0, 2 on unknown ref) |
| `premerge_check.py frozen` | `--repo DIR`, `--rev REF` (HEAD), `--ledger FILE`, `--ledger-ref REF`, `--from N`, `--all` | FROZEN-DRIFT, AMENDMENT-UNREFERENCED, NO-REVISION |
| `ledger.py lint` | `--before FILE`, `--base REV` (HEAD), `--from N` (644), `--no-frozen` | REOPEN-NO-REASON, ATTEMPT-NO-GATE, NO-START, FROZEN-DRIFT, AMENDMENT-UNREFERENCED, NO-REVISION |
| `generated_files.py list` | | none |
| `generated_files.py check` | `--root DIR`, `--all` | GENERATED-DRIFT |
| `speckit_feature.py MG-NNN` | | writes `started.json` once |
| `agent_slot.ps1 -Slot N -Release` / `-Check` | | refuses release on a non-zero check |
