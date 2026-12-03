# Quickstart: validate MG-615

Prerequisite: slot configured (`cmake --preset windows-msvc`, `cmake --preset windows-msvc-core`).

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "mgl_compiler|analysis|mgl_corpus|metric_(baseline|catalog)" -j 16
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R "mgl|metric" -j 16
```

Expected:
- the corpus pop song (seed 1) reports `longform.theme_recurrence` >= 0.3 (3 of 10 sections, theme HOOK);
- a composition read back from MIDI bytes reports it unknown and the composite lists it as excluded;
- corpus MIDI hashes unchanged; metric baseline unchanged; catalog regenerated with the new definition text.

CLI spot check: `midigenesis mgl compile tests/fixtures/mgl/corpus/songs/pop_bright_window.mgl --seed 1 --project out.mgproj`
then `midigenesis analyze out.mgproj` shows theme recurrence 0.3.
