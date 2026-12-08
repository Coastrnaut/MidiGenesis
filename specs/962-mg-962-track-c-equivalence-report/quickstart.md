# Quickstart: MG-962

1. Read docs/lab/engineering/rounds/round7/equivalence-report.md: status, path-map commit, 42 entry rows.
2. Run (through the build token): `ctest --preset windows-msvc-release -R "^governance\.r7_equivalence_report$"`;
   expect `r7_equivalence_report: OK (9 rows, 42 entries, 8 planted)`.
3. Research: compare rows with logs, commit the proposed path-map rows, write deviation-log rows for `deviation`
   entries; engineering then writes the path-map commit id and sets `Report status: complete`.
