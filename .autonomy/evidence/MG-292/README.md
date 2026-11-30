# MG-292 Provider studio UX - evidence

Base revision: 62f4bd8 (main at start). Worktree agent run, 2026-11-30.

- `red-phase-build.log` - test-first red build: `test_studio_prefs` and `test_provider_studio` fail to compile
  (C1083: `midigenesis/qt/studioprefs.h`, `provider_studio.h` missing) before any implementation existed.
- `configure.log`, `build-debug.log`, `build-release.log` - full Debug and Release builds (/W4 /WX).
- `ctest-release-targeted.log` - Release CTest of the new suites plus provider/consent/key-file/studio regressions.
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log` - Qt-free core preset build and core tests.

No real network was used: the only server contacted is the 127.0.0.1 MockHttpServer, whose replies are protocol
fixtures, never a real model result. Keys are fake test strings; no key file of the owner was opened.
