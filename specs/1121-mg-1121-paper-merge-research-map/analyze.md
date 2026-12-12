# Specification Analysis Report: MG-1121

Read-only cross-check of spec.md, plan.md and tasks.md (2026-12-10).

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| S1 | Size | MEDIUM | tasks T001-T011 | Two new checks plus an open-ended number of landing waves; waves depend on research's schedule, so the feature cannot be timed to the 3 h rule (cycle-time rule 7). | Split at implement if needed: the two checks as one id; wave landings recorded under this id. |
| U1 | Underspecification | MEDIUM | plan step 2 | The locator parse rule ("between `] ` and the first `: ` after a page or section reference") is set against the base file only; a locator that itself contains `: ` may parse differently. | T004 must show all base E-lines parse to the fixture; the parser's rule is frozen with the fixture, so a mismatch shows as a census change, never a silent pass. |
| D1 | Dependency | LOW | FR-005, T007 | Deletions of hash-pinned working files need MG-1123's verifier, but MG-1123 itself depends on MG-1121. | Not a cycle: waves without pinned deletions land first; pinned deletions wait for MG-1123's verifier (its step 6 runs before its first fold). |
| C1 | Consistency | LOW | Context ("392 evidence lines") | The count is from this branch's base and will differ on the merge base. | The fixture, not the spec number, is authoritative; T001 records the base count. |

**Coverage Summary**

| Requirement | Has Task? | Task IDs |
|-------------|-----------|----------|
| FR-001 | Yes | T007, T008, T010 |
| FR-002 | Yes | T001, T003, T004 |
| FR-003 | Yes | T001, T005, T010 |
| FR-004 | Yes | T005, T006 |
| FR-005 | Yes | T007 |
| FR-006 | Yes | T008 |
| FR-007 | Yes | T009 |
| FR-008 | Yes | T002, T008 |
| FR-009 | Yes | T002-T010 |
| FR-010 | Yes | T002, T006, T010 |

**Constitution alignment**: no conflicts; research ownership of `docs/lab/paper` respected (engineering authors no paper text).

**Unmapped tasks**: none (T011 is the record and targeted-test step).

**Metrics**: 10 FR, 5 SC, 11 tasks, coverage 100%, ambiguity 1, duplication 0, critical 0.

**Next actions**: no critical issues; S1 for the lead at allocation.
