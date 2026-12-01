# Quickstart: MG-541

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "accessibility_gate|accessibility_claims|first_run|keyboard_action_map|focus_traversal|accessible_naming" -j 16
python -I scripts/accessibility_claims_check.py; python -I scripts/accessibility_claims_check.py --self-test
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16; ctest --preset windows-msvc-core-debug -j 16
```

Expected: gate test reports 0 traps, every button receives Space, 0 critical naming defects, 0 colour-only pairs and
0 failing contrast rows; claims checker OK. Owner checks stay pending (docs/round3/evaluation/accessibility-review.md).
