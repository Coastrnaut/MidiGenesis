# Converge: MG-4932

2026-12-25, by the author, from the code (nothing built yet). An outside reader converges after the shared build.

| Item | Code | Test | Gap |
|------|------|------|-----|
| FR-001, SC-001, SC-002 | src/composer/brief.cpp readBrief with `over`; src/composer/quickstart.cpp readQuickStart; QuickStartWizard::loadKeptDraft | core.composer_quickstart; test_quick_start_wizard overLimitTextsComeBack | not run |
| FR-002 | loadKeptDraft: catalogue words through showRefusal, code in the detail | overLimitTextsComeBack; test_recovery_messages wizardKeptDraft | not run |
| FR-003 | limits unchanged; Next validates as before | overLimitTextsComeBack | not run |
| FR-004, SC-003 | keepDraft with keptUnread_ and openedText_ | unreadDraftStays | not run |
| FR-005, SC-004 | no writer changed; parseQuickStart is readQuickStart(text, nullptr) | core.composer_quickstart | not run |
| FR-006 | parseBrief is readBrief(text, nullptr); every other caller still uses it | core.composer_brief, core.composer_quickstart | not run |
| FR-007 | only QSettings::setValue in keepDraft | by reading | none |

Product caller: the wizard's constructor calls loadKeptDraft (src/gui/studio_shell.cpp opens the wizard). No code is used by tests only.
Findings: 0 missing, 0 partial, 0 contradicting, 0 unrequested by reading. Tasks stay open until a named log shows them.
