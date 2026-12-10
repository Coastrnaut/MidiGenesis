# Quickstart: MG-1013

From the slot root, through the token wrappers (CLAUDE.md slot rules):

1. Reconfigure (CMake files changed): `cmake --preset windows-msvc-ninja` (build token).
2. Build: `cmake --build --preset agent-ninja-release -j 8` (build token).
3. Tests: `ctest --preset agent-ninja-release -R "^build\.(core_only|oracle_warnings|incremental_graph|option_split_fp)$" -j 4 --timeout 900`
   then `^(governance|docs)\.` and `^build\.` (test token).
4. Refusal by hand: `cmake -S . -B <tmp> -DMIDIGENESIS_BUILD_RESEARCH_TOOLS=OFF` -> configure error naming the option.
5. Full core-only build (evidence once, build token): `cmake -DFULL=ON ... -P tests/cmake/core_only_test.cmake`.
