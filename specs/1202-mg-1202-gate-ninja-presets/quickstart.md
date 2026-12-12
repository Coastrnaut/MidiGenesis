# Quickstart: MG-1202

## Tests (no product build needed)
```
ctest --preset agent-ninja-release -R "^governance\.(gate_family_parity|gate_preset_family_manifest|gate_evidence|gate_evidence_negative|r6_gate_workflow_manifest_equal|r6_gate_workflow_resume|gate_unknown_option|cmake_scripts_portable)$"
```
Expected: all pass; the parity test reports its planted negatives detected.

## Lead: Ninja candidate gate (from a checkout at the candidate commit)
```
git -C <checkout> checkout --detach <candidate sha>
cd <checkout>
cmake -DGATE_ACTION=run -DGATE_FEATURE=MG-NNN -DGATE_WORKTREE=ON -DGATE_COMMIT=<candidate sha> -DGATE_PRESET_FAMILY=windows-msvc-ninja -P cmake/gate.cmake
```
Expected: six steps pass; manifest has `"preset_family": "windows-msvc-ninja"`; `pins-digest.txt` in the run folder.

## Lead: parity against the VS gate of the same revision
```
cmake -DPARITY_VS=.autonomy/evidence/<feature>/<VS run> -DPARITY_NINJA=.autonomy/evidence/<feature>/<Ninja run> -P cmake/gate_family_parity.cmake
```
Expected: `family-parity: PASS`, report in the Ninja run folder.
