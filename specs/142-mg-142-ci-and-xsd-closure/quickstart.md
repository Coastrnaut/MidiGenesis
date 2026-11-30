# Quickstart: MG-142
1. Push; wait for windows-ci; `gh run list --limit 1`.
2. `python -I scripts/ci_evidence.py record --run <id> --commit $(git rev-parse HEAD)` → evidence JSON.
3. `ctest --preset windows-msvc-debug -R governance.ci_evidence` → refusal cases pass.
