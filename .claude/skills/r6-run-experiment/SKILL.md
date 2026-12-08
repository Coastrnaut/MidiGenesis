---
name: "r6-run-experiment"
description: "Plan, run, verify, replay and report one offline Round 6 experiment entry through the operator wrapper, following its family runbook. Argument: the entry id (Exx)."
---

# Run one experiment entry (MG-810)

Use this from the Claude desktop app (Code tab) or a terminal `claude` session opened on the research worktree:
`/r6-run-experiment E01`. It needs no flag, hook or settings change. Everything is offline: the operator
(`mg_evidence op`, MG-956..MG-959) offers providers only as offline, mock or replay forms and has no verb that records
consent, raises a budget or goes online; 0 USD. The operator guide is docs/lab/engineering/rounds/round6/operator/operator-contract.md.

1. Find the family runbook below whose `Entries:` line names the entry, and read it. The entries every family covers
   are checked against the evidence registry (scripts/experiments/evidence_registry.json) by
   `governance.r6_operator_skills_cover`; if no runbook names the entry, stop and report that.
2. Run the runbook's commands in order with a new session name: plan, status, run, verify, replay, report.
   Show the plan table to the person before `op run`.
3. Report the values the runbook lists, exactly as the operator printed them.

## Stop rules (operator guide, section 7)

- Stop and report on any exit code outside the plan's expected set, any `step_unexpected_exit`, `chain_broken` or
  `replay_mismatch` outcome, or any replay mismatch.
- Never retry with changed arguments, never resend an uncertain request and never switch to another provider.
  Report what happened, with the step and the hashes, and wait.
- Never judge whether a result is good; report hashes and outcomes as the runner and the operator wrote them.

## Families

Each runbook's sha256 (of its LF bytes) is listed here, so this file's own sha256, which every operator transcript
header records, also fixes the runbooks (`governance.r6_operator_skills_lint`).

| Family | File | sha256 |
|---|---|---|
| recorded-llm-plans | `families/recorded-llm-plans.md` | `4e7666002dc05ef40696224d7583d076e26c626d6e69856f927697dcb7365f76` |
| pipeline-provenance | `families/pipeline-provenance.md` | `2e309b9c0e9ccb0004aa9f3ec2650d7c047004832312b4939a83ec30bc01a535` |
| plan-adherence | `families/plan-adherence.md` | `25e5d06f93cdc941d2bf45b7c0a36aec01d03090ccb20b97967b755f05293c44` |
| production-album | `families/production-album.md` | `cd6362304a38035277b9e81aff6a32c6bf5ae3abce0718d1fcae0251f94a1b59` |
| tool-safety | `families/tool-safety.md` | `5355c434d160a7d2966668a2749ae306f21a35460f96d55f59d07ed905493e82` |
| metric-validity | `families/metric-validity.md` | `ecbe7b3affaf98e935977f202e8069a32186c8aae7882a388a902dc8c796fa93` |
| critique-theory-mgl | `families/critique-theory-mgl.md` | `73b021d49a5806fe11b6800605ce2dce4c1bdb31e3b827a51f298a6787ead88e` |
