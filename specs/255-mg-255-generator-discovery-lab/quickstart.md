# Quickstart: MG-255 discovery lab

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "discovery_lab"
build\windows-msvc\Release\lab_tool.exe run docs\lab\cycles\c01_sparse_lead\brief.json --out-dir $env:TEMP\lab
```

Expected: `catalog.discovery_lab` prints `lab check: 5 cycles reproduced, 5 successful, P promoted presets reproduced`;
`catalog.discovery_lab_negative` prints `lab selftest: all K defects detected`. A run writes `report.json` and
`report.md` identical to the committed ones.

Core-only: `cmake --preset windows-msvc-core`, `cmake --build --preset windows-msvc-core-debug -j 16`,
`ctest --preset windows-msvc-core-debug -R "core|catalog"` (the lab tests are named `catalog.*`).

See [contracts/lab.md](contracts/lab.md) and [data-model.md](data-model.md).
