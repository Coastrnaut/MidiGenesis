# Quickstart: MG-1322

Agent-doable (mock transport only):

1. Build `mg_evidence` through the build token (`--target mg_evidence`).
2. `ctest --preset agent-ninja-release -R "^(backlog\.cap_0036\.ac0[1-3]_|evidence\.campaign_|evidence\.r8_kit_ops_cancel$)"` through the
   test token (configure first: the tests are new). Expected "campaign: OK" for the five campaign tests and the old cancel
   test unchanged.

By hand on a planted plan: `kit plan` the definition tests/evidence/campaign/mock-campaign.json over three briefs, run
with `--test-pause-file p.txt --test-pause-at 4` (killed by a timeout during cell 2), then
`kit run ... --resume --rerun-interrupted` and `kit campaign-check --run-dir DIR` (exit 0). Paid or local-model
campaigns are operator-run only; the option is refused there.
