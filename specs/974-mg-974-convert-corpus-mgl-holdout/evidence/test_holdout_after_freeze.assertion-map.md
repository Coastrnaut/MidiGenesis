old: tests/r6/holdout/test_holdout_after_freeze.py assertions: 15 new: tests/r6/holdout/holdout_after_freeze_check.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) (tests/r6/experiments.cmake, included inside the Python3_FOUND block of tests/governance/CMakeLists.txt; registered with mg_r7_converted_test on the mg_core_tests runner; TIMEOUT 300 and PASS_REGULAR_EXPRESSION "<test name>: OK" kept)

Counting rule (T3): one site per `c.expect(` call (15 sites; lines 99 and 102 are the two branches of the repository
check and are counted separately); every row is `exact`: each condition, constant, outcome string, exit code and
message is copied (`bad_dependants` is ported line for line, None printed as None). Subjects (subprocesses, as
before): the retained `python -I scripts/experiments/corpus.py holdout unseal` (T4, unchanged) on the synthetic
stand-in set in the scratch folder under the build tree (holdout_standin.cpp, the port of standin.py, git through the
`--git` tool), and the verification, which MG-913 moved to `midigenesis_studio_core studio corpus holdout-verify
--root` (same outcome strings and exit codes as the old `corpus.py holdout verify`). The ledger read for AC3 is
.autonomy/ledger.json as before. The real sealed set is never opened. Every check runs; the OK line only when all pass.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 43 | "AC1 refused without an evidence-build record": unseal exit 7 | refusal | HF-001 | exact |
| 44 | "AC1 nothing copied": holdout folder == [sealed.sha256] | refusal | HF-002 | exact |
| 46 | "AC4 stand-in still sealed": verify exit 0 and outcome "sealed" | refusal | HF-003 | exact |
| 52 | "target already holding files refused": unseal exit 7 | refusal | HF-004 | exact |
| 54 | "unexpected file reported": outcome "holdout_files_unexpected" | refusal | HF-005 | exact |
| 59 | "unseal after the freeze": outcome "unsealed" | freeze | HF-006 | exact |
| 62 | "AC2 verified": outcome "verified" | freeze | HF-007 | exact |
| 69 | "AC2 other commit reported": outcome "unseal_not_after_freeze" | freeze | HF-008 | exact |
| 77 | "unseal with an unrelated source commit": outcome "unsealed" | freeze | HF-009 | exact |
| 80 | "AC2 not descending reported": outcome "unseal_not_after_freeze" | freeze | HF-010 | exact |
| 85 | "AC3 experiment and integration dependants accepted": bad_dependants(planted) == [] | dependants | HF-011 | exact |
| 87 | "AC3 planted product dependant reported": == ["MG-9003 (R6-901, kind build)"] | dependants | HF-012 | exact |
| 90 | "AC3 ledger: non-experiment features depend on MG-776": bad == [] | dependants | HF-013 | exact |
| 99 | "AC2 repository unseal verified": with the unseal record present, outcome "verified" | repository | HF-014 | exact |
| 102 | "AC4 repository still sealed": outcome "sealed" and the holdout folder holds only sealed.sha256 | repository | HF-015 | exact |
