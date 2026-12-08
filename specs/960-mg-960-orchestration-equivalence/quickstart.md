# Quickstart: MG-960

1. Read the section: docs/lab/engineering/rounds/round7/equivalence/orchestration.md (status line, rows O1..O9).
2. Run the check after configuring any build tree (through the build token):
   `ctest --preset windows-msvc-release -R "^governance\.r7_equivalence_report$"`
   Expected: `r7_equivalence_report: OK (9 rows, 5 planted)`.
3. Planted copies: each file in tests/governance/r7/equivalence_report/planted/ prints at least one `FAIL ` line when
   checked alone; the CTest fails if any copy passes.
4. Research at merge: compare the 5.3 table with the delivering specs, run `git merge-base --is-ancestor` on each
   declaring and merge commit pair, and commit the proposed path-map rows in docs/lab/round6/experiments-path-map.md.
