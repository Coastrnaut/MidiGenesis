# Quickstart

Needs a full Release build (`cmake --preset windows-msvc-ninja`, then the build preset `agent-ninja-release`).

```text
ctest --preset agent-ninja-release -R "^(core[.]test_program_guard|core[.]direct_start_guard|test_hybrid_run)$"
```

Expected: all pass; `core.test_program_guard` prints the counts of [the contract](contracts/test-program-guard.md).

By hand, from the build's `Release` folder, without the variable:

```powershell
$env:MG_TEST_GUARD_REPORT = '1'
.\mg_kit_hex2bin.exe        # mg-test-start-guard/1 MG_NO_LIVE_CALLS=1 guard=on, status 86
Remove-Item Env:MG_TEST_GUARD_REPORT
```

Planted faults, each on its own build of the named test: the guard is not linked into one program; the guard sets nothing; `0` is followed
everywhere; `hybrid_run` opens its port without `0`. No plant reaches a real model or the key store: every start in these tests ends at the
report, except `hybrid_run`, which talks to the stand-in server.
