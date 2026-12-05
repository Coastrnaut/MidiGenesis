# MG-862 (R6-280) evidence summary

Revision: branch feat/mg-862-oracle-consumers, merge of main 9e3c236cf at 7d31e591d (final runs).

| Step | Command | Exit | Log | sha256 |
|---|---|---|---|---|
| configure | cmake --preset windows-msvc | 0 | configure-final.log | 7819f459b7db1d8b922c16d373545240cfcac958eea0115cf336dbcf2fc76e9b |
| build | cmake --build --preset windows-msvc-release -j 8 (below-normal) | 0 | build-release-final.log | 826d4bbbca52836b402a06829d4bb063d0065a6b59acdf7b4768e4d62813a524 |
| named tests (count check 5/5, plus governance.r6_repo_check_helpers) | ctest --preset windows-msvc-release -R <rx> -j 8 | 0 | named-tests.log | cb3509930a283037b13bec1368a40737a248bfb80b753d26bf288e5efd3c3132 |
| full Release suite after merging main | ctest --preset windows-msvc-release -j 8 (below-normal) | 0 (1328/1328) | full-release-ctest.log | 10f621b72d16702d3f6581a516503947fd43c4bfd3379aa2c35b1e9c13dbbe27 |
| parity before deletion | python -I parity_run.py <root> mg_repo_check.exe mg_core_tests.exe | 0 (70/70 equal) | parity.md | 16c79e8d72b9c9b351cb510f02305ea040425801907628bdd6d7794c3a0be51e |
| test names before/after | ctest --preset windows-msvc-release -N | 0 | ctest-names.diff (empty; 1327 before and after the switch) | e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855 |
| removed files | git ls-files <5 files> | 0 | git-ls-files.txt (empty) | e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855 |
| portability/offline scan | grep over the new files | 0 | portability.txt (clean) | 3c146ff7d8cc7e804eeae199f11491a9fd35105bc78e099b5ca06f52da513823 |
| core-release build and tests | - | skipped (B6, gate covers) | - | - |

Parity record: tests/repo_check/parity/r6-280.json sha256 7ac801e3e4b3150e7eb206a6658973b8737c67c6b855385e974efc3f71f7f7a4.
