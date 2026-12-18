# Quickstart: MG-3535 validation

1. Register checks (Release build tree, through the test token):
   `ctest --preset agent-ninja-release -R "^governance\.(research_register|source_register_duplicates|source_register_negative)$"`
   Expected: all pass; research-register prints `OK: 652 sources, 165/165 features covered`.
2. AC-2 comparison (scratch, `python -I`, outside the repository): load sources.jsonl at the parent revision and at
   HEAD; every record other than the six is equal field by field, and for each of the six only its corrected field
   differs. Compare source-register.md line by line: only the six field lines differ. feature-map.jsonl and
   header.json are unchanged.
3. Read the six records: each corrected field ends with "Corrected by MG-3535 (2026-12-18): ...".

## Result

(filled in after implement)
