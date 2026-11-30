# Quickstart: MG-291 validation

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
python -I scripts/quality_gate.py run --build-dir build/windows-msvc --config Release --probe build/windows-msvc/Release/quality_probe.exe
ctest --preset windows-msvc-release -R "governance.quality_gate|core.quality_probe"
```

Expected: the run prints the verdict line (technical gate result; release: research preview; good-music claim:
not permitted) and writes `docs/release/quality-gate.json` and `.md`; the CTests print `quality gate report: OK`
and the negative suite passes. `python -I scripts/quality_gate.py scan` reports 0 hits.
