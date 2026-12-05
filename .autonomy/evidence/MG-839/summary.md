# MG-839 evidence summary

Revision: ae77164c34ccf2877f106ce4a64ecf1b1bb3f725 (branch feat/mg-839-ledger-cpp-part3, main merged at 929b91748)

| Step | Command | Exit | Log | sha256 |
|------|---------|------|-----|--------|
| Configure | `cmake --preset windows-msvc` | 0 | configure-final.log | 34e3c94aff106c14f455d9ba73e71f30d60cd1369cb86f09d37c13772a0ef5d2 |
| Release build | `cmake --build --preset windows-msvc-release -j 8` (below normal) | 0 | build-release-final.log | 109ce6aabfcdb906b0baf599ffd35dad130a89f92210d81e48a652c80ce31fc7 |
| Named tests | `ctest --preset windows-msvc-release -R <5 named + baseline_negative>` | 0 (6/6) | named-tests.log | 3b566d197a1ff9b4ef0d239e93cd67d68e6950f939be55f7d2090b41e4513122 |
| Count check | `ctest -N -R <5 named>` | 0 (Total Tests: 5) | count-check.txt | e24939f9320298ea7d144956cd0ad2d54eb0c6319e11751183849518e8809bf9 |
| Full Release ctest, run 1 (before the pin fix and the MG-842 merge) | `ctest --preset windows-msvc-release -j 8` (below normal) | 8 (1323/1324; governance.r6_pin_manifest: a SHA-256 literal in baseline_negative.cmake, fixed with string(REPEAT)) | full-release-run1.log | 4b2779ffbee844277a94ca15bc3b38103d61db0728e3819783015b8abba56d29 |
| Full Release ctest, final | `ctest --preset windows-msvc-release -j 8` (below normal) | 8 (1325/1326; test_studio_pages failed silently under load from other slots' studio tests) | full-release.log | 5a3c038223b475826154ea5e06b715d1d4d6c0c3bc44fa20781568ac37f78688 |
| test_studio_pages solo reruns | `ctest --preset windows-msvc-release -R ^test_studio_pages$` | rerun 1: 8 (still loaded); rerun 2: 0 (Passed 14.73 s) | rerun-test_studio_pages.log | a6d20efcf76b34970767888096fbc8efa9e35555dbd23496df988c655e30d641 |
| Core Release | skipped (B6, gate covers) | - | - | - |

Differential: ledger-diff.md (12 ledgers SAME, 5 modes SAME). Parity before deletion: parity.md. CTest names: ctest-names-before.txt / ctest-names-after.txt (MG-839 adds only governance.r6_ledger_cpp_evidence_diff).
Checklist unticked count: 0
