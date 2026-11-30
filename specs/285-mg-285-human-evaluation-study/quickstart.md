# Quickstart: MG-285

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_paired_stats|test_human_study|evaluation|study|protocol"
python -I scripts/protocol_check.py check      # v1 frozen, v2 draft, human evidence pending, study owner-blocked
build\windows-msvc\tests\Release\study_tool.exe synthetic-demo   # labelled synthetic-test, not human evidence
build\windows-msvc\tests\Release\study_tool.exe power --raters 8 --pairs 30 --shift 0.5
```

Expected: all tests pass; the demo report says "synthetic-test: not human evidence"; the status record says
owner-blocked. Owner procedure for a real study: `docs/protocol/human-study/README.md`.
