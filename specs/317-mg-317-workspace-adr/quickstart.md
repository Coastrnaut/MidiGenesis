# Quickstart: MG-317 Workspace ADR

```powershell
python -I scripts/workspace_adr_check.py                     # expect: workspace_adr_check: OK (...)
python -I scripts/workspace_adr_check.py --adr tests/fixtures/workspace/adr_negative.md   # expect exit 1
python -I scripts/research_check.py                          # expect: OK
cmake --preset windows-msvc
ctest --preset windows-msvc-release -R "governance.(workspace_adr|research_register)"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug   # core unaffected
```

Read the ADR: docs/round3/adr/0001-workspace.md (decision, alternatives, ownership table).
