# Converge MG-1254
Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-05 (outside converge, decision 446, dialogue A, A3; 5b)
Outcome: gaps
Reader: outside converge reader, batch 05

Entry point for the studio chain (E): AI song panel primary action src/gui/ai_song_flow.cpp:879 (or "New plan" :786) ->
AiSongFlow::askForPlan src/gui/ai_song_flow.cpp:171 -> provider source src/gui/studio_shell.cpp:1266 ->
StudioAiConnection::songConnection src/gui/ai_connection.cpp:555,561 (constrainToGrammar = settings local.constrainPlans) ->
grammarRefusal src/gui/ai_song_flow.cpp:233-236 -> options.grammarFormat :238 -> planner request builder
src/orchestration/llm_song_plan.cpp:506 (plan and repair request share it) -> send src/gui/ai_song_flow.cpp:256 ->
validateRequest src/ai/provider/provider.cpp:190 -> body field src/qt/llm.cpp:632.
Settings entry (S): AI settings page, group "Local model", boxes aiLocalGrammarServer / aiLocalGrammarPlans
src/gui/ai_settings_page.cpp:128-135 -> setGrammarOptions :284 -> saveProviderSettings src/qt/providersettings.cpp:224.

| ID | Entry-point caller (file:line chain) | Gate test (labels, result) | User-facing promise text (checked by) | Gap |
|----|----|----|----|----|
| FR-001 | S: providersettings.cpp:187-188 load "true" only; GrammarOption{} default off grammar_decoding.h:22 | ai.grammar_decoding (ai,tier_gate) Passed; test_provider_settings (tier_gate) Passed; test_ai_settings_page (tier_gate) Passed | "Plans are not constrained to the grammar." ai_settings_page.cpp:291 (not checked) | - |
| FR-002 | E: ...llm_song_plan.cpp:506 mglDecodingGrammar(format) grammar_decoding.cpp:42 (GBNF for the local server; EBNF only for mocks) | ai.grammar_decoding Passed (AC-1, AC-5); test_ai_song_flow (tier_gate) Passed (grammarOptionConstrainsOrRefuses) | none | - |
| FR-003 | E: option off -> grammarFormat empty ai_song_flow.cpp:238 -> no grammar llm_song_plan.cpp:506; digest only when attached llm_song_plan.cpp:516, audit.cpp:215; body llm.cpp:632 | ai.grammar_decoding Passed (AC-2); test_local_compatible (tier_gate) Passed; test_s5a_request_body, core.prompt_kit_plan, test_api_thinking_roundtrip (tier_gate) Passed | none | - |
| FR-004 | E: option on, no support -> grammarRefusal ai_song_flow.cpp:234 -> announceFallback(kGrammarRefusal) :235, nothing sent, provider unchanged | test_ai_song_flow Passed (0 calls, 0 request events) | kGrammarRefusal grammar_decoding.h:43 "...Nothing was sent. Turn the option off..." (test_ai_song_flow checks "Nothing was sent") | - |
| FR-005 | E: record only when a grammar is attached llm_song_plan.cpp:895-900 (`on`). `off`/`unsupported` records come only from applyGrammarOption grammar_decoding.cpp:60, which has no non-test caller | ai.grammar_decoding Passed (on/off/unsupported JSON); test_ai_song_flow Passed (on) | kGrammarUnsupportedAnnouncement grammar_decoding.h:19 never shown in the product | partial: off/unsupported record not reached |
| FR-006 | E: audit requestHash audit.cpp:215; plan digest llm_song_plan.cpp:516 | ai.grammar_decoding Passed (AC-1/AC-2 digests) | none | - |
| FR-007 | E/S: capabilitiesFor providersettings.cpp:296 and OpenAiCompatibleProvider::capabilities llm.cpp:642 set grammarConstrained from the stated box for any LocalCompatible endpoint; no loopback check | test_provider_settings Passed (Claude not; local yes; loopback endpoint only); test_local_compatible Passed (body only when attached) | "accepts a grammar" providersettings.cpp:308 (not checked) | partial: a non-loopback compatible server may advertise support |
| FR-009 | S: save only while on providersettings.cpp:224; address change clears ai_settings_page.cpp:234, ai_account.cpp:87, local_detect.cpp:409, panels.cpp:1184 | test_provider_settings Passed; test_ai_settings_page Passed (grammarOptionsAreSavedAndFollowTheServer) | "This server accepts a GBNF grammar (llama.cpp server)", "Constrain plans to the MGL grammar", "Plans will be refused until..." (test_ai_settings_page checks "refused until") | - |
| FR-010 | E: ai_song_flow.cpp:233-236 refuses before planner_->begin :241 | test_ai_song_flow Passed (0 calls, 0 kLlmPlanRequestEvent); the settings-to-flag step ai_connection.cpp:561 is bypassed by the test's setProviderSource | kGrammarRefusal (checked, partly) | partial: settings link untested |
| FR-011 | E: validateRequest provider.cpp:190 | ai.grammar_decoding Passed (AC-5); test_local_compatible Passed (Unsupported, 0 connections) | "this provider does not accept a decoding grammar of format ..." (not checked by text) | - |
| FR-012 | E: mglDecodingGrammar(gbnf) -> mgl::mglGrammarGbnf src/mgl/grammar_gbnf.cpp; reply still parsed by the planner | ai.grammar_decoding Passed (AC-4, independent checker in the test) | none | - |
| FR-013 | E: llm_song_plan.cpp:895-900 grammarDecoding in the request event | test_ai_song_flow Passed (constrained on, grammar_sha256 matches) | none | - |
| FR-008 | grammar_decoding.cpp in mg_core (src/ai), no Qt includes | governance.qt_free_core (tier_fast,tier_gate) Passed; build.qt_free_core_guard registered | none | - |
| SC-001 | as FR-002 | ai.grammar_decoding Passed; test_ai_song_flow Passed | none | - |
| SC-002 | as FR-003 | ai.grammar_decoding Passed; test_s5a_request_body, core.prompt_kit_plan Passed | none | - |
| SC-003 | "1 announcement recorded" exists only in applyGrammarOption (no product caller); the studio refuses instead (0 recorded) | ai.grammar_decoding Passed (AC-3, library only) | kGrammarUnsupportedAnnouncement (checked in ai.grammar_decoding only) | partial: library path not reached |
| SC-004 | as FR-012 | ai.grammar_decoding Passed (AC-4) | none | - |
| SC-005 | as FR-010 / FR-013 | test_ai_song_flow Passed; ai.grammar_decoding Passed (AC-5) | kGrammarRefusal (checked, partly) | - |

## Gaps
1. FR-007 (partial): grammar support is advertised for any LocalCompatible endpoint the person ticks, not only a server on
   this computer (src/qt/providersettings.cpp:296, src/qt/llm.cpp:642 have no loopback check). Convergence task T017.
2. FR-005 / SC-003 (partial): the `off` and `unsupported` records and the unsupported announcement come only from
   applyGrammarOption, which no product code calls; the studio writes the record only when a grammar is attached and
   refuses otherwise. Product caller or spec amendment needed. Task T018.
3. FR-010 (partial, test): the step that copies the saved option into the flow (src/gui/ai_connection.cpp:561) is not
   covered; test_ai_song_flow injects the connection directly. Task T019.
