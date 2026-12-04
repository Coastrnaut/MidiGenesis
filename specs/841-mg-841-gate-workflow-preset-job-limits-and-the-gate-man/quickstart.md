# Quickstart: MG-841

1. Tests: `ctest --preset windows-msvc-release -R "^(governance\.run_gates_worktree|governance\.r6_gate_workflow_manifest_equal|governance\.r6_gate_workflow_resume)"` -> 3/3 pass.
2. Probe gate (no build): `MG_GATE_FEATURE=MG-999 MG_GATE_STEPS=pass-probe cmake --workflow --preset gate` in a
   scratch clone -> `.autonomy/evidence/MG-999/<run>/manifest.json` with one passed step.
3. Default list: `MG_GATE_FEATURE=MG-999 cmake --preset gate && ctest --preset gate -N` -> gate.prepare and the six
   owner steps in order.
4. Real gate (lead only, between scheduled gates): see `.autonomy/evidence/MG-841/shadow-gate.md`.
