# Quickstart: MG-581 Handoff and next steps

1. `python -I scripts/handoff_check.py` - `handoff: OK`, plus info lines for open IDs that have passed since.
2. `python -I scripts/handoff_check.py --self-test` - every planted defect detected.
3. `ctest --preset windows-msvc-release -R "^governance\.handoff"` - 2/2.
4. A new session: run the resume block in `docs/round3/handoff.md`, then paste the one-shot prompt.
