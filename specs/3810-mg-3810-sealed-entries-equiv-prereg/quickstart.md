# Quickstart: MG-3810

Everything below runs on planted roots. Never start E43 or E63 on the repository to try this.

```text
cmake --build --preset agent-ninja-release --target mg_evidence mg_evidence_poll
ctest --preset agent-ninja-release -R "^evidence\.sealed_"
```

Expected: `evidence.sealed_equiv_run_refused`, `evidence.sealed_prereg_entry_refused` and
`evidence.sealed_prereg_script_refused` pass. Existing tests to run beside them:
`evidence.r7_equiv_refuses_registered`, `evidence.status_guard_*` and the operator tests that run a planted prereg.

## Fail-check

With the guard call removed from one command, its test must fail. The results are recorded here at implementation.

## Checks run

(filled at implementation)
