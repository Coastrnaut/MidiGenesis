# Tasks: Statistics-only content scope for remote role tools (MG-1227)

**Input**: specs/1227-mg-1227-statistics-only-content-scope-for-remote-role-tools/ (spec, plan, research, data-model, contracts)
**Tests**: requested by the ledger acceptance (AC-1..AC-4); one Qt-free check program `ai.content_scope`.

## Phase 1: Setup

- [X] T001 Create tests/ai/scope/scope.cmake registering `ai.content_scope` (program content_scope_check, links mg_mcp mg_studio_cli mg_core) and include it from tests/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Add `enum class ContentScope { LiteralNotes, StatisticsOnly }`, `contentScopeName` (`literal_notes|statistics_only`), `contentScopeFromName` (also `literal-notes|statistics-only`), the withheld-tool lists `kNoteEventTools` (`song.notes`, `song.plan`, `song.motifs`) and `kFullScoreTools` (`song.propose`), and `entryUnderScope(entry, scope)` to include/midigenesis/orchestration/role_tools.h and src/orchestration/roles/role_tools.cpp

## Phase 3: User Story 1 - Run a role task without sharing note events (P1)

**Independent test**: recording mock sees no `song.notes`; scripted `song.notes` call refused with `tool.unknown`.

- [X] T003 [US1] Add `ContentScope contentScope = ContentScope::LiteralNotes` to RoleToolPolicy in include/midigenesis/orchestration/role_tool_session.h and skip entries withheld by `entryUnderScope` in RoleToolSession::clientTools (src/orchestration/roles/role_tool_session.cpp)
- [X] T004 [US1] Add trailing `orch::ContentScope scope = orch::ContentScope::LiteralNotes` to mcp::buildRoleClientTools (include/midigenesis/mcp/role_tools.h, src/mcp/tools/role_tools.cpp) and skip the same entries
- [X] T005 [US1] Add `content_scope` param (enum `literal-notes|statistics-only`, default `literal-notes`; other values `studio.usage.content_scope`, exit 2, nothing sent) and result field `content_scope` to `studio role run` in src/mcp/studio/studio_roles.cpp
- [X] T006 [US1] Check program tests/ai/scope/content_scope_check.cpp: recording mock provider over both bindings (AC-1), scripted `song.notes` call (AC-2: `tool.unknown`, 0 handlers, no note event in any tool result), `song.read` without `include_score`; CLI `--content-scope` in tests/cli/studio/roles/roles_check.cpp mode role_run (result `content_scope`, `tools_offered` without the withheld tools, bad value exit 2)

## Phase 4: User Story 2 - See the scope before sending (P2)

- [X] T007 [US2] Add `bool statisticsOnlyRoleTools = false` to ai::PrivacySummaryInput (include/midigenesis/ai/privacy_summary.h) and the `content_scope` statement after `score_context` when set and the provider sends (src/ai/consent/privacy_summary.cpp)
- [X] T008 [US2] Summary golden in content_scope_check.cpp: statistics-only text contains the contract sentence; default text equals the text built without the field (AC-3)

## Phase 5: User Story 3 - Default behaviour unchanged (P1)

- [X] T009 [US3] In content_scope_check.cpp, the default policy and default buildRoleClientTools offer `song.notes` to every role that lists it and the offered names equal roleToolEntries order (AC-4)

## Phase 6: Polish

- [X] T011 [US1] Withhold `song.plan` and `song.motifs` as well; drop the "start from song_plan" guidance when it is not offered; update the privacy sentence, contract and catalogue text (review finding 1)
- [X] T012 [US1] Write the patched-plan check (AC-5) in content_scope_check.cpp: every offered song tool is called in both bindings for every role and all recorded requests are searched for note data (written, not run)
- [X] T014 [US1] Draft check and propose tool on the song without its notes; `song.propose`, version reasons and revision tokens withheld; the role's instructions say what is missing (FR-012..FR-014, second review)
- [X] T015 [US1] AC-5 probes in content_scope_check.cpp: theme, rhythm and transpose guesses, two songs that differ only in their notes, planted reason and hash, with literal-notes controls (written, not run)
- [X] T016 [US1] Rows for `ai.content_scope`, `ai.call_identity`, `ai.grammar_decoding` and `ai.album_bible_arm` in tests/test-audit.tsv and docs/lab/engineering/gates/core-step-dropped-tests.tsv
- [x] T022 [US1] Allowed-tool list instead of a withheld list, handles for themes and harmonies, no complete plan as a proposal: src/orchestration/{song_tools,roles/role_tools,roles/role_tool_session}.cpp, src/mcp/tools/role_tools.cpp (FR-021..FR-023)
- [x] T023 [US1] Checks in content_scope_check.cpp: an unclassified tool is reported and refused in both bindings, a plan is refused, handles work and real names never appear (written and compiled, not run)
- [x] T013 [US2] Offer the scope in the studio and set the privacy sentence from it, in these steps:
- [x] T017 [US2] Saved setting (`providers/privacy/contentScope`), consent kept apart per mode, and the sentence in the consent dialog: src/qt/{providersettings,consent,ai_account}.cpp, include/midigenesis/workspace/consent_store.h (FR-015..FR-017)
- [x] T018 [US2] Check boxes in the AI settings page and the Models panel, the sentence in the Connect Claude dialog, and the refusal of context actions: src/gui/{ai_settings_page,panels,connect_claude_dialog,ai_connection,mainwindow}.cpp (FR-016, FR-019)
- [x] T019 [US1] Composer session: mode passed to the tool policy, no plan quoted by the independent critic, notice of roles and tools, resume refused under the other mode: src/gui/composer_session.cpp, src/orchestration/independent_critic.cpp (FR-018)
- [x] T020 [US1] `studio critique s5a --content-scope`; `studio role run` reports `tools_withheld`: src/cli/studio/studio_critique_s5a.cpp, src/mcp/studio/studio_roles.cpp (FR-020)
- [x] T021 [US2] Tests for T017..T020 (written and compiled, not run): test_provider_settings, test_consent, test_consent_dialog (sentence before consent), test_connect_claude_dialog, test_ai_settings_page, test_composer_role_tools, test_composer_resume_run, test_ai_connection_e2e, critique_s5a_check, roles_check
- [ ] T010 Build agent-ninja-release; run `ai.content_scope` plus `core.role_tools`, `core.privacy_summary`, `core.role_tool_use`, `core.r6_studio_role_run`, `^(governance|docs)\.` (run deferred to the final test run)

## Dependencies

T001, T002 → T003..T005 → T006; T007 → T008; T009 after T003/T004; T010 last. US2 is independent of US1.

## Parallel opportunities

T005 [studio] and T007 [privacy] touch disjoint files and can proceed together after T002.

## Implementation strategy

MVP = US1 (T001..T006); then US2 and US3 checks; single build at the end of the group.
