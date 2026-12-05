# Quickstart: MG-290 validation

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.planner_inline_forms|benchmark.comparative|metrics.validity|governance.research"
python -I scripts/research_backlog.py check
python -I scripts/research_check.py
```

Expected: `planner_forms_check: OK`, `comparative report: ... 0 mismatches`, `validity report reproduced exactly`,
`research backlog: OK`, register `OK: 120 sources`.

Regenerating the reports (one-off, minutes; tuning set only):

```powershell
build\windows-msvc\tests\Release\compare_tool.exe run --repo . --out docs\benchmarks\round2-comparative-tuning.json
build\windows-msvc\tests\Release\validity_tool.exe run . --out docs\metrics\validity-study.json
python -I scripts/research_backlog.py extract --before 2b960d1
```

Report: `docs/research/round2-iteration-1.md`.
