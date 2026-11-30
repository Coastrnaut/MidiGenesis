# Quickstart: MG-203 Lead composer

```powershell
cmake --build --preset windows-msvc-debug --target test_orch_lead_composer orchestration_core_check
ctest --preset windows-msvc-debug -R "test_orch_lead_composer|core.orchestration_standalone"
```

Expected:

- 30 s, 2, 5, 10 and 20 minute briefs compile, with durations within tolerance.
- The energy shapes hold.
- Every explicit field becomes a hard user constraint, and the checker reports every one satisfied.
- A mutated tempo is reported as violated.
- The mock provider's suggestion is labelled as mock, not a real model.
- Invalid answers fall back to the offline plan.
- Requests contain no free text.

The core-only preset runs the standalone step. Contract: [contracts/lead-composer-api.md](contracts/lead-composer-api.md).
