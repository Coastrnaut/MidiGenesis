# Quickstart: MG-2319

Build: `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis mg_musicxml_xsd`

Tests: `ctest --preset agent-ninja-release -R "^(backlog\.r8_046\.|export\.musicxml_xsd$|cli\.r6_export_report$|core\.musicxml_|core\.r6_export_drop_report)"`

Expected: every test passes; `backlog.r8_046.ac0N` prints `mg2319_musicxml_part1_check acN: OK`.
Planted faults: revert one behaviour (see research.md) and the matching ac test prints FAIL lines.
