# MG-851 (R6-275) evidence summary: checks batch handoffs and the evaluation protocol

Branch feat/mg-851-checks-handoffs-eval (slot 8). Three Python checks ported to `mg_repo_check` subcommands: handoff,
round5-handoff, evaluation-protocol. The six CTest registrations moved to tests/repo_check/batches/r6-275.cmake with the
same names, pass expressions and timeouts; the 3 scripts and the harness tests/scripts/test_evaluation_protocol_check.py
were deleted in the switch commit f70481c2a, after parity was recorded (commit with parity.md before it). The research
register loader moved unchanged from provider_privacy.cpp to tools/repo_check/checks/source_register.h; shared handoff
text rules live in tools/repo_check/checks/handoff_text.h. Three Python suites outside the batch that used the handoff
checks (governance.ledger_extend_negative, governance.ledger_extend_round5_negative, governance.reconcile_no_side_effects)
now run the subcommands through MG_REPO_CHECK_EXE (set by CTest) with unchanged names and verdicts.

| Step | Command | Result | Log |
|---|---|---|---|
| Red step | pre-port `mg_repo_check <sub> [--self-test]` for the 6 new commands | every command exits 2 (unknown subcommand) | red-planted.log |
| Parity (scripts present) | `python -I .autonomy/evidence/MG-851/parity_run.py <mg_repo_check.exe> out/mg851/parity` | exit 0, 92/92 comparisons agree: 3 current-tree, 77 planted roots (29 handoff, 21 round5-handoff, 27 evaluation-protocol), 8 `--ledger` cases (synthetic ledgers, missing ledger), 1 missing-protocol tree, 3 self-test exits | parity.md, tests/repo_check/parity/r6-275.json |
| ctest -N names | before (base d3b0577e8 + merge of MG-848) vs after the switch | 1329 = 1329, diff empty | ctest-names-before.txt, ctest-names-after.txt, ctest-names.diff |
| ctest -N after merging main | merged 41de8c082 | 1330; the only added name is governance.r6_owner_tools_cmake (main's MG-865); none removed | ctest-names-after-merge.txt, ctest-names-added-by-main.txt |
| git ls-files of the 4 replaced files | `git ls-files scripts/handoff_check.py scripts/round5_handoff_check.py scripts/evaluation_protocol_check.py tests/scripts/test_evaluation_protocol_check.py` | empty | ls-files.txt |
| Named and dependent tests | ctest -R the 7 batch tests + batch_parity + helpers + provider_privacy(_negative) + ledger_extend(_round5)_negative + reconcile_no_side_effects | 13/13 passed (both ledger-extend handoff cases ran, not skipped) | named-tests.log |
| Count check | `ctest -N -R "^(governance\.handoff|...|governance\.r6_repo_check_batch_parity)"` | 7 listed: the 6 named + governance.evaluation_protocol_negative (unanchored prefix; plan Known issues I1) | count-check.txt |
| Portability | include list and scan for platform, process, shell and network calls | standard library + repo_check headers only; one literal hit is a fenced-block label in a fixture string | portability.log |
| Configure + Release build after the final merge | `cmake --preset windows-msvc`; `cmake --build --preset windows-msvc-release -j 8` (below normal) | exit 0 | configure-final.log, build-release-final.log |
| Full Release ctest | `ctest --preset windows-msvc-release -j 8` (below normal) | 1328/1330 passed; failed under load: governance.r6_premerge_freshness (134 s), core.project_large_import (bomb/oversize cases) | full-release-ctest.log |
| Rerun of the two failures alone | `ctest -R "^(governance\.r6_premerge_freshness|core\.project_large_import)$"` | 2/2 passed; neither touches this batch's files | rerun-failures.log |
| Core release build and tests | not run in the slot | skipped (B6, gate covers) | - |

Before the final merge (at 95a40e7da, main b43c128d3) the same full suite passed 1329/1329.

## Log sha256

```text
cf17ff65ac8c109ed5f3d98a93a3fce1924eb752ff392fa99a8eea85b821aece *parity.md
dc1ed5d3de884f0cace5490dea8cd8d9594e64211d1fea8d498615ee80c2840c *red-planted.log
01981579e27f0e5fa35727c1d9207bcdf5199e2401531c3cb9f6e55f44817a34 *ctest-names-before.txt
01981579e27f0e5fa35727c1d9207bcdf5199e2401531c3cb9f6e55f44817a34 *ctest-names-after.txt
e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855 *ctest-names.diff
318aea666f52c96ca8ed325cf90f82eb529bf0af127863ca3d8d9b242f175fbb *ctest-names-after-merge.txt
b6fec1b3434a6097ab0606faea542b320a9691f427cef1d47b64bd3eb222ce38 *ctest-names-added-by-main.txt
c960835edfc37794142fe8a40e3b127cb546788204ed9d339177beb6e09b014a *named-tests.log
bc855d95672941bc97c86ee37329499bafeaa3df8e80c31070c88572f8855507 *count-check.txt
be9b13a801846fd2d188540fde40723d310229822cb7440a87b414e38acf52e0 *portability.log
e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855 *ls-files.txt
f5cb654450f2c843be0bd9934c5cb081f22c1d63d84397a26661b6aa10719b42 *configure-final.log
c48bb962e6fcda0715fdd1ba49f6ff4cce3e0289d25ad7586cb58b1cede8f631 *build-release-final.log
36ab14936b963a75b0be5147c75bf442f086b399dc49f65a83303322495298f0 *full-release-ctest.log
8bae00bf75148248e84f46c279850b63274a8f4d268b539fc788eefbbe42991c *rerun-failures.log
10dd92225a7a5b05a9b6623dcfcd6ec26a8b218e16e3b7a5f61ecfc6cb961946 *tests/repo_check/parity/r6-275.json
```

Revision: evidence recorded at branch head 41de8c082 (after merging main a3a8feb0f).
