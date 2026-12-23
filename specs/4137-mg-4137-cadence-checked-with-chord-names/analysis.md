# Analysis: MG-4137 (speckit-analyze, 2026-12-22)

| ID | Severity | Finding | Disposition |
|---|---|---|---|
| U1 | MEDIUM | T001 before-hashes come from drop 37b6567bed, not built from fb5dd0b012 | at T001 compare with this branch's compile; a difference is traced before it is used |
| C1 | LOW | FR-006 covered only inside ac01 | ac01 asserts the numeral message exactly |
| I1 | LOW | goal `missed` only reachable when validation is bypassed | superseded by the lead ruling: names give a warning, so `missed` is reachable |
| A1 | LOW | key text form | "C major" (evidence form) everywhere |

Coverage 8 FR + 4 SC, 15 tasks, 100%; constitution conflicts 0; critical 0.
