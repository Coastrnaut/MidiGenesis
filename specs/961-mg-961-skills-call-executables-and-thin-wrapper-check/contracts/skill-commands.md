# Contract: skill command lines, O9 cases and the two checks (MG-961)

## Skill lines

Every fenced `sh` line in .claude/skills/r6-*/**.md starts with `<evidence>/mg_evidence ` or
`MG_OP_PYTHON=python <evidence>/mg_evidence ` (runner verbs plan, run). Verbs: op plan|run|studio|status|verify|replay|
report|new-experiment|freeze; run. Options per verb as MG-956..MG-959 and MG-951 contracts. Never `--bin-root`
in a skill.

## O9 cases (minimum)

| verb | 0 | 2 | 3 | 5 | 7 |
|---|---|---|---|---|---|
| op plan | dev entry planned | missing --dev-bin | MG_OP_PYTHON unset | bad --clock | session exists |
| op run | dry run done | unknown option | no such session | secret-like argument | the first exit-7 refusal row of MG-956's op run table (named in the log) |
| op status | status of session | unknown option | no such session | bad session name | - |
| op verify | verified dev transcript | unknown option | no such session | secret-like argument | - |
| op replay | replayed | unknown option | no such session | secret-like argument | unverified session |
| op report | report | unknown option | no such session | secret-like argument | - |
| op new-experiment / freeze | written | unknown option | no prereg (freeze) | fixtures not JSON | name exists / frozen |
| run (prereg form) | run.py exit 0 | bad path | unreadable entries | run.py non-zero | not frozen |

`-` = the verb has no path to that code (stated in the log). Exit 1: no command-line path (reason in the log).

## `governance.r7_thin_wrappers`

`cmake -DROOT=<repo> -DWORK=<dir> -DMODE=report|enforce -P tests/governance/r7/thin_wrappers_test.cmake`
- Lines: `retained <path> (<reason>)`, `site <file>:<line> <category>`; enforce mode: `FAIL <file>:<line> <category>`.
- Self-test: planted_wrapper.py.txt scanned in enforce mode must give `site ...:<line> hash`.
- OK: `r7_thin_wrappers: OK (report-only, N sites)` or `r7_thin_wrappers: OK (enforce, 0 sites)`, only when the scan
  finished and the planted case was caught. PASS regex `r7_thin_wrappers: OK`, FAIL regex `(^|\n)FAIL `.

## `governance.r7_skills_executables`

Old side: tests/r6/operator/skills/old_commands.txt (command lines captured at the pre-MG-961 revision, revision and
source sha256 in its header), run with studio.py. New side: current text, mg_evidence.
Compared: plan table and plan_sha256, outcomes, chain head, replay outcome and first_mismatch, report runner outcome;
files via `mg_evidence equiv compare` where both sides write them; O9 cases (exit, error code, output form). Planted
failing case: an unknown verb line (both exit 2; the test requires the failure). OK line `r7_skills_executables: OK`
only when everything matches; FAIL regex `(^|\n)FAIL `.
