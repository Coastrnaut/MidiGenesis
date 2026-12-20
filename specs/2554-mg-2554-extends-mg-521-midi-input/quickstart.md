# Quickstart: MG-2554

1. Build `mg_qt_tests` through the build token.
2. `QT_QPA_PLATFORM=offscreen ctest --preset agent-ninja-release -R "^(backlog\.r8_281\.ac0[123]|test_midi_loopback_(report|check))$" --timeout 900`
3. Expected: wired mock loopback -> "loopback OK" with 64 received; unwired input -> 64 lost, input named, "loopback
   FAILED"; refusals send nothing; the song is unchanged. See [contract](contracts/midi-check-report.md).
