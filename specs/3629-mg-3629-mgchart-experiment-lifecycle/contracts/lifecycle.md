# Contract: `midigenesis lifecycle` and the controller's refusals (MG-3629)

```text
midigenesis lifecycle run PLAN.json --workspace DIR --observations DIR [--catalogue DIR] [--memory-root DIR]
    [--workers 1|2] [--token-held] [--tokens DIR] [--cache DIR] [--budget SECONDS] [--reserve SECONDS]
midigenesis lifecycle status|cancel|inspect WORKSPACE
midigenesis lifecycle credit WORKSPACE VERDICT.json [--rules-stamp STAMP]
midigenesis lifecycle report WORKSPACE... [--engineer-hours H] [--elapsed-hours H] [--qa-hours H] [--starting-strict ID,...]
```

- `run` plans, runs or resumes an mg.experiment.controller/1 plan. Each step's observation is read from
  `DIR/<input_sha256>.json`; a missing one leaves the step failed and its dependants unresolved.
- `status` prints run.json and changes nothing. run.json names `last_good`, the newest step whose receipt is complete
  and verified, and after a resume `restored_from` (FR-8); readers must tolerate fields they do not know. `cancel` writes the cancel request; the run honours it at the next step
  boundary (state paused, pending steps stay pending). `inspect` reports each title complete or incomplete from its
  records alone (FR-12): `{title, state, complete, pending[], unresolved[], failed[], stop}`.
- `credit` takes an mg.accept.verdict/1 file. The required stamp is `--rules-stamp`, else `MG_RULES_STAMP`, else
  `128-142+RG7`; a verdict passes when its stamp contains every `+` part of it.
  Credit is written once and never moves a pointer; pointers belong to the revision store (MG-3632).
- `midigenesis experiment` forwards an mg.experiment.controller/1 plan to `lifecycle run`; mg.experiment/1 plans run as
  before (FR-1). The review stdio `chart.experiment` runs the same (src/mcp/cli_parity.cpp).
- Exit codes follow core/exit_codes.h; a refusal prints its code and message.

## Codes

| Code | When |
|---|---|
| `experiment.stale_plan` | the workspace holds a different plan (FR-11) |
| `experiment.stale_parent` | the workspace was planned for another parent (FR-11) |
| `experiment.stale_receipt` | a reused receipt no longer matches; the step is evaluated again (FR-11) |
| `experiment.lease_held` | another run holds a live lease on the title (FR-13) |
| `experiment.audibility` | a step relies on a velocity cell without a passing MG-3627 guard (FR-3, amendment 001) |
| `experiment.rules_stamp` | the verdict's stamp does not cover the required stamp (FR-17) |
| `experiment.no_credit` | no proposal, a verdict other than strict pass, another title or another pair (FR-7) |
| `experiment.credit_held` | the title already has a credit under another key, from any workspace (amendment 001) |
| `limit.wall_seconds` | a step exceeded its declared wall-clock limit; the step state is `timeout` with this cause (FR-10's "failed"; research.md R5b) |
| `limit.memory` | a step exceeded its declared peak memory; the step state is `failed` with this cause (SC-4) |
| plan validation | `experiment.plan`, `experiment.cycle`, `experiment.dangling`, `experiment.predicate`, `experiment.duplicate` |

Offline: no provider call, no DAW start (an audio step takes the exclusive audio lease only when one is declared), no
automatic resend (FR-9).
