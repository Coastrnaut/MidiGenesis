# Data model: MG-1350

## Inputs (read only; format owned by the paid-run client)

| Line | Fields used | Rule |
|------|-------------|------|
| `settings` | every field except `event`, `song_cap_usd`, `budget_profile_sha256`; `mock` for the label | exactly one, first line |
| `dispatch` | `key`, `request_hash` | key non-empty, digest 64 lowercase hex; a key at most once |
| `answer` | `key` | follows its dispatch |
| `failed` | `key`, `code`, `before_sending` | cap point when `before_sending` and a cap code (research R3) |
| `paused` | — | refuses (`resumed`) |
| other events (`checkpoint_backend`, `loop_*`) | ignored | loop runs are refused as `unsupported` when they hold `loop_dispatch` |

## Derived

- **Run**: settings (identity map), ordered dispatches `[(key, digest)]`, cap point `p` (1-based dispatch position, or
  none), mock flag.
- **Prefix**: the capped run's dispatches `1..p-1` (length `n = p-1`).

## Verdict (report)

| Field | Type | Notes |
|-------|------|-------|
| `schema` | `"mg.evidence.cap_prefix/1"` | |
| `verdict` | `pass` / `fail` / `refused` | exit 0 / 5 / 7 |
| `code` | string | `evidence.cap_prefix.*` or `evidence.refused.*`; absent on pass |
| `cap_point` | int | 1-based; absent when none |
| `cap_code` | string | the refusal code at the cap point |
| `prefix` | int | compared requests |
| `uncapped_dispatches` | int | |
| `position` | int | first differing position (fail) |
| `capped` / `uncapped` | `{key, request_hash}` | at `position` (fail) |
| `mock` | bool | from settings |

## State

Stateless: one read, one report. Nothing is written or remembered.
