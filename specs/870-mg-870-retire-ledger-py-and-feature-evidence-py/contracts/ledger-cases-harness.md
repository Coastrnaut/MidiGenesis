# Contract: tests/ledger_cpp/ledger_cases.cmake

```text
cmake -DMG_LEDGER=<exe> -DREPO=<repo> -DSCRATCH=<dir> -DCOMMAND=<arg|arg...> -DEXPECTED=<tests/ledger_cpp/expected>
      [-DLEDGER_REV=<rev>] [-DCASES=<case.cmake|...>] [-DREPORT=<md>] [-DPERTURB=<case.cmake>]
      [-DNATIVE_EOL=ON] [-DWRITES=ON] [-DFIXED_NOW=<time>] [-DRECORD=ON] -P tests/ledger_cpp/ledger_cases.cmake
```

- Each case's fixture is `EXPECTED/<case's set folder>/<case name>.txt`, so one run may mix sets.
- Exit 0 and the last line `ledger_cases.cmake: all <n> cases match` when every case equals its fixture.
- Fatal error naming each differing case (expected and actual fingerprint), a missing fixture, a missing `EXPECT`
  text or a wrong exit code.
- `RECORD=ON`: writes fixtures, prints `recorded <n> fixtures`, never compares.
- `PERTURB`: applies a planted change after each case; the run must then fail (used by `_negative`).
- Starts only mg_ledger and git; no Python; no write outside `SCRATCH` (and the fixture folder with `RECORD=ON`).
