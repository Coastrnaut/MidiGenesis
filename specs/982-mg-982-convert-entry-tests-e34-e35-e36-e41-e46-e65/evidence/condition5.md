# MG-982 condition 5 (FR: old vs new on the same inputs), prepared 2026-12-08; runs in the post-merge combined gate round (owner 2026-12-08: no build or test run in the slot)

Required matches (equivalence-checklist 1.5): outcome category, estimate sign, p, Holm input, units counted, not_estimable / not_run / technical_failure records; Track B tolerance only where floating-point order differs. Inputs D, S, P only; no registered mode (registered appears only as planted refusals, e.g. test_e41.cpp:449 bounded-registered refused).

| entry | old side | new side | comparison that the gate round runs | record |
|---|---|---|---|---|
| E34 | tests/r6/e34/test_e34.py on the oracle export (old-verdicts.txt: verdict and OK line on the same build) | tests/r6/e34/test_e34.cpp (mg_evidence entry analyze on the recorded runs) | research.r7_equiv_e34: old analysis (oracle export) and new `entry analyze` on the same D/S/P inputs, field by field; plus the mutation run (mutation-cases.txt) on the same planted inputs | docs/lab/engineering/rounds/round7/equivalence/e34.md |
| E35 | tests/r6/e35/test_e35.py on the oracle export (old-verdicts.txt: verdict and OK line on the same build) | tests/r6/e35/test_e35.cpp (mg_evidence entry analyze on the recorded runs) | research.r7_equiv_e35: old analysis (oracle export) and new `entry analyze` on the same D/S/P inputs, field by field; plus the mutation run (mutation-cases.txt) on the same planted inputs | docs/lab/engineering/rounds/round7/equivalence/e35.md |
| E36 | tests/r6/e36/test_e36.py on the oracle export (old-verdicts.txt: verdict and OK line on the same build) | tests/r6/e36/test_e36.cpp (mg_evidence entry analyze on the recorded runs) | research.r7_equiv_e36: old analysis (oracle export) and new `entry analyze` on the same D/S/P inputs, field by field; plus the mutation run (mutation-cases.txt) on the same planted inputs | docs/lab/engineering/rounds/round7/equivalence/e36.md |
| E41 | tests/r6/e41/test_e41.py on the oracle export (old-verdicts.txt: verdict and OK line on the same build) | tests/r6/e41/test_e41.cpp (mg_evidence entry analyze on the recorded runs) | research.r7_equiv_e41: old analysis (oracle export) and new `entry analyze` on the same D/S/P inputs, field by field; plus the mutation run (mutation-cases.txt) on the same planted inputs | docs/lab/engineering/rounds/round7/equivalence/e41.md |
| E46 | tests/r6/e46/test_e46.py on the oracle export (old-verdicts.txt: verdict and OK line on the same build) | tests/r6/e46/test_e46.cpp (mg_evidence entry analyze on the recorded runs) | research.r7_equiv_e46: old analysis (oracle export) and new `entry analyze` on the same D/S/P inputs, field by field; plus the mutation run (mutation-cases.txt) on the same planted inputs | docs/lab/engineering/rounds/round7/equivalence/e46.md |
| E65 | tests/r6/e65/test_e65.py on the oracle export (old-verdicts.txt: verdict and OK line on the same build) | tests/r6/e65/test_e65.cpp (mg_evidence entry analyze on the recorded runs) | research.r7_equiv_e65: old analysis (oracle export) and new `entry analyze` on the same D/S/P inputs, field by field; plus the mutation run (mutation-cases.txt) on the same planted inputs | docs/lab/engineering/rounds/round7/equivalence/e65.md |

Gate-round step: `ctest --preset windows-msvc-release -R "^research\.r7_equiv_(e34|e35|e36|e41|e46|e65)"` and the feature mutation run; copy the verdict lines here.

## Result (slot-2, feat/mg-981-982-close, main b24c1713e, 2026-12-08 EST; evidence/targeted-tests.txt)
Old (oracle export analysis on the old test's simulated studio and planted inputs) against new (`mg_evidence entry analyze` on the same D/S/P inputs), field by field, plus each harness's failing-verdict guard (one planted difference must fail the comparison):
- research.r7_equiv_e65_failing_verdict ...   Passed    1.13 sec
- research.r7_equiv_e34_failing_verdict ...   Passed    0.90 sec
- research.r7_equiv_e35_failing_verdict ...   Passed    1.38 sec
- research.r7_equiv_e46_failing_verdict ...   Passed    1.14 sec
- research.r7_equiv_e41_failing_verdict ...   Passed    1.41 sec
- research.r7_equiv_e36_failing_verdict ...   Passed    0.64 sec
- research.r7_equiv_e46 ...................   Passed   25.57 sec
- research.r7_equiv_e41 ...................   Passed   10.57 sec
- research.r7_equiv_e36 ...................   Passed   15.95 sec
- research.r7_equiv_e65 ...................   Passed    9.99 sec
- research.r7_equiv_e34 ...................   Passed    8.37 sec
- research.r7_equiv_e35 ...................   Passed    8.08 sec
  `r7_equiv_e46: OK (145 checks)`
  `r7_equiv_e41: OK (97 checks)`
  `r7_equiv_e36: OK (125 checks)`
  `r7_equiv_e65: OK (148 checks)`
  `r7_equiv_e34: OK (123 checks)`
  `r7_equiv_e35: OK (132 checks)`
Every comparison matched (outcome category, estimate sign, p, Holm input, units counted, not_estimable / not_run / technical_failure records); every failing-verdict guard failed as required (WILL_FAIL). No test invoked `--mode registered` except the planted refusals. The same-input mutation comparison is in evidence/mutation.log.
