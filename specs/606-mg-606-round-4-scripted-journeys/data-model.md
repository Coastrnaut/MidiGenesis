# Data model: MG-606

Unchanged report contract `mg.task.success.v1` (specs/552-mg-552-task-success-harness/contracts/task-success-report.md).

- **Journey** (new entries): `id` (r4_*), `title`, `goal`, `feature` = `MG-606`, `launch` (Legacy for the start-screen
  journey, Workspace otherwise), `keepCredentials` (new, default false).
- **Per-journey mock context** (in memory, per run): loopback mock servers (random port), scripted model list port,
  scripted adapter with request log, chain records. Reset in each run's untimed setup; outlives the window.
- **Acceptance conditions** (per run, status met/not_met/gap): `nothing_contacted`, `connected_with_consent`,
  `loopback_only`, `fallback_announced_once`, `main_unchanged_until_approval`, `tool_loop_offered`.
- **Record**: `.autonomy/evidence/MG-606/round4-journeys.json` (Release, timed, 3 runs).
- **Rendered summary**: `docs/round4/scripted-journeys.md`, derived from the record only.
