# Quickstart: MG-915

1. Build Release through the build token (`mg_evidence`, `mg_evidence_poll`).
2. `mg_evidence preflight --entry E02 --root tests/evidence/runner/plant/repo --json`: dry steps as run_experiment.py.
3. `mg_evidence result check --entry E02 --result tests/evidence/runner/plant/results/adjusted.json --json`: problems
   equal validate()'s.
4. `mg_evidence result wording tests/evidence/runner/plant/md/overclaim.md`: exit 5 with the overclaim row.
5. `mg_evidence deviations tests/evidence/runner/plant/runs/gap --json`: finding D7.
6. `mg_evidence_poll self-test`: loopback listener and bound-only socket observed (Windows); not_supported elsewhere.
7. `ctest --preset agent-ninja-release -R "^(evidence\.r7_preflight|evidence\.r7_result_check|evidence\.r7_endpoint_poller)$"`.
