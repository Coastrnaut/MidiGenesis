# Quickstart: MG-655 validation

```bash
cmake --preset windows-msvc
cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'
ctest --preset windows-msvc-release -N -R "^(core\.r6_section_lock_notes|core\.r6_declared_scope)"   # Total Tests: 2
R6RX='^^(core\.r6_section_lock_notes^|core\.r6_declared_scope)' cmd //c 'start /belownormal /wait /b ctest --preset windows-msvc-release -R %R6RX% -j 8 & call exit %^errorlevel%'
```

Expected: both tests print `<name>_check: OK`; the full Release suite stays green. Scenarios: see spec User Stories 1-3.
