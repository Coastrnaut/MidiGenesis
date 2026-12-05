# CLI contract: MG-840 mg_ledger commands

Binary: `build/windows-msvc/Release/mg_ledger.exe` (Release build). Global option `--root DIR`
(repository root; default: the directory holding `.git` above the working directory).

| Command | Replaces | Exit codes | Output |
|---|---|---|---|
| `bind MG-NNN` | `python -I scripts/speckit_feature.py MG-NNN` | 0 bound; 2 unknown id; Spec Kit script exit code on its failure | as the Python tool |
| `premerge check [--repo D] [--branch R] [--base R] [--ledger-ref R \| --ledger F] [--feature MG-NNN]... [--all] [--from N] [--json]` | `premerge_check.py check` | 0 no finding, 1 findings, 2 usage/repository/ledger error | `CODE id path (detail)` lines + `premerge_check check: OK\|FAIL (n features in scope, x.x s)`; `--json` object |
| `premerge order BRANCH... [--repo D] [--base R]` | `premerge_check.py order` | 0, 2 | `i branch [golden: ...] [regenerate: ...]` |
| `premerge frozen [--repo D] [--rev R] [--ledger-ref R \| --ledger F] [--from N] [--all]` | `premerge_check.py frozen` | 0, 1, 2 | finding lines + summary |
| `generated-files list` / `check [--root D] [--all]` | `generated_files.py` | 0, 1 drift, 2 usage/missing | `GENERATED-DRIFT path (...)`, `generated_files check: OK\|FAIL` |
| `round bootstrap map [--proposal P] [--order mg_order\|r6] [--id-map-out P]` | `round6_bootstrap.py map` | 0, 1 refused | as Python |
| `round bootstrap plan-section [--proposal P] --out P` | `plan-section` | 0, 1 | as Python |
| `round bootstrap dry-run [--proposal P] [--ledger P] --workdir D` | `dry-run` | 0, 1 | as Python |
| `round amend map\|section\|apply\|dry-run ...` | `amend-map`, `amend-section`, `amend-apply`, `amend-dry-run` | 0, 1 | as Python |
| `amend-round6 [--manifest P] [--amendment NAME]` | `ledger.py amend-round6` | as ledger.py | as ledger.py |

Slot hook: `PREMERGE_COMMAND="<bin>/mg_ledger;premerge"` makes cmake/agent_slot.cmake call
`mg_ledger premerge check --repo <slot> --branch HEAD --base <BASE> [--feature MG-NNN]` unchanged.

No new exit codes: every command uses the codes of the Python tool it replaces (verdicts stay in the printed lines).
