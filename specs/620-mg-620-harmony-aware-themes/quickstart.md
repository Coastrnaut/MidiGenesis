# Quickstart: Harmony-aware themes

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.mgl_theme_follow|core\.mgl_lint|core\.mgl$|mgl_(schema|coverage)_drift" -j 16
build\windows-msvc\Release\midigenesis.exe mgl validate tests\fixtures\round5\pre-repair\pop_bright_window.mgl
#   expect one warning mgl.compile.theme_loop (HOOK, chorus)
build\windows-msvc\Release\midigenesis.exe mgl compile tests\fixtures\round5\mg620\pop_bright_window_follow.mgl --seed 1 --out out\f.mid --project out\f.mgproj
python -I docs\lab\songs\fit.py out\f.mgproj   # HOOK_LINE strong_beat_chord_tones >= 0.9
```
