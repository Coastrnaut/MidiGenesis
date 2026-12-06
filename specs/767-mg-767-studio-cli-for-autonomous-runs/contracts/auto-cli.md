# Contract: studio auto group (MG-767, R6-096)

Host: `midigenesis_ws studio auto <command> --project P ... --json` (envelope `mg.studio.cli/1`). The Qt-free core host
lists the group and refuses it without a persistent store (`studio.host.no_persistent_store`, exit 7).

| command | side effect | params | result | outcomes |
|---|---|---|---|---|
| run | write (draft branch, session, decision records) | brief, plan or mock_script, provider (offline/mock), budget {evaluations, requests, seconds, cost_micros}, stop {patience, margin, max_iterations}, arm (loop/best-of-n/single/resample/greedy), n (1..64, default 8), seed | {run, arm, provider, outcome, branch, final_revision, iterations, evaluations, provider_requests, cost_micros, state_check, log_run} | satisfied, patience, max_iterations, budget_requests, budget_seconds, budget_cost, budget_evaluations, cancelled, plan_faults_only, plan_refused, plan_malformed, no_candidate, not_admitted |
| status | read | run | as run | as run |
| log | read | run | {run, records[], chain {intact, first_bad, checked}} | none |
| curve | read | run | {run, points[] (MG-761 anytime records)} | none |
| faults | read | run | {run, taxonomy_version, counts {code: n}, total} | none |
| stop | write (session stop record) | run | {run, session, stopped: true} | stopped |

Exit classes (R6-061 table only): 0 ok (every outcome); 2 `studio.usage.*` (unknown flag, arm, n, plan and
mock-script both or neither); 3 `studio.io.*`, `ws.store.*` (files, store); 4 `studio.parse.*` (brief, budget, stop,
script JSON); 5 `orch.auto.run_unknown`, `orch.auto.loop.*`; 7 `orch.auto.provider_refused`, `orch.auto.limit`,
`studio.host.no_persistent_store`, `orch.session.*`, `orch.controls.*`, `orch.cancel.*`, `ws.*` refusals; 5 also
`orch.auto.log.*`, `orch.session.corrupt`; 9 `orch.auto.budget_cap`; a failing step keeps its own code and class. 8 and 10 never occur (no provider is contacted). No command promotes.
