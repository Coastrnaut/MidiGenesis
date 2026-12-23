# Quickstart: MG-1379 validation

Offline only: planted projects and the mock provider; nothing is sent.

After the build agent has built `mg_qt_tests` (Release, through the build token), from the slot root:

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.cap_0093\.|cli\.studio_song_launch$|cli\.r6_studio_song$)"
```

Expected:

- `backlog.cap_0093.ac01_emit_reason_code_dry_run_refusal` prints `studio_song_reason_code: OK`: the no-consent,
  no-session and output-limit runs (dry and not dry) carry `studio.consent.required`, `studio.budget.no_session` and
  `studio.budget.exhausted` on the refused item and in `fallback.reason_code`, equal to `error.code`; the admitted dry run
  has no code; the planted prose-only result is rejected; calls 0, no branch, no reservation.
- `cli.studio_song_launch` and `cli.r6_studio_song` pass unchanged.

Contract: [contracts/song-launch-refusal.md](contracts/song-launch-refusal.md).
