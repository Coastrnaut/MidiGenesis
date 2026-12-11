# Studio 2.0 UX and design-system document checks (MG-309..MG-313). Included from tests/CMakeLists.txt inside the
# Python3_FOUND guard. Offline, text-only (no Qt), so they run in every preset including core-only.

# MG-309: ux.capability_map(_negative) moved to tests/repo_check/batches/r6-268.cmake (MG-844).

# MG-310 ux.glossary(_negative): mg_repo_check ux-glossary, tests/repo_check/batches/r6-270.cmake (MG-846).

# MG-311 ux.wireframes(_negative) and MG-312 design.tokens(_negative): mg_repo_check ux-wireframes / design-tokens,
# tests/repo_check/batches/r6-269.cmake (MG-845).

# MG-313 ux.trust_language(_negative): mg_repo_check ux-trust, tests/repo_check/batches/r6-270.cmake (MG-846).

# MG-314 ux.usability_baseline_negative: mg_repo_check ux-baseline --self-test, tests/repo_check/batches/r6-269.cmake (MG-845).
