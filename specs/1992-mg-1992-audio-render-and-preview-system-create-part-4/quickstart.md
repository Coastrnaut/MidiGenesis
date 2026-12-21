# Quickstart: programs on a shared channel

```powershell
ctest --preset agent-ninja-release -R "^audio\.shared_channel_programs$"
```

Expected: `shared_channel_programs_check: OK`.

## Fail check

2026-12-21, on c5ab6b5efd with parts sharing the channel again: `audio.shared_channel_programs` failed ("track 'Piano' key 40 at 0.000 s sounds with program 40, not 0"). Code restored; the test passes.
