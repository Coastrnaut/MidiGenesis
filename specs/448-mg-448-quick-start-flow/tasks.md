# Tasks: MG-448 Quick-start flow

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/quickstart.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 Write docs/round3/research/mg-448-quick-start-flow.md (S801 new; S607, S674, S368 reused), register S801 in docs/research/sources.json and docs/research/source-register.md, add the row to docs/round3/research/research-review.md; run `python -I scripts/research_check.py`
- [X] T002 Register CTest `core.composer_quickstart` (`composer_quickstart_check: OK`) in tests/composer.cmake and mark `test_quick_start_wizard` RUN_SERIAL there

## Phase 2: Foundational

- [X] T003 Declare include/midigenesis/composer/quickstart.h per contracts/quickstart.md (QuickStartDraft: "title (<= 128 bytes, no control characters)", brief, provider reference (default offline), "parent (<= 1024 bytes)", plan_now default true; kQuickStartSchema "mg.composer.quickstart/1"; kProviderChoiceSchema "mg.composer.provider/1"; kProviderDraftKey "composer.provider"; folder cap 80 characters; path cap 240 bytes); stub src/composer/quickstart.cpp
- [X] T004 Write tests/core_standalone/composer_quickstart_check.cpp: draft round trip and refusals (schema, unknown key, secret-looking provider field, long title); proposeFolderName table (`a<b>c:d"e/f\g|h?i*j`, control characters, CON/con.txt/NUL/COM1/LPT9, trailing ". " trimmed, empty -> "Untitled song", 200-char title capped at 80, Unicode title kept); checkLocation table (relative "songs", drive-relative "C:songs", "C:\" ok, UNC warning, OneDrive/"OneDrive - Org"/Dropbox/Google Drive/iCloudDrive/Box warnings, total over 240 bytes refused, reserved component refused, occupied non-empty folder refused, existing workspace refused, existing empty folder accepted); providerOptions equals the registry with offline first and default; resolveProvider missing -> composer.provider.missing with describeMissingProfile text; provider choice round trip; QuickStartFlow table (Next refused on empty brief, invalid brief, missing provider, bad location; Back; canCreate only on Review; cancel from each step); storeNewSongDrafts on MemoryWorkspaceStore writes ONE checkpoint whose bundle holds `composer.brief` == canonical brief and `composer.provider` == provider choice text; failing saver -> composer.quickstart.save and a generation counter stays 0
- [X] T005 [P] Write tests/gui/test_quick_start_wizard.cpp (offscreen; QSettings INI in a QTemporaryDir; parent folder in another QTemporaryDir): accessible-name scan per page; defaults (offline option selected and first, plan-now checked); for each of the 4 steps type values, Cancel: no folder created and a new wizard shows the same values; Create song with defaults: in the planRequested slot the folder, `workspace.sqlite`, `composer.brief` and `composer.provider` exist and ticket.hash == sha256(stored brief); transport counters unchanged; kept draft cleared after success; occupied non-empty folder refused with its existing file unchanged and nothing requested; with a host that sets the brief panel busy before planning, the song is created, no plan is requested and reopening the workspace shows the brief
- [X] T006 Build and record the failing run in .autonomy/evidence/MG-448/red-phase.log

## Phase 3: User Story 1 - new song, offline default (P1)

- [X] T007 [US1] Implement draft text form, providerOptions, resolveProvider, provider choice text, storeNewSongDrafts in src/composer/quickstart.cpp
- [X] T008 [US1] Implement src/gui/quick_start_wizard.{h,cpp}: QDialog with QStackedWidget pages (title + BriefPanel without Plan button; provider list; location line edit + Browse + folder name + warnings; review summary + plan-now check box), Back/Next/Create song/Cancel; Create song order: filesystem facts -> checkLocation -> mkpath -> StudioDocument::attachWorkspace -> setDraftDirty(brief) + saveDraft(provider, stage) -> clear kept draft -> songCreated -> saveForDispatch ticket -> planRequested
- [X] T009 [US1] Add BriefPanel::setPlanActionVisible(bool) in src/gui/brief_panel.{h,cpp}

## Phase 4: User Story 2 - cancel preserves draft (P1)

- [X] T010 [US2] Implement QuickStartFlow (steps, cancel, created) in src/composer/quickstart.cpp; wizard writes the kept draft to QSettings `quickstart/draft` on Next, Cancel and close, reads it on open (malformed -> notice, empty start)

## Phase 5: User Story 3 - provider and location choices (P2)

- [X] T011 [US3] Implement proposeFolderName and checkLocation in src/composer/quickstart.cpp; wizard fills LocationFacts from QFileInfo/QDir (exists, non-empty, contains workspace.sqlite) and shows warnings and problems

## Phase 6: Polish

- [X] T012 Release build, targeted ctest (core.composer_*, test_brief_panel, test_quick_start_wizard, governance.architecture, docs., research., ux.), core-only build and ctest; logs in .autonomy/evidence/MG-448/; regenerate the UX inventory and capability rows if ux tests require it
- [X] T013 Write .autonomy/evidence/MG-448/README.md

## Dependencies

T001-T002 -> T003 -> T004/T005 -> T006 -> US1 (T007-T009) -> US2 (T010) -> US3 (T011) -> T012-T013.

## Optional real validation

None (no provider contact). An owner walkthrough of the wizard is optional and separate from automated evidence.

## Phase 7: Convergence

- [X] T014 Cover the kept-draft recovery edge cases in tests/gui/test_quick_start_wizard.cpp (malformed kept draft starts empty with a notice; a missing provider profile is reported and offline stays selected; every wizard control takes keyboard focus) per Spec Edge Cases and FR-003/FR-009 (partial)
