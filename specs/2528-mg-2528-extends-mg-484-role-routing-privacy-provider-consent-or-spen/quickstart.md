# Quickstart: MG-2528
Build `mg_core_tests` (and `mg_qt_tests` for the body half), then
`ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.r8_255\.ac0[1-4]|core\.provider_routing)$"`.
Expected: `routing_privacy_check: OK` for each ac; see [contracts/routing-privacy.md](contracts/routing-privacy.md).
