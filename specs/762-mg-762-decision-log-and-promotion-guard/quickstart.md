# Quickstart: MG-762

```bash
ctest --preset agent-ninja-release -N -R "^(core\.r6_auto_decision_log|core\.r6_auto_never_promotes|core\.r6_auto_log_chain)"   # Total Tests: 3
ctest --preset agent-ninja-release --timeout 900 -R "^(core\.r6_auto_decision_log|core\.r6_auto_never_promotes|core\.r6_auto_log_chain)"
```

Expected: all pass; the decision-log test prints records per scripted run, the chain test the detected position of
each planted change, the guard test the refusal code. Evidence: `.autonomy/evidence/MG-762/` (ctest log, one log dump
per scripted run).
