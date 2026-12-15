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
| recorded-llm-plans | `families/recorded-llm-plans.md` | `c9da01991665c1bbf8a7d2dbbb19e5c88c45e6b5a8f10e1e78a20164b86c6b81` |
| pipeline-provenance | `families/pipeline-provenance.md` | `93bc7b4e40e5efbca4a62b848e6b097c9ce6245dfd9f3a7e7fb54058de9f03a1` |
| plan-adherence | `families/plan-adherence.md` | `e35187a92041e6e5609b0e7c0a98daef3927e41764917b2b61e187e110f6b328` |
| production-album | `families/production-album.md` | `79d970aea179a38b9b6c1644a3889cc9e5bd11a13bce5ff7c097f20dc6774c48` |
| tool-safety | `families/tool-safety.md` | `05cb29aba601f53502291f7d9db01d292f14bfe2ab81dd484aa1c392ff3d0f89` |
| metric-validity | `families/metric-validity.md` | `42adb6fd1a506b9317d140b8ab305333e529b5d240b5ce3993e72905bcddd661` |
| critique-theory-mgl | `families/critique-theory-mgl.md` | `e75a23a47ae19ed9c1818f2a75b6737a1be5681447b3fd9c0a2c28e6b574d3ff` |
