# Tasks: MG-604 AI-first user guide

**Input**: Design documents from `specs/604-mg-604-ai-first-user-guide/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/guide-check.md, quickstart.md

**Tests**: Required (red-phase log before the rewrite).

## Phase 1: Setup

- [X] T001 Merge main into the worktree (never reset) and create .autonomy/evidence/MG-604/ with the revision; list the native captures under .autonomy/evidence/MG-302/ that still match the AI-first steps

## Phase 2: Foundational (tests first, red)

- [X] T002 Add negative cases to tests/scripts/test_round3_guides_check.py: missing step, step out of order, duplicated step, step without its keyword (FLOW); retired catalogue menu and listed obsolete path (OBSOLETE); a clean MG-604 guide passes
- [X] T003 Add the `MG-604` GUIDES entry (docs/guides/quickstart.md; menus, keys, tests, trace, shots, links, flow, obsolete) and the `check_flow` and `check_obsolete` methods in scripts/round3_guides_check.py; register `docs.round4_guide_mg604` in tests/CMakeLists.txt
- [X] T004 Run the MG-604 check on the current (Round 3) quickstart and the self-test; save the failing output to .autonomy/evidence/MG-604/red-phase.log

## Phase 3: User Story 1 + 2 - the AI-first quickstart with the offline path (P1)

- [X] T005 [US1] Rewrite docs/guides/quickstart.md: intro (AI first, nothing connects before you agree, offline equally available, optional guided tour), eleven `### Step N:` sections with commands from the keyboard map and cited tests, an offline section, next steps
- [X] T006 [US2] Write the offline and fallback section with the announced fallback and tests cited in docs/guides/quickstart.md

## Phase 4: User Story 3 - no obsolete names, no fake pictures (P1)

- [X] T007 [US3] Use only native captures that still match (Compose page, Edit page, guided export) and "Screenshot pending (MG-609)" elsewhere in docs/guides/quickstart.md

## Phase 5: User Story 4 - update rather than duplicate (P2)

- [X] T008 [US4] Add a "Start here" pointer to the quickstart flow at the top of docs/guides/ai-composer.md and fix any obsolete first-run path there

## Phase 6: Polish

- [X] T009 Run MG-604 and MG-573 checks, the self-test, `ctest -R "^(docs|governance)\."` (Release, after configure); save green logs
- [X] T010 Commit the scoped feature

## Dependencies

T001 → T002..T004 → T005..T007 → T008 → T009 → T010.

## Phase 7: Convergence

- [X] T011 Make the MG-604 check in scripts/round3_guides_check.py require a "## Offline" section citing a registered test and the consent ("nothing connects" before you agree) and billing ("billed to your") wording, with FLOW/CONSENT self-test cases in tests/scripts/test_round3_guides_check.py per US2 and FR-006 (partial)

## Follow-up: MG-611 role tool sets (2026-12-02)

- [X] T012 Document the MG-611 role tool use for users: docs/guides/quickstart.md step 7 (when tools are used, the draft check, proposals staged for approval, locks refused, about 2x cost, the Role settings switch and the Composer session "Let the AI use musical tools" box, link to docs/round4/role-toolsets.md; cites `test_composer_role_tools` and `core.role_tool_use`) and docs/guides/ai-composer.md ("Using the tools, step by step" plus five source-fact rows); IA catalogue help and purpose of the Composer session and Role settings tabs name the tool switch and its cost, docs/round4/ux/ia-catalogue.md and docs/round4/panel-reference.md regenerated (the catalogue is embedded into mg_core at configure time, so the next build picks it up)
