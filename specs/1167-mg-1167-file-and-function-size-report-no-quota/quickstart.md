# Quickstart: validating MG-1167

1. `ctest --preset windows-msvc-release -R "^governance\.size_report"` passes.
2. The fixture report lists the planted function with length 81 and the hand-computed totals.
3. Run the report twice on the same tree with the same `--commit`: the files are byte-identical.
4. The report contains none of the words limit, threshold, "too long", exceeds.
