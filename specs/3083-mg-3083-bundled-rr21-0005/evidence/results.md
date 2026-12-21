# Results

Tested on 2026-12-21 at 6767fce2e5 (Release, windows-msvc-ninja). The four faults of MG-3473, 3083, 3113 and 3128 were planted
together in one temporary build, never committed, and removed before the last run. Clean before: 23 of 23 passed. With the
faults: 6 of 23 failed. Clean after: 23 of 23 passed.

| Fault | Test | Failing line |
|---|---|---|
| the cadence is copied from the subtype, without "undefined", in src/analysis/seam_table.cpp | cli.seam_table_section_ends | section end 1: bar 9, cadence none, subtype none; expected bar 9, cadence undefined, subtype none |
