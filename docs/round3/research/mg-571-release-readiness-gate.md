# MG-571 Release readiness gate: research notes

No new external source. The gate aggregates the repository's own recorded evidence; its decisions rest on the MG-006
ledger schema, the MG-301 final reconciliation rules, the MG-551 performance gate manifest, the MG-570 gate evidence
reports (sources S940..S942) and the MG-299 packaging review (S170, S171, S200, S201).

| Decision | Basis | Alternative rejected | Test |
|---|---|---|---|
| Fixed area table with explicit ID lists | autocreator.md section 8 phases and the lead brief | derive from the ledger `phase` field (phases do not map onto readiness concerns) | `governance.release_readiness_negative` (nine areas) |
| Precedence no-go > pending > hold > go | constitution VI (no claim without evidence) | pending first (would hide a known failure) | failed + pending case |
| Owner sub-gates separate, never passed | constitution V/VI; real-validation kinds of `scripts/ledger.py` | count owner gates in the area status (blocks forever or counts them done) | owner-pending and mock-real cases |
| Manifest blockers and CI verdict block | MG-551 manifest `blockers`; MG-570 `verdict` | trust the MG-551 regression pass alone | performance blocker, CI refused, no verdict cases |
| Release decision constant HOLD | owner decision OD-4 | read a flag from a file (could be edited by automation) | all-go case still HOLD; tag and MG-135 cases |

Limitations:

- A status reflects the ledger as recorded; merged but ungated features are pending, not assumed passed.
- The gate does not re-run tests or benchmarks; it checks recorded logs and digests only.
- Automated evidence is not user research; nothing here is a usability or listening result.
