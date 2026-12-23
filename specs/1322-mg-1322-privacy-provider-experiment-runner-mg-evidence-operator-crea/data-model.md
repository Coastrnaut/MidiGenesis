# Data model: MG-1322

## Journal lines (attempts.jsonl, existing, append-only)

New optional fields, written only on rerun lines:

| Field | Type | Rule |
|---|---|---|
| attempt | integer | 2 on a rerun's `started` and terminal line; absent means 1 |
| rerun_of | integer | 1-based line number of the interrupted `failed` line it reruns |

Rerun artifact name: `<attempt id>-a2-<artifact name>` (attempt 1 keeps `<attempt id>-<artifact name>`).

## Rerun eligibility (kit run --resume --rerun-interrupted)

A cell is rerun when all hold: mode in {offline_development, mock, replay}; its journal has a `failed` line with code
`evidence.kit.interrupted` and no finish line of its own after it; it has no line with `attempt` 2; no non-`.part` file `artifacts/<id>-*` exists.
paid, local_model: exit 7 `evidence.kit.rerun_not_allowed` before any write. `--rerun-interrupted` without `--resume`:
exit 2 `evidence.usage.argument`. dry_run: option accepted, nothing rerun (no dry-run cell is ever interrupted with an
output).

A rerun whose preparation fails before its start gets one `failed` line with `attempt` 2 and `rerun_of` and no `started`
line. That was its second attempt: neither this resume nor a later one starts it.

## Campaign check rules (`mg.kit.campaign_check/1`)

| # | Code | Fails when |
|---|---|---|
| C1 | `evidence.kit.campaign.no_result` | a planned cell has no result (no ok line with its output, or in dry_run no `not_sent` line) |
| C2 | `evidence.kit.campaign.extra_output` | a cell has more than one output (index rows or artifacts) or more than one ok line |
| C3 | `evidence.kit.campaign.replayed` | a cell has a `started` line after a finish line of the same cell (any status but `planned` and `started`, the `evidence.kit.interrupted` record of a resume excepted) |
| C4 | `evidence.kit.campaign.attempts` | a cell has more than 2 attempts, or an attempt 2 without an interrupted attempt 1 |
| C5 | `evidence.kit.campaign.calls` | an attempt's `spy.mock_calls` exceeds its operation's `maxCalls` |
| C6 | `evidence.kit.campaign.output_size` | an output's bytes exceed its operation's `maxOutputBytes` |
| C7 | `evidence.kit.campaign.budget` | the plan's requested budget is not 0 in a no-send mode |
| C8 | `evidence.kit.campaign.orphan_output` | an output file has no ok line (output without a finish line) |

Malformed: no plan.json, plan_sha256 mismatch, unreadable journal (a torn last line is ignored as in kit run), unknown
operation: exit 3 `evidence.kit.campaign.malformed`.

## Report

`schema` `mg.kit.campaign_check/1`, `verdict` pass|fail, `mode`, `planned`, `with_one_result`, `with_none`,
`with_more`, `replayed`, `cells[]` {`attempt_id`, `attempts`, `outputs`, `mock_calls`, `max_calls`, `bytes`,
`max_bytes`}, `reasons[]` {`code`, `attempt_id`, `message`}. Compact canonical JSON, LF.
