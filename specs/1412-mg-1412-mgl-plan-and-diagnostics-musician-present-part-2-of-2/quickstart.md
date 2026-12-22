# Quickstart: check it

```powershell
cmake -P cmake/msvc_env.cmake -- cmake --build --preset agent-ninja-release --target mg_core_tests mg_studio_tests
ctest --preset agent-ninja-release -R "^(gui\.mgl_editor\.context_completion|mgl\.validate\.conflict_repair_validates|core\.r6_mgl_fixits.*)$"
```

By hand: open the MGL editor, write `SECTION A 4 BARS { BAR `, press Ctrl+Space: 1 to 4 are offered. Write a THEME with
RHYTHM twice: the diagnostic offers "remove the repeated RHYTHM"; Fix applies it and the plan validates.
