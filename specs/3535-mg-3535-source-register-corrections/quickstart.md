# Quickstart: MG-3535 validation

1. Register checks (the CTest registrations were retired by phase 2 D3, so run the program from the Release build
   tree, copied out first): `mg_repo_check research-register --root .` prints `OK: 652 sources, 165/165 features
   covered`; `mg_repo_check source-register --root .` prints `source register: 0 errors, 10 warnings` (the 10 warnings
   are similar-title warnings present before the change); `mg_repo_check source-register --self-test` passes; and
   `ctest -R "^research\.review_gate(_negative)?$"` passes.
2. AC-2 comparison (scratch, `python -I`, outside the repository): load sources.jsonl at the parent revision and at
   HEAD; every record other than the six is equal field by field, and for each of the six only its corrected field
   differs. Compare source-register.md line by line: only the six field lines differ. feature-map.jsonl and
   header.json are unchanged.
3. Read the six records: each corrected field ends with "Corrected by MG-3535 (2026-12-18): ...".

## Result

Run 2026-12-18 on feat/mg-3532-3535 against parent 53df0f6c1:

- AC-2 comparison (scratch `python -I`): 652 records, same ids; the only differing fields are S170 decision, S171
  decision, S172 decision, S431 limitations, S453 test and S971 test. source-register.md: 6 changed lines, each the
  matching field line of those records. feature-map.jsonl and header.json unchanged.
- `mg_repo_check research-register`: `OK: 652 sources, 165/165 features covered (140 by source, 25 by rationale)`.
- `mg_repo_check source-register`: `source register: 0 errors, 10 warnings` (the same 10 similar-title warnings as
  before); `--self-test`: `OK (102 cases)`.
- ctest research.review_gate and research.review_gate_negative: 2/2 passed (build/t3535.log).
