# Specification Analysis Report: MG-1114 (speckit-analyze, 2026-12-10, read-only over spec/plan/tasks)

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| G1 | Governance | HIGH | spec Test map row "SC-001 part 2"; plan step 4; tasks T006 | CLAUDE.md's documentation Python exception allows only Sphinx configuration and small read-only adapters for the ledger JSON, JUnit and manifest artifacts and the test-to-requirement mapping file, and says "no other Python is added under it". A fold-provenance adapter that reads git objects is not on that list. | Reversible lead default for implement: write the provenance comparison in C++ as `mg_repo_check readme-fold --provenance <volume>` and call it only from the docs CI job (never a CTest test, build or gate step), so no new Python is added; if the owner prefers a Python adapter it needs an amendment. No FR/SC id changes (wording note). |
| U1 | Underspecification | LOW | tasks T002 | The 66 names on the base vs 48 at count record 1 are reconciled only when the rule is applied at implement. | Accept; the rule is fixed (Clarifications). |
| D1 | Dependency | MEDIUM | spec FR-009 | Start needs Wave 0 of the documentation environment as well as the experiments ending; Wave 0 timing is the owner's. | Report to the lead; nothing to change. |

**Coverage Summary**

| Requirement | Has task? | Task IDs |
|---|---|---|
| FR-001 | yes | T002, T004 |
| FR-002 | yes | T004, T006 |
| FR-003 | yes | T005 |
| FR-004 | yes | T003, T007, T008 |
| FR-005 | yes | T009, T010 |
| FR-006 | yes | T002 |
| FR-007 | yes | T007, T011 |
| FR-008 | yes | T003, T006, T010 |
| FR-009 | yes | T001 |
| SC-001..SC-004 | yes | T003, T006, T008, T010, T007 |

**Constitution alignment**: no constitution conflict; G1 is a CLAUDE.md rule finding, resolved by the C++ default above.
**Unmapped tasks**: none.

**Metrics**: 9 FR + 4 SC; 11 tasks; coverage 100%; ambiguities 0; duplications 0; critical 0; high 1 (G1, default recorded).

**Next actions**: apply G1's default at implement (T006 becomes the C++ `--provenance` mode called by the docs CI job).
