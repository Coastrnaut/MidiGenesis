# Quickstart: MG-2614

1. Build `mg_core_tests midigenesis` through the build token.
2. Regenerate the planted export report golden (`mg_core_tests r6_export_report_check ... --write-golden`), note old/new hash.
3. `ctest --preset agent-ninja-release -R "^(backlog\.r8_341\.|cli\.r6_export_report$|backlog\.cap_export_roundtrip_report\.)"`.
