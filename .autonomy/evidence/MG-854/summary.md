# MG-854 (R6-278) evidence summary

Revision: 3b9e4d649b92a9eaf4967dc7587364e359d8f095 (slot branch after the final `git merge main`). Core presets: skipped (B6, gate covers).

| Log | Command | Exit | sha256 |
|---|---|---|---|
| configure-final.log | `cmake --preset windows-msvc` | 0 | 5183214540e04f83984f6edec4c7aee4f36d7ddcc0a711f419149b8fb1deffd0 |
| build-release-final.log | `cmake --build --preset windows-msvc-release -j 8` (below normal) | 0 | c4e7e797123667556b67ad6fb174752e80d92b1468d8db44b16c82f96b1354bd |
| full-release-ctest.log | `ctest --preset windows-msvc-release -j 8` (below normal) | 8 (1328/1330; test_professional_mode and governance.r6_premerge_freshness failed under load) | 183fb88f1c80f841a9c53cb3eae1bef47286de779f0bbfd92f55f81753e47074 |
| rerun-load-failures.log | `ctest --preset windows-msvc-release -R "^(test_professional_mode\|governance\.r6_premerge_freshness)$" -j 1` | 0 (2/2) | 3b36cdfaede80c5aa2ee8a46f312960f924ed0d95d6f7696f26d20d54de52f53 |
| named-tests.log | the 7 batch tests, batch parity, provider-privacy and evaluation-protocol pairs | 0 (12/12) | 5588c1545e1ca3b2e862cc0a57f959e4d168c12fff19706c086a55a7471005f5 |
| red-planted.log | the four `--self-test` runs with the check bodies stubbed (temporary build, reverted) | 1 each | 0dd6bc4bb4c5f13d451ff7055fed9564a5e51823cb66f46ef0d6cf220263fa0c |
| reader-consolidation.log | replay of the recorded R6-272 provider-privacy and R6-275 evaluation-protocol verdicts | 0 (52/52) | 9d66e346b69dc630e9bd6efd42e806c982b0b21a061bb800b3652bd82e010006 |
| parity.md | parity runner (out/mg854-parity/run.py, not committed), Python beside C++ | 0 (122/122 equal) | ebff95e46ed1895d45df8c3424a448622949011403a8156200f15e2e59bd2db4 |
| ctest-names.diff | `diff ctest-names-before.txt ctest-names-after.txt` (1330 names each) | 0 (empty) | e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855 |
| count-check.txt | brief count regex: 7 (two preserved _negative names share the prefix); end-anchored: 5 | - | 4018b940151f264e014c3c17c0872233ec788c88ab1c69c7d4094b6b21b3262a |
| portability.log | grep windows.h/Win32/COM/cmd/powershell in the new files | 0 hits | 4e70ca677c3620068a06e646c844a511f7d4b5266f6dba862e7bba6145b7cc4d |
