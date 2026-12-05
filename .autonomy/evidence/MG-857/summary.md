# MG-857 (R6-282) evidence

Revision under test: 6c9e51f382ee79a49b9882892b22cdaf51522311 (merge of main into feat/mg-857-release-tools-offline-readiness). User-profile paths in logs redacted to %USERPROFILE% before the sha256 below.

| Step | Command | Exit | Result | Log | sha256 |
|---|---|---|---|---|---|
| configure | `cmake --preset windows-msvc` | 0 | configured | configure-final.log | 935218a286eec334c7e549a27d3a7261f3f598fa410c9923ea470316d57abf8c |
| build-release | `cmake --build --preset windows-msvc-release -j 8 (below normal)` | 0 | 0 errors | build-release-final.log | 4057644a70f7a4041413c270b8901f293f4ef8b35804be0fd0e8c79a337b7126 |
| full-release | `ctest --preset windows-msvc-release -j 8 (below normal)` | 0 | 100% passed, 1330/1330 | full-release-ctest.log | 6e5573e94280982a0f247f484c538e8377638a0640dfa3b605abfc01bfb10467 |
| named | `ctest -R offline_probe/offline_/release_readiness/r6_repo_check/docs.online_offer_policy -j 4` | 0 | 9/9 passed | named-tests.log | fa53a8444ee8bdb92756095b6b6cb4fb04c4cb8ecd7bd6c121e2855f4496ec8e |
| count-check | `ctest -N -R <named regex>` | 0 | Total Tests: 5 (4 named + governance.release_readiness_negative matched by the unanchored prefix; 5 before too) | count-check.txt | dd9945ecffc136965f3f6893a8d9e99718a05064292a5e9b598cc178063f6298 |
| ctest-names | `ctest -N before vs after` | 0 | 1330 = 1330, empty diff (also after merging main) | ctest-names.diff | e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855 |
| parity | `python -I .autonomy/evidence/MG-857/parity_run.py` | 0 | 132 cases, 0 different verdicts | parity.md | b85711d81be69420a37fa647debcb65795b59f63624ae49b66e6ab77e5bfbf22 |

Core release: skipped in the slot (B6, gate covers). Debug: not built (speed rules).
