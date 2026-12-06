---
name: "r6-run-experiment"
description: "Plan, run, verify, replay and report one offline Round 6 experiment entry through the operator wrapper, following its family runbook. Argument: the entry id (Exx)."
---

# Run one experiment entry (MG-810)

Use this from the Claude desktop app (Code tab) or a terminal `claude` session opened on the research worktree:
`/r6-run-experiment E01`. It needs no flag, hook or settings change. Everything is offline: the wrapper offers
providers only as offline, mock or replay forms and has no verb that records consent, raises a budget or goes
online; 0 USD. The operator guide is docs/lab/engineering/rounds/round6/operator/operator-contract.md.

1. Find the family runbook below whose `Entries:` line names the entry, and read it. The entries every family covers
   are checked against the evidence registry (scripts/experiments/evidence_registry.json) by
   `governance.r6_operator_skills_cover`; if no runbook names the entry, stop and report that.
2. Run the runbook's commands in order with a new session name: plan, status, run, verify, replay, report.
   Show the plan table to the person before `op run`.
3. Report the values the runbook lists, exactly as the wrapper printed them.

## Stop rules (operator guide, section 7)

- Stop and report on any exit code outside the plan's expected set, any `step_unexpected_exit`, `chain_broken` or
  `replay_mismatch` outcome, or any replay mismatch.
- Never retry with changed arguments, never resend an uncertain request and never switch to another provider.
  Report what happened, with the step and the hashes, and wait.
- Never judge whether a result is good; report hashes and outcomes as the runner and the wrapper wrote them.

## Families

Each runbook's sha256 (of its LF bytes) is listed here, so this file's own sha256, which every operator transcript
header records, also fixes the runbooks (`governance.r6_operator_skills_lint`).

| Family | File | sha256 |
|---|---|---|
| recorded-llm-plans | `families/recorded-llm-plans.md` | `3e86901566c0a83cb79c418f209fee1909247d7fb978b213aa930c5f6dc2dbd2` |
| pipeline-provenance | `families/pipeline-provenance.md` | `cf6dba4112ae003c67c1cacbb4807fe2c90678cd38f6fae388e2f6f31f33daed` |
| plan-adherence | `families/plan-adherence.md` | `a684ce3caa27ad832dc87876fc6d8670adb2e198445f8610dddd779351f309e8` |
| production-album | `families/production-album.md` | `4f1a94c87ddd745fa80646a93c135c094bcb67d3000772c677cf0c2330f64e99` |
| tool-safety | `families/tool-safety.md` | `e0d1a7158a7c7fd71725ab439ac45d92ef102f095f7991084939e422ca92eb5d` |
| metric-validity | `families/metric-validity.md` | `523689aa0df4a0aaa4f5fefd12c4a0a3a5138d6eeb9009782976854bd5a17db6` |
| critique-theory-mgl | `families/critique-theory-mgl.md` | `bfac870e5f608bbd09a828e5fbb5b61ce6e9434b32290d40500068429570ebff` |
