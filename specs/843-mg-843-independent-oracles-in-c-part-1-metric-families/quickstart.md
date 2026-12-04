# Quickstart: MG-843 validation

1. `cmake --preset windows-msvc` then `cmake --build --preset windows-msvc-release -j 8`.
2. `ctest --preset windows-msvc-release -R "^(oracle\.metric_families|governance\.oracle_independence|governance\.r6_oracle_metric_family_parity)$"` -> 3/3 pass.
3. Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.oracle_independence|governance\.r6_oracle_metric_family_parity)"` -> Total Tests: 2.
4. Name list: `ctest --preset windows-msvc-release -N` before/after differs only by the two names (diff in
   `.autonomy/evidence/MG-843/`).
5. Parity record: `.autonomy/evidence/MG-843/parity.md` (Python vs C++ verdicts on the tree and the planted cases).
