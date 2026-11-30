# Quickstart: validate MG-150

```powershell
cmake --preset windows-msvc; cmake --build --preset windows-msvc-debug -j 24
ctest --preset windows-msvc-debug -R "test_mgl_semantic|core.mgl_standalone" --output-on-failure
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 24
ctest --preset windows-msvc-core-debug -R core.mgl_standalone
```

Expected: valid fixtures produce zero errors; every `semantic/cases.json` entry yields its
`code@path`; cycles of length 1/2/3/1000 are reported once each with their path; a 1000-track chain
validates in under 1 s with BASS-before-LEAD style ordering. See [contracts/semantic-rules.md](contracts/semantic-rules.md).
