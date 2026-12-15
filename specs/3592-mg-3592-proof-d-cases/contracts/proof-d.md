# Contract: proof D suite and record

Suite output: 26 lines (`<id> <verb> <kind> expected=<x> actual=<y> text=<yes|no> delta=<yes|no> <PASS|FAIL>`), then
`proof_d: 24/24 cases, round_trip: 2/2, real_calls: 0`. Exit 0 only when all pass and real_calls is 0.

Each verb's six cases: success, refusal, ambiguity, cancel, stale, and one more (Create: no-op decline; Ask: question
about a locked lane; Section edit: lock violation; Global change: scope leak attempt refused).

`studio proof-d record --project <dir> --run <id> [--out out/proof-d]`: writes out/proof-d/<id>/record.json and prints
the summary table for docs/lab/engineering/reports/proof-d-record.md; refuses `proofd.no_audit` when the project has no
provider audit and `proofd.over_cap` (reported, never hidden) when the proof budget shows more than 4 D sends or more than 24 in total (reads MG-3588's
proof budget record; a missing record refuses `proofd.no_budget`).
