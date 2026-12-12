# Studio auto group (MG-767, R6-096)

`midigenesis_ws studio auto <command> --project P ... --json` runs and inspects autonomous runs of the MG-758 loop
from the command line. Every envelope is `mg.studio.cli/1`. The group is offline: `--provider offline` with `--plan`
or `--provider mock` with `--mock-script`. Any other provider is refused before anything is written. No command
contacts a provider, spends money or promotes a draft. The Qt-free core host lists the group and refuses it, because
it has no persistent project (`studio.host.no_persistent_store`, exit 7). Handler: `src/cli/studio/studio_auto.cpp`. It
depends on mg_core; mg_core never includes the CLI (`governance.r6_auto_dependency_direction`).

## Commands

| command | side effect | params | result | outcomes |
|---|---|---|---|---|
| run | write: a new draft branch `auto/run-N`, an autonomous session on it, decision records | `--plan FILE` or `--mock-script FILE`, `--provider offline\|mock`, `--brief FILE`, `--budget JSON` {evaluations, requests, seconds, cost_micros}, `--stop JSON` {patience, margin, max_iterations}, `--arm loop\|best-of-n\|single\|resample\|greedy` (default loop), `--n 1..64` (best-of-n, default 8), `--seed`, `--continue-run N` | {run, arm, provider, outcome, branch, final_revision, iterations, evaluations, provider_requests, cost_micros (0), state_check, log_run, main_unchanged, candidates (best-of-n)} | satisfied, patience, max_iterations, budget_requests, budget_seconds, budget_cost, budget_evaluations, cancelled, plan_faults_only, plan_refused, plan_malformed, no_candidate, not_admitted |
| status | read | `--run N` | the run's `run_end` summary plus stopped_by_person | as run |
| log | read | `--run N` | {run, records[], chain {intact, first_bad, checked}} | none |
| curve | read | `--run N` | {run, points[] (MG-761 anytime points), final_revision} | none |
| faults | read | `--run N` | {run, taxonomy_version (mg-763/1), counts {code: n}, total} | none |
| stop | write: the session's cancel record | `--run N` | {run, stopped: true, outcome} | stopped |
| album (MG-768) | write: draft branches `auto-album/run-N` (album session), `auto-album/run-N/<id>` (tracks) and `auto-album/run-N/<id>/p<pass>` (repairs), decision records | `--album-brief FILE` (mg.auto.album_brief/1), `--scripts FILE` (mg.auto.album_scripts/1, with `--provider mock`), `--provider offline\|mock`, `--budget JSON` (whole album), `--stop JSON` (each track loop), `--passes 1..10` (default 3), `--album-patience 1..10` (default 1), `--seed` | mg.auto.album_run/1 {outcome, passes, track_runs, track_branches, budget_split, checks, held, repairs, branch, final_revision, log_run, evaluations, provider_requests, cost_micros (0)} plus provider, main_unchanged | satisfied, patience, max_album_passes, budget_requests, budget_seconds, budget_cost, budget_evaluations, cancelled, no_tracks |

Arms: `loop` is the check, repair and select loop with the MG-764 archive selector. `greedy` uses the greedy selector.
`resample` re-realises with a new seed instead of repairing. `single` realises, checks and stages once. `best-of-n`
realises the plan with seeds seed..seed+N-1, evaluates each, and then stages the best one through a `single` run at
its seed. Each candidate is written as a decision record.

Each run ends with a `run_end` decision record. It holds the result fields, the fault counts per MG-763 code and the
anytime points, so `status`, `curve` and `faults` can be rebuilt from the decision log alone.

The budget is checked before anything is written: cost_micros must be 0, requests 0..10,000, seconds 1..604,800 and
evaluations at least 1. `--budget` and `--stop` take inline JSON. `--brief`, `--plan` and `--mock-script` take files
of at most 1 MiB.

`--continue-run N` runs again on the session of run N. It is refused with `orch.auto.limit` when the person stopped
that run or when the run hit a limit.

## Exit codes (R6-061 table, no new number)

| exit | codes |
|---|---|
| 0 | every outcome (the verdict is `result.outcome`) |
| 2 | `studio.usage.*` (plan source, arm, n, run number, provider pairing, passes, album_patience, unknown flag) |
| 3 | `studio.io.*` (plan, brief or mock-script file unreadable), `ws.store.*` I/O |
| 4 | `studio.parse.*` (brief, budget, stop, mock script, album_brief, scripts) |
| 5 | `orch.auto.run_unknown`, `orch.auto.loop.*`, `orch.auto.log.*`, `orch.session.corrupt` |
| 7 | `orch.auto.provider_refused`, `orch.auto.limit`, `orch.auto.album.options`, `orch.auto.not_started`, `orch.session.*`, `orch.controls.*`, `orch.cancel.*`, `studio.host.no_persistent_store`, `ws.*` refusals |
| 9 | `orch.auto.budget_cap` |

Exits 8 and 10 never occur, because no provider is contacted. A failing loop step keeps the code of its own family.
There is no catch-all `orch.auto.internal`. Tests: `cli.r6_auto_run`, `cli.r6_auto_exit_codes`, `cli.r6_auto_batch`
(10 requests in `tests/r6/autonomy/cli/batch-10.jsonl` through `studio run --script`, run twice with byte-identical
results, under `mg_repo_check offline-probe watch`), `cli.r6_auto_no_promote`, `governance.r6_auto_dependency_direction`; `studio auto album`: `cli.r6_auto_album`,
`core.r6_auto_album_loop`, `core.r6_auto_album_locality` (contract
`specs/768-mg-768-autonomous-album-production-loop/contracts/auto-album.md`).
