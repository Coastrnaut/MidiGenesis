# Quickstart: MG-300 validation

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release -R "^docs\."          # docs.check + docs.check_negative

# direct run (what the lead reruns after each merge)
python -I scripts/docs_check.py --midigenesis build/windows-msvc/Release/midigenesis.exe `
    --mcp build/windows-msvc/Release/midigenesis_mcp.exe --metric-tool build/windows-msvc/tests/Release/metric_tool.exe
```

Expected: `docs check: ... 0 defects`, exit 0. The self-test prints `docs check selftest: all N defects detected`.

After an intended engine change that alters a sample: rerun with `--write-samples`, review the diff of
`docs/samples/samples.json`, commit.
