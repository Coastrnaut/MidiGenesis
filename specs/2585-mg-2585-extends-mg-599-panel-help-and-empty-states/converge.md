# Outside converge: MG-2585

date 2026-12-24
commit fc642405e1
batch batch-00
outcome gaps (12)

Not built at fc642405e1: no `sectionHasContent`, `EmptyKind::NoSectionNotes`/`NoSession`, `PanelHelpView` or
`backlog.r8_312.*` test exists in the copy (src, include, tests) or in ctest-fc64-names.tsv. src/gui/panel_help.cpp still
has `dock:dockSectionEdit` as K::NoNotes (:279), `tab:dockComposer/session` as K::Never (:283) and
PanelHelpHeader::showHelp on QWhatsThis (:153). All tasks T001-T013 are open (`[ ]`) and already list the remaining
work, so no Convergence phase was added.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 empty section vs empty song | missing (panel_help.cpp:279 still NoNotes) | none (backlog.r8_312.ac01_empty_section_vs_song not registered) | "Section <name> has no notes yet; other sections do.": absent | yes (missing) |
| FR-002 help view with 5 fields | missing (QWhatsThis at panel_help.cpp:153) | none | "Help: <name>", "not listed": absent | yes (missing) |
| FR-003 Escape returns focus | missing | none | none | yes (missing) |
| FR-004 Session tab guidance | missing (panel_help.cpp:283 still Never) | none | guidance text: absent | yes (missing) |
| FR-005 Jobs "Never" + zero-jobs test | rule exists (panel_help.cpp:263 `dock:dockJobs` K::Never, kStatus); the required test is missing | none (backlog.r8_312.ac02_jobs_never_rendered not registered); test_panel_help; tier_gate; Passed covers MG-599 only | none | yes (test missing) |
| FR-006 rendered empty Library test | existing state text "No songs are stored on this computer yet." (panel_help.cpp:403); the required rendered test is missing | none (backlog.r8_312.ac03_empty_library_rendered not registered) | reason text exists; not checked by this feature | yes (test missing) |
| FR-007 existing states unchanged | n/a (nothing changed) | test_panel_help; tier_gate; Passed | none | no |
| FR-008 planted cases fail | missing | none | none | yes (missing) |
| FR-009 no menu or shortcut added | n/a (nothing added) | none needed | none | no |
| SC-001 three-section fixture | missing | none | none | yes (missing) |
| SC-002 5 fields, Escape 100% | missing | none | none | yes (missing) |
| SC-003 Session guidance 0 of 3 | missing | none | none | yes (missing) |
| SC-004 empty Library 0 rows; Jobs none | missing (test) | none | none | yes (missing) |
| SC-005 each planted case fails | missing | none | none | yes (missing) |

## Gaps

- The whole feature is unbuilt on the gated commit: T001-T013 open. Run /speckit-implement on the existing tasks
  (splits 2585a/2585b as tasks.md names them), register the backlog.r8_312.* tests (tier_gate) and re-converge.
