# Quickstart: MG-375 Full song workflow

```powershell
cmake --build --preset windows-msvc-release -j 16 --target full_song_core_check
ctest --preset windows-msvc-release -R "full_song" -j 16
cmake --build --preset windows-msvc-core-debug -j 16 --target full_song_core_check
ctest --preset windows-msvc-core-debug -R "full_song" -j 16
```

Expected `full_song_check: OK`; the check writes the variant reports and the comparison as JSON to stdout (captured in
.autonomy/evidence/MG-375/). Real provider run: not performed - pending owner approval (MG-375 real gate).
