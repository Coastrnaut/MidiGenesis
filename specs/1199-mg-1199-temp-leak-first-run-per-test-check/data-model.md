# Data model: MG-1199

| Entity | Fields | Rules |
|---|---|---|
| Subject | name, list (default or extended), per-test root, ran-in-invocation (yes/no), first-run result (passed/failed) | default list = today's 18 minus research.r6_e51 (17); extended list = research.r6_e51 |
| Per-test root | path `<build>/test-temp/lNN`, `e01` for research.r6_e51, named in `<build>/temp-leak/<subject>.root` (or the subject's own TEMP when it already sets one) | emptied by `governance.r8_test_temp_reset` before subjects run; read by the check after |
| Ran stamp | `<build>/temp-leak/<name>.ran`: run id, start UTC, end UTC, exit code | written by the stamp runner; counts only when complete and newer than the invocation marker, else absent (re-run) |
| Invocation marker | `<build>/temp-leak/invocation.start`: run id, UTC time | written by governance.r8_test_temp_reset at the start of each invocation |
| Verdict per subject | first-run OK / first-run LEAK (paths) / cannot judge (reason) / re-run OK / re-run LEAK / not in this build | any LEAK or cannot judge fails the check |
| Leftover report | `<build>/temp_leak/leftovers.txt`: subject, relative path, size, time | written before the check exits; files kept |

State per subject: not run → (re-run path) judged; ran passed → judged from root; ran failed → cannot judge.
