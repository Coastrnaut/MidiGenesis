# Quickstart: MG-1323

Agent-doable (after MG-1351 is merged; planted inputs only):

1. Build `mg_evidence` through the build token (`--target mg_evidence`).
2. `ctest --preset agent-ninja-release -R "^(backlog\.cap_0037\.ac0[12]_|backlog\.cap_0065\.ac01_)"` through the test
   token. Expected "outage explain: OK" and MG-1351's "provider outage: OK".

Operator use (never an agent): save the provider's status page by hand into a `mg.evidence.status_feed/1` file, then
`mg_evidence outage-explain --wire <run>/wire.jsonl ... --status-feed feed.json` and decide on the lane yourself.
