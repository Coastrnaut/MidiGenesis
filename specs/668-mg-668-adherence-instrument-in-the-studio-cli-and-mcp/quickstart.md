# Quickstart: MG-668

```bash
cmake -DMODE=wait -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%"
ctest --preset windows-msvc-release -N -R "^(cli\.r6_studio_adherence|mcp\.r6_evaluate_adherence|core\.r6_adherence_planted)"   # Total Tests: 3
ctest --preset windows-msvc-release -R "^(cli\.r6_studio_adherence|mcp\.r6_evaluate_adherence|core\.r6_adherence_planted)"
# manual
build/windows-msvc/Release/midigenesis_studio_core studio adherence \
  --brief tests/fixtures/r6/main/sidecars/main-01.targets.json --plan tests/fixtures/r6/main/songs/main-01.mgl \
  --score tests/fixtures/r6/main/songs/main-01.mgl --json      # result.outcome "pass"
```
Expected: baseline passes on every field; planted tempo/key/sections/chords fail on exactly their own field.
