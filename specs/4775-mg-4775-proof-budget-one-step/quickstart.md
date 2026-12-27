# Quickstart: MG-4775

```text
cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis_studio_core
ctest --preset agent-ninja-release -R "^(core.shared_log|core.cli_send_guard|cli.proof_d_record)$" --timeout 900
```

and the Claude Code route test and the send preview test (Qt, offscreen).

Expected: `proof_race: exactly one send booked in 20 of 20 races`; a booking cut at every byte counts as one send in every share and the next booking can be read; damage names its line.
