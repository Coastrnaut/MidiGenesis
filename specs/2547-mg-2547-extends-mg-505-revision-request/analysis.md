# Analysis: MG-2547 (speckit-analyze, 2026-12-22)

0 CRITICAL, 0 HIGH, 1 MEDIUM, 1 LOW. Coverage 100% (FR-001..FR-006 incl. FR-002a: T001-T007; SC-002 by the regression
regex). Constitution: labels only (validateProviderRef unchanged), single service, stored projects untouched. PASS.

| ID | Severity | Finding | Remediation (applied) |
|----|----------|---------|-----------------------|
| C1 | MEDIUM | the content check cross-reads the stored commit record incl. provider; a merge with a label was never checked | T004 also runs verifyGraph(true) and expects no findings |
| U1 | LOW | the link from MG-505 to the test candidate was implicit | spec Assumptions: the test stands in a MG-505-shaped candidate |
