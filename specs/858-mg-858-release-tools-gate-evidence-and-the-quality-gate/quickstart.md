# Quickstart: MG-858

1. Build: `cmake --preset windows-msvc` then `cmake --build --preset windows-msvc-release --target mg_repo_check mg_core_tests`.
2. Tests: `ctest --preset windows-msvc-release -R "^governance\.(gate_evidence|gate_evidence_negative|quality_gate|quality_gate_negative|r6_repo_check_batch_parity)$"` → 5 passed.
3. Gate evidence by hand: `cmake -DMG_RC_EXE=build/windows-msvc/Release/mg_repo_check.exe -DROOT=. -DMODE=manifests -P cmake/GateEvidence.cmake`
   → `gate_evidence_check manifests: OK (1 manifest(s))`.
4. Quality scan by hand: `cmake -DMG_RC_EXE=... -DROOT=. -DMODE=scan -P cmake/QualityGate.cmake` → `scan: 0 wording hit(s) ...`.
5. Parity: `.autonomy/evidence/MG-858/parity.md` shows equal verdicts in every case; `git ls-files scripts/gate_evidence_check.py scripts/quality_gate.py tests/scripts/test_quality_gate.py` prints nothing.
