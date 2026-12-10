# Analyze report: MG-1110 (run through /speckit-analyze, 2026-12-09)

Artifacts: spec.md (FR-001..017 with FR-007a, SC-001..006, 5 stories), plan.md, tasks.md (T001-T027), research.md,
data-model.md, contracts/cli.md, constitution 2.3.0.

## Findings

| ID | Category | Severity | Location | Summary | Disposition |
|---|---|---|---|---|---|
| I1 | Inconsistency | MEDIUM | spec US3 scenario 1, SC-003; tasks T024 | "byte-identical fingerprint files" cannot hold for `map.tsv`, whose `source_file_sha256` column differs by input form; T024 said "except the manifest" | Fixed: spec and T024 now require identical `m2a.txt` and equal keyed item hashes; the source-file column differs by design |
| U1 | Underspecification | LOW | spec FR-010 | `brief_sha256_before` is defined only in data-model (sha256 of the item's canonical compact JSON) | Accepted: data-model is the definition; FR-010 names the field |
| D1 | Dependency | LOW | plan Structure Decision | MG-1110 is not in allocation-draft S9's write order; it writes three registration lines in tools/evidence before MG-1042 | Accepted with a divergence note (plan, T027); the lines are appended blocks, merge-trivial |
| D2 | Dependency | MEDIUM | spec Clarifications Q1, FR-015 | OA-3, OA-4, OA-6 texts are not published; pass needs them | Accepted: parked rows `text_pending_research`; reported to the lead/PM as an open question; values never derived |
| C1 | Consistency | LOW | spec US1 scenario 2 vs FB-076 at 88ef63c85 | OA-7 masked values differ between the two research texts | Accepted: both reproduced (rules-rev-b and rules-88ef fixtures, T007/T012); rev b operative per RULES 8 |

No CRITICAL or HIGH finding. No constitution conflict (I offline/Qt-free kept; V every FR has a test task; VI the
report states the screen is not a proof; VII no text and no key in outputs).

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T001, T002, T011, T020, T023 |
| FR-002 | T004, T007, T018 |
| FR-003 | T009 |
| FR-004 | T010, T012 |
| FR-005 | T014 |
| FR-006 | T015 |
| FR-007, FR-007a | T016, T017, T020 |
| FR-008 | T016 |
| FR-009 | T020, T021 |
| FR-010 | T020, T021 |
| FR-011 | T005, T019 |
| FR-012 | T022, T023, T024 |
| FR-013 | T023, T024 |
| FR-014 | T027 |
| FR-015 | T008, T013 |
| FR-016 | T007, T012 |
| FR-017 | T006, T009 |
| SC-001..006 | T012, T017, T024, T019, T007, T021 |

Metrics: 18 requirements (17 FR + FR-007a), 27 tasks, coverage 100%, ambiguity 0, duplication 0, critical 0.

## Next action

Proceed to /speckit-implement.
