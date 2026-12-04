# Quickstart: validate MG-656

```bash
cmake --preset windows-msvc
cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'
ctest --preset windows-msvc-release -N -R "^(core\.r6_mock_provider)"   # Total Tests: 1
R6RX='^^(core\.r6_mock_provider)' cmd //c 'start /belownormal /wait /b ctest --preset windows-msvc-release -R %R6RX% -j 8 & call exit %^errorlevel%'
```

Expected: the test prints one line per fault class and `r6_mock_provider_check: OK`; see [contracts/fault-records.md](contracts/fault-records.md) for the record shape and [contracts/fault-schedule.md](contracts/fault-schedule.md) for the schedule refusals checked.
