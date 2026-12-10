# Quickstart: validate MG-1015

From the slot root, through the build/test token (CLAUDE.md slot rules):

1. Configure and build (Release, Ninja): `cmake --preset windows-msvc-ninja`, then
   `cmake --build --preset agent-ninja-release --target mg_evidence_r8_call_provenance_tests`.
2. Run the feature tests: `ctest --preset agent-ninja-release -R "^evidence\.r8_(crosswalk|crosswalk_selftest|call_provenance)$" -j 4 --timeout 900`.
   Expected: 3/3 pass; the check prints `r8_crosswalk: OK 42 rows; kit-operation 6, invariant-tests 18, retire 15, research-decides 3; pending 42, approved 0, rejected 0`.
3. Retirement query by hand (no build needed): `cmake -DREPO=. -DRETIRE=E09 -P tests/evidence/entries/crosswalk/crosswalk.cmake`
   → `crosswalk: retire E09: refused: research approval pending`.
4. Mutation (once, not committed): drop `"config"` from the key in `callLogDifference`, rebuild the test, run it:
   the config-only case fails; revert; log in `evidence/mutation-config-blind.log`.
5. Governance/docs: `ctest --preset agent-ninja-release -R "^(governance|docs)\." -j 4 --timeout 900` (4 known
   round8/integ failures ignored per the brief).
