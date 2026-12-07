# Quickstart: MG-909

Prerequisites: MG-899 and MG-900 on main; slot Release build (midigenesis_studio_core, midigenesis_ws, mg_evidence).

```text
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b ctest --preset agent-ninja-release -R r7_helpers --timeout 900 & call exit %^errorlevel%"
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b ctest --preset agent-ninja-release -R r7_recording_step --timeout 900 & call exit %^errorlevel%"
```

Expected: `r7_helpers: OK` and `r7_recording_step: OK`. See [contracts/helpers.md](contracts/helpers.md) and
[data-model.md](data-model.md).

## Evidence notes

(filled at implement)
