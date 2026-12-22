# Contract: studio auto revise (MG-2720)

`midigenesis_ws studio auto revise --project P --plan FILE --constraint FILE --arm located-repair|resample
[--rounds 1..8 (default 4)] [--seed-base N (default 1000)] [--brief FILE] --json`

Side effect: write (new draft branch `auto/revise-N` from main, one agent-patch version). Never main, never a promote.
No provider flag; no provider is contacted.

Result (`mg.studio.cli/1` envelope, `result`):
`{run, arm, branch, revision, budget, evaluations, initial_distance, final_distance, satisfied, improved, cost_micros: 0,
record (midigenesis.r6.revision_arm.v1), record_sha256}`

Order of checks (nothing written before all pass): flags (2) -> files (3) -> JSON and MGL parse (4) -> constraint
against the plan and the initial realisation (5) -> host store (7) -> branch + commit.

| exit | codes |
|---|---|
| 0 | ok (verdict in `satisfied`, `improved`, `record.refused`) |
| 2 | studio.usage.params (catalog schema: missing --arm/--plan/--constraint, arm outside the enum, rounds above 8), studio.usage.rounds, studio.usage.seed_base, studio.usage.arm, studio.usage.constraint (handler, same checks for --params input) |
| 3 | studio.io.plan, studio.io.constraint, studio.io.brief |
| 4 | studio.parse.plan, studio.parse.constraint, studio.parse.brief |
| 5 | studio.validation.revision_bad_constraint, studio.validation.revision_initial, studio.validation.revision_timeline, studio.validation.revision_bad_options (the MG-682 `revision.*` codes passed through) |
| 7 | studio.host.no_persistent_store (Qt-free core host), ws.* refusals |

8 and 10 never occur. The version reason is `auto revise N <arm> record sha256 <hex>`.

## Whole-group matrix (AC-2)
Every catalog entry `auto *` is run on a success path and on each exit class it declares and can reach offline:
run (each arm, mock, continue), album, status, log, curve, faults, album-status, stop, revise. After every call main's
head equals main's head before the matrix; at the end main's history has no promote record.
