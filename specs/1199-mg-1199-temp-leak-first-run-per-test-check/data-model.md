# Data model: MG-1199

| Entity | Fields | Rules |
|---|---|---|
| Subject | name, list (default or extended), per-test root, ran-in-invocation (yes/no), first-run result (passed/failed) | default list = today's 18 minus research.r6_e51 (17); extended list = research.r6_e51 |
| Per-test root | path `<build>/test-temp/<name>` (or the subject's own TEMP when it already sets one) | emptied by `governance.r8_test_temp_reset` before subjects run; read by the check after |
| Run log | `<build>/Testing/Temporary/LastTest.log` | subject is "ran" when a "Testing: <name>" block with a pass/fail line is present |
| Verdict per subject | first-run OK / first-run LEAK (paths) / cannot judge (reason) / re-run OK / re-run LEAK / not in this build | any LEAK or cannot judge fails the check |
| Leftover report | `<build>/temp_leak/leftovers.txt`: subject, relative path, size, time | written before the check exits; files kept |

State per subject: not run → (re-run path) judged; ran passed → judged from root; ran failed → cannot judge.
