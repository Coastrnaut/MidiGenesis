# Tasks: MG-442 Arrangement templates

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/template-adapt.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 Write docs/round3/research/mg-442-arrangement-templates.md (S620 new; S322, S481 also inform), register S620 in docs/research/sources.json and docs/research/source-register.md, add the inventory row to docs/round3/research/research-review.md; run `python -I scripts/research_check.py`
- [X] T002 Register CTest `core.arrangement_templates` (`arrangement_templates_check: OK`) in tests/arrangement.cmake and the Qt test `test_arrangement_template_panel` in tests/gui

## Phase 2: Foundational

- [X] T003 Declare include/midigenesis/arrange/templates.h and include/midigenesis/arrange/template_alternative.h per contracts/template-adapt.md; add stub src/arrange/templates.cpp and src/arrange/template_alternative.cpp to the mg_core arrange sources
- [X] T004 Write tests/core_standalone/arrangement_templates_check.cpp: (FR-001/002/003) summaries equal the catalog in order, filter oracle (case-insensitive id/name/alias/family, family restriction), detail lists sections; (FR-004/005/005a/006) hand-built 4/4 song intro/verse/chorus/outro with notes, controls, chords, a key change and tick-0 program changes adapted to a 6-section template: per-item expected ticks, repeat/cut counts, energy fallback mapping, whole-song source for a song without sections, role silencing on/off, key continuity, unique ids with first placement keeping the id, song byte-identical; every catalog template x fixtures validates (`validateEnvelope` via `envelopeFromScore`) with exact sections and total bars; (FR-009) `template.meter_varies`, `template.unknown`, `template.locked` for locked track/note/chord/section with the list, `template.stale_preview`; (FR-008) in-memory workspace: main head token and envelope hash unchanged, new alternative branch "template/<id>-<seq>" whose head is one user manual_edit revision whose score equals the adaptation, second creation gets "-2", read-only store refused with no new branch, stale token refused; (FR-010) existing path and open-song path refused with no write, new file loads equal to the adaptation; 100,000-note song x longest template time printed (measurement only)
- [X] T005 [P] Write tests/gui/test_arrangement_template_panel.cpp: list count equals the catalog, filter and family combo narrow the list, detail and preview text, Create alternative in legacy mode with a given path writes the file and leaves the document (revision token, canUndo, comp) unchanged, existing path refused, attached mode creates a branch and keeps the document token, accessible names on every control, keyboard focus reaches every control
- [X] T006 Build and record the failing run in .autonomy/evidence/MG-442/red-phase.log

## Phase 3: User Story 1 - browse (P1)

- [X] T007 [US1] Implement templateSummaries, filterTemplates, templateFamilies, templateDetailText in src/arrange/templates.cpp

## Phase 4: User Story 2 - preview the adaptation (P1)

- [X] T008 [US2] Implement adaptToTemplate (ownership "first source section whose bars contain it", matching, placement with clipping, roles, key continuity, ids, tempo/meter from bar 0, notices, lock list) and TemplateAdaptation::text in src/arrange/templates.cpp

## Phase 5: User Story 3 - draft alternative without overwrite (P1)

- [X] T009 [US3] Implement checkAdaptationStorable, saveTemplateAlternative (all refusals before createBranch; Alternative branch by Actor::user; commit kind manual_edit) and writeTemplateAlternativeFile (refuse existing / open-song path) in src/arrange/template_alternative.cpp
- [X] T010 [US3] Implement the undocked ArrangementTemplatePanel in src/gui/arrangement_template_panel.{h,cpp} (object names per contract; legacy path dialog; attached mode uses StudioDocument::workspaceService() and bridge head; re-preview on StudioDocument::changed so a stale refusal is followed by a fresh preview) and add it to src/gui/CMakeLists.txt
- [X] T011 [US3] Add capability-map rows for every panel control to docs/round3/ux/capability-map.md and run the UX capability check

## Phase 6: Polish

- [X] T012 Release build -j 16; ctest -R "core.arrangement_templates|test_arrangement_template_panel|core.section_edit|test_arrangement_templates|test_mcp_arrangement" -j 16; core-only build + targeted ctest; save logs to .autonomy/evidence/MG-442/

## Dependencies

Setup -> Foundational -> US1 -> US2 -> US3 -> Polish. T005 parallel with T004.

## Implementation Strategy

MVP = US1 + US2 (browse and preview are useful alone); US3 delivers the acceptance gate. Optional real validation
(owner walkthrough of the panel) is separate and not claimed.
