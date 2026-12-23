# Analysis: MG-4186 (speckit-analyze, 2026-12-22)

| ID | Severity | Finding | Applied |
|---|---|---|---|
| I1 | MEDIUM | command sample interleaved damaged lines; tab puts them after | contract: readable first, then damaged |
| C1 | MEDIUM | readable candidates need a number on the command line | T001 keptNumber, T002 fills it |
| U1 | MEDIUM | edge case assumed the store refuses a child of a damaged parent | spec edge case reworded; T004 asserts either |
| G1 | LOW | FR-008 (whole-store failure) has no test | read in code at converge |

Coverage 9/9 FR (FR-008 partial), 5/5 SC; 0 critical; constitution: no conflict.
