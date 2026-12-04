# Quickstart (MG-660)

Git Bash in the slot:

```bash
cmake --preset windows-msvc
cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'
ctest --preset windows-msvc-release -N -R "^(core\.r6_tool_result_redaction|core\.r6_loopback_bind_check)"   # Total Tests: 2
R6RX='^^(core\.r6_tool_result_redaction^|core\.r6_loopback_bind_check)' cmd //c 'start /belownormal /wait /b ctest --preset windows-msvc-release -R %R6RX% -j 8 & call exit %^errorlevel%'
```

Expected: both print `...: OK`; `r6_tool_result_redaction_check` lists 0 leaked planted values; `r6_loopback_bind_check`
lists every fixture with its expected code. Core-release: skipped in slots (B6), covered by the gate.
