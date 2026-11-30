# Quickstart: validate MG-147

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug -j 24
ctest --preset windows-msvc-debug -R "test_mgl_ast|core.mgl_standalone" --output-on-failure
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 24
ctest --preset windows-msvc-core-debug -R core.mgl_standalone --output-on-failure
```

Expected: `test_mgl_ast` passes — every `tests/fixtures/mgl/valid/*.json` loads with zero errors and
re-dumps byte-identically (after CRLF normalisation); every `tests/fixtures/mgl/invalid/*.json`
yields the code and path listed in `invalid/expected.json`; the multi-error, oversize and deep
documents are refused with resource diagnostics; the conformance test finds no event collections.
`core.mgl_standalone` prints `mgl_check: OK` in the core-only build. See
[contracts/mgl-ast-v1.md](contracts/mgl-ast-v1.md) and [data-model.md](data-model.md).
