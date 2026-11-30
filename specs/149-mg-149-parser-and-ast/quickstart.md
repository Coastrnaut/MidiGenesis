# Quickstart: validate MG-149

```powershell
cmake --preset windows-msvc; cmake --build --preset windows-msvc-debug -j 24
ctest --preset windows-msvc-debug -R "test_mgl_parser|core.mgl_standalone" --output-on-failure
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 24
ctest --preset windows-msvc-core-debug -R core.mgl_standalone
```

Expected: each `tests/fixtures/mgl/text/X.mgl` parses to canonical JSON identical to `valid/X.json`;
every `parse/errors.json` case yields the listed `code@line:col`; deep, brace-bomb and oversized
inputs are refused within 1 s; 3000 seeded mutations never crash. See [contracts/text-grammar.md](contracts/text-grammar.md).
