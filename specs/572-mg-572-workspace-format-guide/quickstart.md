# Quickstart: MG-572 validation

Prerequisites: Release build (`cmake --preset windows-msvc`, `cmake --build --preset windows-msvc-release -j 16`).

```powershell
python -I scripts/round3_guides_check.py --feature MG-572 --ctest ctest --build-dir build/windows-msvc --config Release
ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 16
```

Expected: `round3 guide MG-572: OK (...)`; `docs.check` reports 0 defects with the guide's `mg-verify` blocks counted;
`docs.round3_guides_negative` reports every injected defect detected.
