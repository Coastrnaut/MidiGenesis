# Quickstart: MG-192

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "mcp|evaluation"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "mcp|core"
```

Expected: `test_mcp_evaluation` passes (gate, metric values equal the library, unknowns without values, localization, comparison
and dominance, sensitivity, invalid-score refusal, no quality wording); `core.mcp_standalone` prints `MG-192 evaluation: ...`.

Manual: open a project, `evaluate.metrics {"limit":5}` → five metrics with confidence and `assessment.aesthetic_judgement` false.
See [contracts/evaluation-tools.md](contracts/evaluation-tools.md).
