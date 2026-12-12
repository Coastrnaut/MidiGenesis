# MG-1199 OD-R8-15 audit rows

| test | change | reason | replacement |
|---|---|---|---|
| governance.temp_leak_extended | new extended-tier leak check | research.r6_e51 is extended-tier since MG-1014/1087 | the default check no longer re-runs it |
| governance.temp_leak | judges first runs, re-runs only subjects without a current stamp; research.r6_e51 left its list | the second, sequential run of 17-18 subjects made it the longest default-tier test (343 s) | the subjects' own first runs (stamp runner, own TEMP roots); re-run path kept for filtered runs |
| governance.temp_leak_selftest | new planted self-test | FR-009: a planted leaked file and leaked child process must still fail | none (new) |
