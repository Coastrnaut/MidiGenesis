# Quickstart: MG-3530

1. Configure (new test file): `cmake --preset windows-msvc-ninja`, then build Release through the build token.
2. Run through the test token: `ctest --preset agent-ninja-release -R "^docs\.(soundfont_limits|jargon_check|guide_audit_facts)$"`.
3. Expected: all pass; `docs.soundfont_limits` prints `soundfont_limits: OK guide says over 1 GiB and older than 2.0;
   5 planted cases rejected`.
4. Read `docs/guides/troubleshooting.md`, both "Build and test problems" items: Python is asked only of people who build
   from source.
