# Quickstart: MG-2775

1. Build `mg_qt_tests` and `mg_core_tests` (the fakes) through the build token.
2. `ctest --preset agent-ninja-release -R "^(backlog\.r8_502\.ac01|test_real_validation_cli)$"` with
   QT_QPA_PLATFORM=offscreen. Expected: both pass; nothing reaches a real model (fakes only).
3. See contracts/wire-request-ids.md for the fields checked.
