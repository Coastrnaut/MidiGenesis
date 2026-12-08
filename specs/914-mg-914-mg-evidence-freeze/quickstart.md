# Quickstart: MG-914

1. Build mg_evidence (agent-ninja-release, through the build token).
2. `build/windows-msvc-ninja/Release/tools/evidence/mg_evidence freeze check --root .` prints `frozen: OK` (same as
   `python -I scripts/experiments/freeze.py --check`).
3. `ctest --preset agent-ninja-release -R "^(evidence\.r7_freeze|governance\.r7_freeze_parity)$"` (through the token):
   planted O1 cases and the repository parity pass.
