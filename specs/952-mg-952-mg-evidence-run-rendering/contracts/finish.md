# Contract: the `mg_evidence run` finish (MG-952)

The finish is part of `mg_evidence run --entry Exx` (contract specs/951-*/contracts/run-entry-cli.md). It has no
command of its own.

| step | output | on failure |
|---|---|---|
| render result.md | result.md (render_md bytes) | missing required key: exit 5 `technical_failure: missing_key <k> in result.json` |
| wording guard | one deviation line per finding; outcome and exit unchanged | n/a |
| deviations.md | header, lines or `none`, Notes, generated section | unwritable: exit 3 |
| raw_tables | manifest field | n/a |
| manifest.json | write_json form | non-finite value: exit 5 naming the field (declared); unwritable: exit 3 |
| `--evidence-dir` | five run files and runner-run.json | unwritable: exit 3, partial copy left (declared) |
| outcome line | `outcome: <o>[: reason]` on stdout | n/a |

Declared 5.3 field: runner-run.json `command`. The test prints `r7_run_rendering: OK` only when every comparison is
identical and each planted failing verdict failed as expected.
