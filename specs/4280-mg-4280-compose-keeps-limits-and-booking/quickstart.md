# Quickstart: check MG-4280

From the slot root, after a configure (one new test file) and a build of `mg_studio_tests`:

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -R "^backlog\.mg_4280\."
```

Expected: every test passes. The tests open the studio window offscreen, use Generate > Compose through its dialog and answer with
a MOCK; nothing is contacted and no real key is used.

Planted faults (patches, never switches in the code), each with `git apply` on a clean tree, build, run, `git apply -R`:

| Patch in C:/GIT/MidiGenesis-tmp/spec-handover | Must fail |
|---|---|
| planted-4280-limit-ignored.patch | `token_limit`, `cost_limit`, `cost_limit_without_price`, `token_limit_without_workspace`, `request_limit_*` |
| planted-4280-limit-per-press.patch | `request_limit_over_two_composes` |
| planted-4280-no-booking.patch | `record_before_and_after`, `record_unwritable_sends_nothing` |

See [contracts/compose-spend.md](contracts/compose-spend.md) for the expected results per situation.
