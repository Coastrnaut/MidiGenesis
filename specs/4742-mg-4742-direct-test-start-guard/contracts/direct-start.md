# Contract: guard of directly started test programs

- `mg_core_tests | mg_qt_tests | mg_studio_tests --live-call-guard` prints one line, `MG_NO_LIVE_CALLS=1 guard=on` or
  `MG_NO_LIVE_CALLS=0 guard=off`, and ends with 0. It starts no test program.
- MG-4879 narrows this: `0` is followed only for `mg_qt_tests provider_smoke --key-file FILE`, so this option says `on` for `0` too. Its
  contract: `specs/4879-mg-4879-every-test-program-guarded/contracts/test-program-guard.md`.
- `mg_real_run` leaves the variable as given.
- Tool loop, unmarked program: `provider.live_refused`, nothing started, with or without the variable; the message says which rule.
- Value `0`: `test runner: MG_NO_LIVE_CALLS=0: the guard is OFF; real models and stored keys can be reached` on standard error.
- Other value V: `test runner: MG_NO_LIVE_CALLS='V' is not 0 or 1; the guard is ON (use 0 to turn it off)` on standard error.
- `mg_repo_check no-live-calls --ctest-json FILE` also reports
  `test 'T' changes MG_NO_LIVE_CALLS through ENVIRONMENT_MODIFICATION (ENTRY); every test runs with MG_NO_LIVE_CALLS=1`, status 1.
- Each workflow file has `MG_NO_LIVE_CALLS: '1'` in its top-level `env:` and nowhere another value.
