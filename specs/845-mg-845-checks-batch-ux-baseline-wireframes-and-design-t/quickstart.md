# Quickstart: MG-845 (R6-269)

```bash
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 8
ctest --preset windows-msvc-release -N -R "^(ux\.usability_baseline|ux\.wireframes|design\.tokens|governance\.r6_repo_check_batch_parity)"   # Total Tests: 4
ctest --preset windows-msvc-release -R "^(ux\.usability_baseline|ux\.wireframes|design\.tokens|core\.pianoroll_palette_oracle|governance\.r6_repo_check)"
git ls-files scripts/design_tokens.py scripts/ux_wireframes.py scripts/ux_baseline.py tests/scripts/test_design_tokens.py tests/scripts/test_ux_wireframes.py tests/scripts/test_ux_baseline.py tests/scripts/pianoroll_palette_oracle.py   # prints nothing
```
Expected: all pass; parity in `.autonomy/evidence/MG-845/parity.md`; name diff empty.
