# Quickstart: MG-254 generator pipelines

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "generator_pipeline|cli.pipeline"
build\windows-msvc\Release\midigenesis.exe pipeline tests\fixtures\pipeline\melody_bass.json --seed 7
build\windows-msvc\Release\midigenesis.exe pipeline tests\fixtures\pipeline\melody_bass.json --json
```

Expected: `core.generator_pipeline` prints `pipeline_check: OK`; the CLI prints one `stage` line per stage and a
`pipeline sha256=` line that is identical across runs with the same seed. A document with a forward reference
fails with `[pipeline.unknown_layer]` and exit 5.

Core-only proof:

```powershell
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core|catalog"
```

See [contracts/pipeline.md](contracts/pipeline.md) and [data-model.md](data-model.md).
