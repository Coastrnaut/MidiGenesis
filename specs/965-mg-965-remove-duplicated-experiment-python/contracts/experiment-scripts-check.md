# Contract: governance.r7_experiment_scripts

- Command: `cmake -DREPO=<root> -P tests/governance/r7/experiment_scripts_test.cmake`.
- Inputs: scripts/experiments/e*/analysis.py, tests/governance/r7/experiment_scripts_exemptions.txt, the three planted
  copies. Nothing outside scripts/experiments and tests/governance/r7 is read; out/ is never walked.
- Output: one `FAIL <file>: <rule> (<detail>)` per violation; `r7_experiment_scripts: OK (<n> scripts, <m> exemptions)`
  only when no violation exists and every planted copy produced its expected FAIL line internally.
- Registration: PASS `r7_experiment_scripts: OK`, FAIL `(^|\n)FAIL `, no target dependency, no Python.

# Contract: governance.r7_thin_wrappers enforce mode

- Default MODE becomes `enforce`: any logic site outside the allowed places and the retained list prints `FAIL ` and
  fails; the planted wrapper copy must fail.
