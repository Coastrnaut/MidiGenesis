# Quickstart: validating MG-1162

1. `ctest --preset windows-msvc-release -R "^evidence\.reproduce_labels$"` passes: every planted leg gives the expected
   record (see [contract](contracts/reproduce-label.md)), the forced same-commit claim on the patched leg is refused,
   the tolerance leg is never `exact`, the failed-entry leg is `failed`.
2. `ctest -R "^evidence\.r7_reproduce(_tracks)?$"` still passes (MG-954 unchanged).
3. Research check: field names in a written record match RP-222's receipt fields (FR-008, FR-011..FR-015).
