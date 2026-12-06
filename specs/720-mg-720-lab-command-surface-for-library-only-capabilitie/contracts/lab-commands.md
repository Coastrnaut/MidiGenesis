# Contract: `midigenesis_ws studio lab <capability>` (MG-720, R6-011)

Experimental research commands (help text: "experimental research command"); not in the user guide; no `midigenesis`
alias. Studio JSON envelope with `--json`, text lines otherwise. Exit codes: 0 ok (verdicts in `result.outcome`),
2 usage, 3 io, 5 validation. Offline: no provider, no connection, 0 USD.

| Command | Options | Usage errors (2) | Validation (5) |
|---|---|---|---|
| `lab arm` | `--arm A0\|A1\|A2\|A3\|P-text\|P-hint --prompt T --seed N [--prompt-id ID] [--tempo-hint BPM] [--genre-hint G] [--budget N] [--out F.mid]`; or `--replay REPORT --prompts SET [--budget N]` | `studio.usage.arm`, missing prompt/seed, bad number | `studio.validation.lab.arm` (generation failed), `studio.validation.lab.report`, `studio.validation.lab.prompts` (malformed or sealed holdout set) |
| `lab plant` | `--song F --transform T --level L --seed N [--song-id ID] [--compile-seed N] [--out F.mgproj\|F.mid] [--labels-out F.json]` | `studio.usage.transform`, level outside 1..4, bad seed | song parse/compile, `transform.no_source` etc. |
| `lab detect` | `--song F --detector motif\|development (--labels F \| --motif-track N --motif-bar B --motif-bars K) [--compile-seed N]` | `studio.usage.detector`, no motif source | `development.bad_motif`, `development.no_top_voice`, bad labels |
| `lab rank` | `--pool DIR --ranker pareto\|composite\|chebyshev\|sweep [--objectives id[:sense][:w],...] [--compile-seed N]` | `studio.usage.ranker`, bad objective | empty pool, `ranking.*` |
| `lab critic-ablation` | `--song F --seed N [--budget N] [--seeds K]` | bad numbers | `critic.*` |
| `lab critique-loop` | `--song F --seed N [--mode loop\|a1] [--rounds N] [--budget N]` | `studio.usage.mode` | `orch.*`, `critic.*` |
| `lab qd` | `--song F --seed N [--method quality_diversity\|novelty\|crowding] [--evaluations N]` | `studio.usage.method` | `diversity.*` |
| `lab retry` | `--script F [--automatic N] [--max N]` | bad numbers | `studio.validation.lab.script`, `ws.retry.limits` |

File read failures (song, pool, labels, script, prompts) exit 3; a missing `--replay` report is not an error: outcome
`not_available`, exit 0. Results are byte-identical for the same arguments (no wall time, ids or absolute paths).

Facade (mg_core, `include/midigenesis/evolution/lab_commands.h`, namespace `mg::labcmd`): `runArm`, `replayA0`,
`plant`, `detect`, `rank`, `criticAblation`, `critiqueLoop`, `qd`, `retry`; facade error codes `lab.arm`,
`lab.report`, `lab.prompts`, `lab.motif`, `lab.pool`, `lab.script` plus the library codes passed through.
