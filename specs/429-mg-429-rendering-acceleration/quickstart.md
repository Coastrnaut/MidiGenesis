# Quickstart: MG-429 Rendering acceleration

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "pianoroll_backend|layered_roll_accel|layered_roll_raster|roll_render_bench" -j 16
# Native evidence (real platform plugin, this host):
build\windows-msvc\tests\Release\roll_render_bench.exe --frames 60
cmake --build --preset windows-msvc-core-debug -j 16; ctest --preset windows-msvc-core-debug -R pianoroll_backend
```

Owner-pending: run `roll_render_bench` and the studio roll in a real remote desktop session and on other GPUs.
See [contracts/backend-contract.md](contracts/backend-contract.md).
