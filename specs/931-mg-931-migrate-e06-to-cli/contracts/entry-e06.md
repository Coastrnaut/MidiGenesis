# Contract: `mg_evidence entry` for E06 (MG-931)

Shared shape: specs/930-mg-930-migrate-e02-to-cli/contracts/entry-e02.md.

| command | arguments | output |
|---|---|---|
| `entry describe` | `--entry E06` | mg.entry.describe/1 with SEED 20261203, P0 0.10, SIZES, PRINCIPALS, LOCK_SCOPE, STALE, LOCK_REASONS, HARMONY_ROLES, LEAD_ROLES, LOCK_BARS 2, FAR_BARS 2, RAW_TABLE_NOT_REPRESENTABLE, DEVIATIONS; methods binomial_exact, wilson, binomial_mde |
| `entry step` | `--entry E06 --step plan --run DIR --case ID` | pair plan (data-model.md) |
| `entry step` | `--entry E06 --step propose --run DIR --case ID --tag TAG` | MCP proposal score |
| `entry step` | `--entry E06 --step row --run DIR --case ID` | pair row |
| `entry analyze` | `--entry E06 --run DIR [--test-overrides FILE]` | result (writes cases-result.json) |

Exit codes and refusal codes as MG-930.

## Keys read (condition 9)
`info`: `result.head.revision`; `snapshot` file: `time.ppq`, `time.meters[].bar|numerator|denominator`,
`tracks[].id|role|notes` (note arrays [id, start, duration, pitch, velocity, ...]); `lock add`: `result.id|lock_id|lock`;
`edit apply`: envelope `ok`, `error.code`; `--help`: `result.commands[].id`; MCP `song.read`: `ok`, `data.revision_token`,
`data.score`, `error_code`; `song.propose`: `ok`, `data.candidate_revision|candidate_hash`, `error_code`;
`song.promote`: `ok`, `data.applied`, `data.semantic`, `data.conflicts[].reason`, `error_code`;
`lab lock-cases`: `cases`, `cases_sha256`.
