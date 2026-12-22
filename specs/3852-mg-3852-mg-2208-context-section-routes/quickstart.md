# Quickstart: context section routes (MG-3852)

Build (through the token): `mg_core_tests midigenesis_ws mg_studio_tests`.

1. Core: `ctest --preset agent-ninja-release -R "^core\.context_section_routes$"` — library, alternatives, variant engine
   and generator.apply give the same notes; both codes on each; planted fault (section dropped) caught.
2. CLI: `ctest ... -R "^cli\.studio\.part_context_section$"` — flags reach the library; exit 5 with each code; no flags
   byte-identical.
3. Studio: `ctest ... -R "^gui\.variant_context_section$"` (offscreen) — keyboard route, accessible names, codes shown.
4. Governance: `-R "^governance\.(interface_index|r6_test_honesty|r6_studio_action_audit)$"`.
