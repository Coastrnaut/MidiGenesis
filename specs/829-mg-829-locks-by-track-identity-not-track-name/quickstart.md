# Quickstart: MG-829 validation

Git Bash in the slot, after `cmake --preset windows-msvc`:

```bash
cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'
ctest --preset windows-msvc-release -N -R "^(core\.r6_lock_by_track_id|core\.r6_lock_duplicate_names|core\.r6_lock_id_migration)"   # Total Tests: 3
R6RX='^^(core\.r6_lock_by_track_id^|core\.r6_lock_duplicate_names^|core\.r6_lock_id_migration)' cmd //c 'start /belownormal /wait /b ctest --preset windows-msvc-release -R %R6RX% -j 8 & call exit %^errorlevel%'
ctest --preset windows-msvc-release -j 8   # full suite, existing lock tests included
```

Expected: each named test prints `<program>: OK` and exits 0; the full suite has 0 failures. See
[contracts/lock-identity.md](contracts/lock-identity.md) for the checked behaviour.
