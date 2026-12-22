# Quickstart: MG-2969

Build: `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target midigenesis`

Run: `midigenesis generate --prompt "Dark synthwave in D minor, chorus in A major" --seed 2026 --out x.mid --project x.mgproj`
Expect: `prompt key: D minor (stated "in D minor")` and `conflict: several keys requested; using the first (D minor)`; x.mgproj metadata promptConflicts holds that line.

Tests: `ctest --preset agent-ninja-release -R "^cli\.mg2969_"` (through the test token).
