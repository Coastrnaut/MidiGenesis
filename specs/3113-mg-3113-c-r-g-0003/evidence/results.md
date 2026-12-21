# Results

Tested on 2026-12-21 at 6767fce2e5 (Release, windows-msvc-ninja). The four faults of MG-3473, 3083, 3113 and 3128 were planted
together in one temporary build, never committed, and removed before the last run. Clean before: 23 of 23 passed. With the
faults: 6 of 23 failed. Clean after: 23 of 23 passed.

| Fault | Test | Failing line |
|---|---|---|
| opening a finding does not record the earlier view (src/gui/studio_shell.cpp) | gui.finding_opens_in_roll | 'back()' returned FALSE. (Alt+Left shows bar 40), tests/gui/test_finding_audition.cpp(360) |
