# Converge: MG-4428

The code compared with spec, plan and tasks on 2026-12-23. Nothing is built yet: every test below is written and syntax checked, and **not run**.
No requirement is left without code. No task was added.

`flow` = src/orchestration/candidates/candidate_flow.cpp, `marks` = src/pianoroll/authorship.cpp, `core` =
tests/core_standalone/mg4428_edited_candidate_check.cpp (`backlog.mg_4428.core_*`), `gui` = tests/gui/test_mg4428_edited_candidate_marks.cpp
(`backlog.mg_4428.ac0*`).

| Point | Code | Test |
|---|---|---|
| FR-001 | `flow` `CandidateFlow::keepEdit`; `marks` `changedNotes` | `core` edits (one edit, two in a row), stored (record read back) |
| FR-002 | the same `keepEdit`, called by src/gui/candidate_edit_window.cpp and src/cli_ws/ws_cli.cpp | `gui` windowEditHasTwoAuthors, fileEditHasTwoAuthors |
| FR-003 | `flow` `flowCandidateToJson` writes `editedBy` only when set | `core` stored (offline engine's child) |
| FR-004 | `flow` `candidateModel`, `CandidateFlow::apply` | `core` edits; `gui` exportAndHistoryNameModel |
| FR-005 | `marks` `step`, `AuthorshipTracker::update`; `flow` `approvalAuthorLookup` | `core` rule, edits; `gui` windowEditHasTwoAuthors |
| FR-006 | `flow` `approvalAuthorLookup` (profile without a record) | `core` stored (damaged and never kept) |
| FR-007 | `flow` `CandidateFlow::reload`, `editOf` | `core` edits (undo, redo, restore, opening, both discards); `gui` windowEditHasTwoAuthors |
| FR-008 | provider of the version, read by src/workspace/ai_provenance.cpp (unchanged) | `core` edits; `gui` exportAndHistoryNameModel |
| FR-009 | optional field, no writing while reading | `core` stored (child without the field; event count); the tests of MG-4146 |
| FR-010 | src/workspace/service.cpp unchanged | the version record tests of today |
| FR-011 | `flow` `flowCandidateFromJson` | `core` stored (12 malformed forms, a damaged child) |
| FR-012 | `CandidateEdit` holds a label and note numbers | `core` stored |
| FR-013 | docs/guides/professional.md, docs/cli/README.md | guide tests |
| AC-1 | as FR-001, FR-005 | `backlog.mg_4428.ac01_window_two_authors` |
| AC-2 | as FR-002 | `backlog.mg_4428.ac02_file_two_authors`, `backlog.mg_4428.core_edits` |
| AC-3 | as FR-004, FR-008 | `backlog.mg_4428.ac03_export_and_history_name_model` |
| AC-4 | as FR-003, FR-009 | `backlog.mg_4428.ac04_offline_variant_persons`, `backlog.mg_4428.core_stored` |
| AC-5 | as FR-006, FR-007 | `backlog.mg_4428.core_stored`, `backlog.mg_4428.core_edits` |
| SC-001, SC-002 | as AC-1, AC-2, FR-007 | the same tests |
| SC-003 | as AC-3, AC-4 | the same tests |
| SC-004 | as FR-003, FR-009 | `backlog.mg_4428.core_stored`, MG-4146's `ac05` |
| SC-005 | ten planted faults, patches outside the repository | open until the build |
