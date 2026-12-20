# Contract: `--evidence-record FILE`

Commands: `mg_evidence run-preflight`, `mg_evidence run` (usage strings gain `[--evidence-record FILE]`).

| Condition | Exit | Code / detail |
|---|---|---|
| with `--cleanroom-record` | 2 | usage error `evidence.usage.evidence_record` |
| FILE inside the root | 7 | `evidence_record_inside_root` |
| FILE missing / not an object / no `bin_root` / no `source_commit` | 7 | `wrong_build` |
| `--bin-root` differs from the record's folder | 7 | `wrong_build` |
| HEAD != `source_commit` | 7 | `not_freeze_head` |
| pass | 0 | `evidence_build` step detail `record <FILE>, bin_root <folder>` |

Nothing is written under the root in any row.
