# Quickstart: MG-2535 part 1

Build (through the build token, from the slot root):

    cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis_ws

Run:

    cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.r8_262\.|^docs\.audit_fields|transcript"

Expected: `archive_open_report_check: OK` for backlog.r8_262.ac01 and .ac03. Planted fault (`MG_PLANT_COMBINED=1` style
switch inside the test: the combined one-line formatter) is caught by the check that two separate lines exist.
