# Contract: MG-908 commands

| command | arguments | result | exits |
|---|---|---|---|
| `registry check` | `[--root DIR] [--registry FILE]` | evidence_check.v1 | 0, 3 unreadable, 5 malformed |
| `registry write` | `[--root DIR] [--registry FILE]` | {written, sha256, entries} | 0, 3, 5 |
| `registry order` | `[--root DIR] [--registry FILE]` | {order} | 0, 3, 5 (cycle) |
| `registry reuse-key` | `[--root DIR] [--registry FILE] [--entry Exx]` | {entries:[...]} | 0, 2, 3, 5 |
| `selfcheck RUN` | `[--phase pre\|post\|all] [--dev-bin DIR \| --bin-root DIR] [--root DIR] [--registry FILE] [--probe-cmd JSON] [--observer EXE]` | selfcheck.v1 | 0 (verdict in outcome), 2, 3 |
| `transcript verify` | `--session NAME [--sessions DIR] [--root DIR] [--chain] [--schema]` | verdict | 0 (verdict in outcome), 2, 3 |

Every command first applies the secret-like refusal: exit 5, `evidence.validation.secret_like`, "argument N looks
like a credential". Default paths are those of the Python tools: the registry is
scripts/experiments/evidence_registry.json and the sessions folder is out/r6-operator.
