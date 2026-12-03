# Quickstart: Round 5 scripted journeys (MG-641)

All journeys are offline and use labelled scripted mock providers only; they are not real model runs and not
usability results.

## Run

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "round5_journey|round5_cli_journey" --output-on-failure

cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R round5_journeys --output-on-failure
```

Expected: `round5_journeys_check: OK journeys=5 ...`, `round5_cli_journey: OK ...`,
`round5 journey oracles: OK journeys=6 stages=8`, self-test `all N defects detected`.

## Regenerate the oracles (only after an intended change)

```powershell
build\windows-msvc\tests\Release\mg_core_tests.exe round5_journeys_check tests\fixtures\round5_journeys --write-oracles tests\fixtures\round5_journeys\oracles
python -I tests\scripts\round5_cli_journey.py build\windows-msvc\src\cli_ws\Release\midigenesis_ws.exe tests\fixtures\round5_journeys build\round5_cli_work --write-oracles tests\fixtures\round5_journeys\oracles
python -I tests\scripts\round5_journey_oracles.py
```

Review the oracle diff in the same commit as the change that caused it.
