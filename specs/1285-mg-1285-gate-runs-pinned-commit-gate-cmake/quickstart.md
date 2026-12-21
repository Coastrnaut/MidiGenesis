# Quickstart: MG-1285

1. Build `mg_repo_check`.
2. `ctest --preset agent-ninja-release -R "^governance\.(gate_pinned_script|gate_evidence|gate_evidence_negative|gate_build_manifest)$"`:
   all pass.
3. In the log of `governance.gate_pinned_script` see the marker step, one hand-over per run, and the three planted faults caught.

Never start a real gate for this. The fields and messages are in [contracts/gate-script.md](contracts/gate-script.md).
