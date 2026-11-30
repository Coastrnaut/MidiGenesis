# Quickstart: MG-165 MGL corpus

```powershell
cmake --build --preset windows-msvc-debug --target test_mgl_corpus midigenesis mgl_core_check
ctest --preset windows-msvc-debug -R "test_mgl_corpus|cli.mgl_corpus|core.mgl_standalone"
build\windows-msvc\Debug\midigenesis.exe mgl validate tests\fixtures\mgl\corpus\songs\jazz_late_set.mgl
build\windows-msvc\Debug\midigenesis.exe mgl compile tests\fixtures\mgl\corpus\songs\jazz_late_set.mgl --seed 1 --out late_set.mid
```

Expected: all plans validate cleanly, compile and match their pins. Contract: [contracts/corpus.md](contracts/corpus.md).
