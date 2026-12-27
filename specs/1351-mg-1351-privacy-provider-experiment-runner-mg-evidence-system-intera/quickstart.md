# Quickstart: MG-1351

Build `--target mg_evidence` (agent slot, build token). Test:

```text
ctest --preset agent-ninja-release -R "^backlog\.cap_0065\.ac0[12]_"
```

Expected `provider outage: OK` and `pacing: OK`. outage.cmake plants wire logs for: one overloaded failure (no outage,
the AC-1 planted fault), three failures over three logs (outage), interrupted streak, confirmed incident covering the
latest failure, unconfirmed incident (note only), three 429s (no outage), feed of another provider and two providers
(refused). pacing.cmake covers the five wait inputs of User Story 2, a paced record (pass), a record with one early
dispatch (fail, the AC-2 planted fault) and a record without snapshot fields (not_recorded).

Operator use (owner or operator only): save the status feed by hand, then run `provider-outage` on the lane's wire logs
after a failed cell; the lane's pause rule acts on the answer.
