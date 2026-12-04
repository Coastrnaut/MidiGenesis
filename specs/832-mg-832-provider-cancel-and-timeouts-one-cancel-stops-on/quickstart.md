# Quickstart: MG-832 validation

```bash
cmake --preset windows-msvc
cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'
ctest --preset windows-msvc-release -N -R "^(core\.r6_cancel_is_per_request|gui\.r6_composer_cancel_stops_request|core\.r6_role_late_answer_kept)"   # Total Tests: 3
R6RX='^^(core\.r6_cancel_is_per_request^|gui\.r6_composer_cancel_stops_request^|core\.r6_role_late_answer_kept)' cmd //c 'start /belownormal /wait /b ctest --preset windows-msvc-release -R %R6RX% -j 8 & call exit %^errorlevel%'
```
Expected: 3/3 pass; no network; contract in contracts/cancel-and-late-results.md.
