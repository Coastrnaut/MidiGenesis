# Quickstart: test tiers (MG-1014)

All builds and tests run from the slot root through the token wrappers (CLAUDE.md slot rules).

1. Configure and build: `cmake --preset windows-msvc-ninja`, then `cmake --build --preset agent-ninja-release -j 8`.
2. Checks: `ctest --preset agent-ninja-release -R "^build\.(tiers|tier_gate)$" -j 4 --timeout 900`
   (expect `tiers_test: OK` and `tier_gate: OK`).
3. Membership: `cmake -DBUILD_DIR=build/windows-msvc-ninja -DCONFIG=Release -DOUT=<tmp>/tiers -P cmake/tier_manifest.cmake`
   (expect `tiers: OK` with gate equal to all, extended 0, release 0).
4. Presets: `ctest --preset agent-ninja-tier-fast -N` lists the governance, docs and build checks;
   `ctest --preset agent-ninja-tier-extended -N` lists 0 tests.
5. Regression: `ctest --preset agent-ninja-release -R "^(governance|docs)\." -j 4 --timeout 900`.
