# Tasks: Optional grammar-constrained MGL decoding for the local model (MG-1254)

**Input**: spec.md, plan.md, data-model.md, contracts/grammar-decoding.md | Tests requested by the ledger acceptance.

## Phase 1: Setup

- [X] T001 Register CTest `ai.grammar_decoding` in tests/ai/grammar/grammar.cmake and include it from tests/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Add optional `grammar` (`id`, `format`, `text`, `sha256`; absent by default) to StructuredRequest and `grammarConstrained = false` to ProviderCapabilities in include/midigenesis/ai/provider.h
- [X] T003 Add `grammar_sha256` to requestHash only when a grammar is attached in src/ai/consent/audit.cpp (FR-006)
- [X] T004 Declare GrammarOption, GrammarDecodingRecord (`constrained` in {on, off, unsupported}; grammar id/sha only when on; announcement only when unsupported), mglDecodingGrammar(), applyGrammarOption(), grammarRecordToJson() in include/midigenesis/ai/grammar_decoding.h

## Phase 3: User Story 1 - constrain a local run (P1)

- [X] T005 [US1] Implement mglDecodingGrammar (cached MG-724 EBNF, id `midigenesis.mgl.grammar.v1`, format `iso-14977-ebnf`, sha256) and the `on` path of applyGrammarOption in src/ai/provider/grammar_decoding.cpp
- [X] T006 [US1] Check AC-1 in tests/ai/grammar/grammar_decoding_check.cpp: mock backend with support records the request; grammar text equals mglGrammarEbnf(); record on with id and hash; digest differs from the unconstrained digest

## Phase 4: User Story 2 - off by default (P1)

- [X] T007 [US2] Implement the `off` path (request untouched) in src/ai/provider/grammar_decoding.cpp
- [X] T008 [US2] Check AC-2 in tests/ai/grammar/grammar_decoding_check.cpp: default option leaves the request digest and JSON form equal to the untouched copy for supporting and non-supporting backends; shipped capability factories advertise no support

## Phase 5: User Story 3 - unsupported is announced (P2)

- [X] T009 [US3] Implement the `unsupported` path with the fixed announcement in src/ai/provider/grammar_decoding.cpp
- [X] T010 [US3] Check AC-3 in tests/ai/grammar/grammar_decoding_check.cpp: mock without support, Claude and offline capabilities get no grammar, record unsupported with announcement, the same mock received the send (0 switches); an existing grammar is left untouched; record JSON never holds the grammar text

## Phase 6: Polish

- [x] T012 Connect the option to the studio's local plan route, in these steps:
- [x] T013 [US1] Generate the GBNF text from the production table (src/mgl/grammar_gbnf.cpp) and pick the format by the backend's capability; a provider refuses a format it does not take (FR-011, FR-012)
- [x] T014 [US1] Two saved local settings and the request field `grammar`: src/qt/{providersettings,llm,ai_account,local_detect}.cpp, src/gui/{ai_settings_page,panels}.cpp (FR-007, FR-009)
- [x] T015 [US3] The plan route attaches the grammar to the plan and repair request and records it, or refuses: src/orchestration/llm_song_plan.cpp, src/gui/{ai_song_flow,ai_connection}.cpp (FR-010, FR-013)
- [x] T016 Tests for T013..T015 (written and compiled, not run): ai.grammar_decoding AC-4 and AC-5, test_provider_settings, test_local_compatible, test_ai_settings_page, test_ai_song_flow
- [x] T011 (gate 32, run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: ai.grammar_decoding no. 4532, test_s5a_request_body no. 1563, core.prompt_kit_plan no. 6041, test_api_thinking_roundtrip no. 1473 Passed; the governance and docs tests ran as far as the gate has them, the rest runs only in CI; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 1, kept as reads-g34d-block1.md, sha256 e95547ca30, read at cd0451833d) Build Release through the build token and run `ai.grammar_decoding` plus the unchanged request body/digest tests (`request_body`, `prompt_kit_plan`, `api_thinking_roundtrip`) and `^(governance|docs)\.` (run deferred to the final test run)

## Dependencies

T001-T004 before stories; US1, US2, US3 share grammar_decoding.cpp and the test file, so run in order. MVP: US1 + US2.

## Phase 7: Convergence

- [X] T017 (gate 29 on 25f1369be9, .autonomy/evidence/MG-1807/20261230T185651Z/test-product.log: test_provider_settings no. 1543 and test_ai_settings_page no. 1758 Passed) Restrict the stated grammar capability to a loopback server: capabilitiesFor (src/qt/providersettings.cpp:296) and OpenAiCompatibleProvider::capabilities (src/qt/llm.cpp:642) advertise grammarConstrained for any LocalCompatible endpoint, with a test for a non-loopback endpoint per FR-007 (partial). Written 2026-12-30, tests in test_provider_settings and test_ai_settings_page; open until a gate has run them
- [x] T018 Give applyGrammarOption's `off`/`unsupported` record and kGrammarUnsupportedAnnouncement a product caller, or narrow FR-005/SC-003 by amendment to the studio's on-or-refuse route (the only non-test caller writes the record only when a grammar is attached, src/orchestration/llm_song_plan.cpp:895) per FR-005, SC-003 (partial). Spec narrowed 2026-12-30 (FR-004, FR-005, SC-003) (independent reader: "This closes T018", C:/GIT/MidiGenesis-tmp/closeout/reads-g22-d.md part 1, sha256 2033239298, read at bc3ea93492; the mend he asked for in the introduction and the user stories is in; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt)
- [X] T019 (gate 29 on 25f1369be9, .autonomy/evidence/MG-1807/20261230T185651Z/test-product.log: test_ai_connection_e2e no. 1754 Passed) Test the settings-to-flow link: StudioAiConnection::songConnection copies providerSettings().local.constrainPlans into constrainToGrammar (src/gui/ai_connection.cpp:561), which test_ai_song_flow bypasses with setProviderSource per FR-010 (partial). Written 2026-12-30 in test_ai_connection_e2e (grammarOptionReachesTheSongFlow); open until a gate has run it
