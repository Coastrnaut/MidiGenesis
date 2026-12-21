# Results

Tested on 2026-12-21 at 6767fce2e5 (Release, windows-msvc-ninja). The four faults of MG-3473, 3083, 3113 and 3128 were planted
together in one temporary build, never committed, and removed before the last run. Clean before: 23 of 23 passed. With the
faults: 6 of 23 failed. Clean after: 23 of 23 passed.

| Fault | Test | Failing line |
|---|---|---|
| DENSITY is ignored in src/mgl/compiler.cpp | cli.control_change_same_seed | REGISTER E1..E3; DENSITY 0.8 -> REGISTER E1..E3; DENSITY 0.6: BASS did not change as meant (fewer): 16 notes before, 16 after |
