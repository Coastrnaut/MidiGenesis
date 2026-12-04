# Quickstart: MG-657 validation

```bash
cmake --preset windows-msvc
cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'
ctest --preset windows-msvc-release -N -R "^(core\.r6_pin_model)"     # Total Tests: 1
R6RX='^^(core\.r6_pin_model)' cmd //c 'start /belownormal /wait /b ctest --preset windows-msvc-release -R %R6RX% -j 8 & call exit %^errorlevel%'
ctest --preset windows-msvc-release -R "core\.(claude_connect|provider_ops)|docs\.audit_fields" -j 8
```

Expected: `r6_pin_model_check: OK`; scenarios in spec US1-US3 each map to a labelled block in the test (see tasks.md).
Offline: the test uses a mock models port and the scripted mock provider; no network, 0 USD.
