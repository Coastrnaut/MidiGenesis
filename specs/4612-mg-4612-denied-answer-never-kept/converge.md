# Converge (first look, the builder's own): MG-4612

Date 2026-12-24. Commit: feat/t1-repairs-b d22cf2e2c4, built and run in slot-4 (scripted providers only). Log: MidiGenesis-tmp/t1-build-logs/repairs-final.log (99/99 at d22cf2e2c4).

| Item | Entry point | Test (exact ctest name) | State |
|---|---|---|---|
| FR (denied answer never kept) | src/qt/provider_factory.cpp (validation pushed just inside persistent_audit/audit; `bad.isolationDenied = true`), src/ai/consent/audit.cpp `keptTranscript` | `test_response_isolation_chain` denialKeepsNoTranscriptText, denialRowHasNoResponseHash | passes; red with planted-4612-old-order, -part-text-kept, -row-hash |
| FR (clean and cut answers unchanged) | audit.cpp keptTranscript | `test_response_isolation_chain` cleanAndCutTranscriptsUnchanged, malformed part text (T017) | passes |
| FR (refused before sending is a failed record) | provider_factory.cpp chain order | `test_response_isolation_chain` refusedBeforeSendingIsAFailedRecord; `test_provider_factory` invalidRequestNeverReachesAdapter (now one failed record) | passes |
| Pinned layer order | tests/qt/test_provider_factory.cpp, test_provider_factory_outcome.cpp, test_claude_cli_provider.cpp, test_pairwise_judge_chain.cpp, tests/gui/test_provider_entrypoints.cpp | as named | passes; all red with old-order |
| Guide | docs/guides/ai-composer.md (MG-489 paragraph) | none | done |

Open: T001 (read, no log), T004 (offscreen MainWindow with its onRecorded hook: not written; the shared builder is covered by T003),
T016 (the CLI studio has no isolation layer, so no denied answer reaches `studio provider send`; plant cli-writes-denied not made),
T012 for that plant, T014 outside converge. `StructuredResponse` lives in include/midigenesis/ai/provider.h, not structured.h (T007).
The duplicate-id tool-call row is refused by the scripted adapter itself (response.tool_call, provider.cpp:233) before validation.
