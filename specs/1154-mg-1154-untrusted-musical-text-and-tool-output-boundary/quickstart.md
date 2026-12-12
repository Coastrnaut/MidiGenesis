# Quickstart: validating MG-1154

1. `ctest --preset windows-msvc-release -R "^ai\.untrusted_text_boundary$"` passes; the log ends with the OK line of the
   [contract](contracts/free-text-list.md) and every BoundaryRecord shows 0 counts.
2. Negative check: add a planted unlisted field to a fixture schema copy (the test's self-check case) and the test
   names it.
3. Regression: `ctest -R "toolsafety"` (MG-700, MG-692) still passes.
