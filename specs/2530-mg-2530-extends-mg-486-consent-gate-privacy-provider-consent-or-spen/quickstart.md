# Quickstart: MG-2530 part 1

Build `mg_core_tests` and `mg_qt_tests` (or the Qt test target holding test_consent_gate) through the build token, then:

    ctest --preset agent-ninja-release -R "^(backlog\.r8_257\.ac01|test_consent_gate|test_consent)$"

Expected: `mg2530_consent_rights_check: OK` (planted reverted rule refused), and the consent gate test passes with 0
requests for imported material under a plain grant. No network, no provider.
