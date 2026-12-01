# MG-518 Playback cache: evidence

Worktree agent run on 2026-11-30. The branch contains MG-517 (3716156) and main c9b8f55, merged in as a5c2db9.

- `red-phase-build.log`: before `src/export/render_cache.cpp` existed, `test_render_cache` failed to link (LNK2019/LNK1120, 13 unresolved symbols). The earlier merge build also failed to compile the new workbench test, because `TransportService::renderCache` did not exist yet (C2039).
- `configure.log`, `build-release.log`: Release (/W4 /WX) built clean.
- `ctest-release-targeted.log`: 33/33 passed. This covers the render cache, transport cache, transport service, meters, track mixer, studio, composer workbench, instrument, playback and timeline suites.
- `ctest-release-full.log`: the full Release suite passed 530/530 after the merge with main. The UX inventory was regenerated because the merge kept main's copy, which lacked the MG-517 controls. MG-529 now exposes label text instead of an accessible name, so the MG-517 studio test was adapted to accept either the accessible name or the accessible description.
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: the Qt-free core preset passed 249/249, including `core.render_cache_standalone` and `core.meters_standalone`.

What the tests show:
- Every input that changes the sound changes the key: note, program, tempo, mute, title, preview trim, instrument, sample rate, gain, region and scope.
- Song, preview, candidate and stem scopes never mix.
- An edit drops the song and stem entries.
- An instrument change clears the cache.
- A new proposal set, a revision or an approval drops the candidate entries.
- Total bytes stay within the limit under LRU eviction, including a randomized run of 1,000 operations.
- Oversized and unnamed-instrument entries are refused.
- Render errors are not cached.
- Four threads using the cache at once leave the statistics consistent.
- A song that was preempted and then claimed again plays from the cache with no render, and its PCM is identical.

The cache is memory only. No device or listening claim is made.
