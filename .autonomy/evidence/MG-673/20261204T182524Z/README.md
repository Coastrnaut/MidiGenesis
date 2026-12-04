# MG-673 (R6-013) evidence: TENSION and CADENCE realisation

Revision tested: 505cd1782a9770b1ffc7803859ccb0d9e2bcf2f5 (branch feat/mg-673-tension-cadence, main a62ca41d merged).
Build: `cmake --preset windows-msvc`; `cmake --build --preset windows-msvc-release -j 8` (below normal), exit 0.
Core presets (windows-msvc-core*): not built in the slot (B6); the lead's batch gate covers them.
Home-directory paths are written as `%USERPROFILE%`. No credentials, offline, 0 USD.

| Step | Command | Exit | Log | sha256 |
|------|---------|------|-----|--------|
| count check | `ctest --preset windows-msvc-release -N -R "^(core\.r6_tension_realised\|core\.r6_cadence_realised)"` (Total Tests: 2) | 0 | count-check.log | d1400a1a7505f3d1b4a5f33da081fb8d156805e0ad5982c740588b92dd74a8d8 |
| named tests | `ctest --preset windows-msvc-release -R %R6RX% -j 8 --output-on-failure -V` (2/2 passed; min rho 0.829, 480/480 cadence points met) | 0 | named-tests.log | dbc05f07c333d9e920d26dfe9a26bc8900f40564a0433012f269516c2b2057d4 |
| full Release suite | `ctest --preset windows-msvc-release -j 8` (QT_QPA_PLATFORM=offscreen): 1268/1270 passed; test_professional_mode, test_studio failed under load | 8 | release-full.log | e9ea3a7a6523d69bb580f58bd1328d1229c5acab6f1c06b4070920800701efa5 |
| rerun alone | `ctest --preset windows-msvc-release -R "^(test_professional_mode\|test_studio)$" -j 1` (2/2 passed) | 0 | release-rerun.log | 1086bef97d69bbcc98c69d487c2dbb292d49a5e914d20535a61d109626f2e214 |

Re-pinned values (old -> new) are listed in specs/673-mg-673-tension-and-cadence-realisation/plan.md, Known issues.
