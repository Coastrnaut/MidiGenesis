# Quickstart: validate MG-665

Prerequisites: slot configured (`cmake --preset windows-msvc`), Release build.

```bash
cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'
ctest --preset windows-msvc-release -N -R "^(mgl\.r6_decompile_overlap_lossless|mgl\.decompile)"   # Total Tests: 2
R6RX='^^(mgl\.r6_decompile_overlap_lossless^|mgl\.decompile)' cmd //c 'start /belownormal /wait /b ctest --preset windows-msvc-release -R %R6RX% -j 8 & call exit %^errorlevel%'
```

Expected: both pass; `mgl.r6_decompile_overlap_lossless` prints `mgl_r6_decompile_overlap_check: OK` and per-fixture
moved-note counts (X8 total 8, 0 lost, 0 added).

Manual CLI check: `midigenesis mgl compile tests/fixtures/r6_decompile_overlap/x8/local-llm-tools_P012_2026.mgl --seed 2026 --project P.mgproj`,
then `midigenesis mgl decompile P.mgproj` shows `note mgl.decompile.overlap: N same-pitch overlapping note(s) were moved
to overflow lane track(s) ..._overlap` and TRACK lines for the lanes.
