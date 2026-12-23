# Converge: MG-4260

Read on 2026-12-23 after the merges of integ/big-gate (up to aa95ddd63f) and of MG-4363 (d10e2c3b55) into
feat/mg-4260-3939-one-answer-rule. Nothing was built or run when this was written; every test named here waits for the run.
Planted patches: C:/GIT/MidiGenesis-tmp/spec-handover/planted-4260-*.patch. The tests of each FR are in the four tables
of quickstart.md and in the table "Coverage of the ledger's acceptance" of spec.md.

## Found by converge (tasks T065 to T068)

| Task | Finding | State |
|---|---|---|
| T065 | FR-032: a route retired with its reason, whose call then ends as a network failure (MG-4227's watch, `net.uncertain_delivery`), was not named | repaired in src/ai/api_verb_route.cpp; case `retire_why_network` in tests/ai/budget/api_verb_route_check.cpp; plant why-only-when-cancelled |
| T066 | FR-011: the Tools > Transcripts message with no song open (MG-4283's text) says "A song keeps no AI transcripts", while songs keep them when they are on (MG-4207) | open, for the lead and MG-4283 |
| T067 | SC-004: test_mg4048_verb_reply_refused searches only the call records and the budget journal | spec.md's table now says so (reader HH, R06 a) |
| T068 | FR-028: the song as it stands that the new-song window stores is committed without a model (MG-4146) | open, for the lead |

## Repaired after reader HH (C:/GIT/MidiGenesis-tmp/rechecks/read-hh-lost-work.md)

| Point | Where | Test (plant) |
|---|---|---|
| fault 1, FR-032: the brief part names the setting that stopped its request | src/gui/brief_editor.cpp (dispatcher), src/orchestration/sentence_song.cpp (`proof_e.send_stopped_by_settings`) | `briefPartNamesTheSettingThatStopped` (brief-stop-unnamed) |
| fault 2, FR-009, US3 4: an Apply that works after a refused one stores the answers again | src/gui/brief_editor.cpp (`apply`) | `secondApplyStoresTheAnswer` (second-apply-unsaved) |
| fault 3, CHK026: the guides said transcripts were "not connected yet" | docs/guides/ai-composer.md, docs/guides/privacy-security.md; FR-015 names both pages | none (text) |
| R06 a, b, c | spec.md: the table of MG-4048's test, FR-034 (AI verbs only), FR-032 (both parts of the panel) | as above |

## Still without a test that would fail

- FR-032 for Claude Code in the AI verbs (src/gui/cli_verb_transport.cpp, `networkHold()`); T063 says so.
