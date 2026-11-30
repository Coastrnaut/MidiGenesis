# Quickstart: MG-303 task analysis

1. `python -I scripts/task_analysis_check.py` -> `OK: 6 journeys ...`.
2. `python -I tests/scripts/test_task_analysis_check.py` -> all negative cases fail as expected.
3. `ctest --preset windows-msvc-release -R ux.task_analysis` (also present in the core preset).
4. Read `docs/round3/ux/task-analysis.md` on GitHub (Mermaid renders inline).
5. After a UI change: regenerate the MG-302 inventory, then fix any `ERROR ... unknown reference` lines here.
