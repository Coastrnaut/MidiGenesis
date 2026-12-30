# Research: The leftovers of passed features named in MG-4666

Read at 7a05ba6ab5 (check/gate-17-all). Nothing was built or run.

## R1 Decisions

**One place for all five.** Decision: contracts/dispositions.md, named in the ledger notes of the passed features. Rationale: a passed folder stays as its gate saw it. Alternative: one amendment in each folder; five more places to keep.

**Own id only for a rule that protects something.** Decision: MG-3592 alone. Rationale: its rule stops further sends. The other four protect no money, no notes and no privacy, or are kept by another way. Alternative: an id for each unused function;
work without a use for the person.

**Unused functions stay.** They have tests, and removing them would change passed features.

## R2 The list that MG-4048 FR-007 asked for (completes R5 of its research.md)

Method: every call of a provider's `send` and of the tool loop in `src/`, by search, then its callers.

### Places that send several paid requests for one action

| Place | Action | Are the earlier answers kept before the next request? | Seen to by |
|---|---|---|---|
| src/gui/ai_connection.cpp:813 | "Vary with AI", 1 to 8 requests | yes | MG-4048; the list after a failed storing: MG-4400 (open) |
| src/orchestration/roles/role.cpp:603, without tools | Composer: "Start session", "Approve plan and generate" | yes, each proposal as it arrives | MG-4103 (passed) |
| src/orchestration/durable_role_loops.cpp:318 with src/workspace/durable_tool_loop.cpp:693, with tools | the same | yes, each turn. The way without a record (:207) is open only to models that can't charge; a paid one is refused there | as in R5 |
| src/ai/factory/factory_run.cpp:2451 | a factory run | yes, each reply before the next song | as in R5 |
| src/orchestration/sentence_song.cpp:396 (send at src/gui/brief_editor.cpp:757) | a song from a sentence, with repairs | yes, the first chart before a repair | as in R5 |

### Several requests that make one answer

A cut or refused text isn't usable alone, so there is no earlier answer to lose.

| Place | What |
|---|---|
| src/ai/provider/structured.cpp:368 | repair of one answer |
| src/gui/ai_song_flow.cpp:459 with src/orchestration/llm_song_plan.cpp | plan with repair or continuation; each reply is recorded as it arrives |
| src/ai/provider/toolloop.cpp:120, src/orchestration/roles/role_tool_session.cpp:66 | the turns of one tool loop |
| src/workspace/retry_policy.cpp:479, src/ai/provider/provider.cpp:307, :326 and :328, src/ai/provider/resilience.cpp:245 and :257 | the same request again, or the next provider, after a failure |

### One request for each action

src/ai/api_verb_route.cpp:2405, src/gui/ai_verb_transport.h:131, src/gui/ai_verb_panel.cpp:1092, src/gui/api_verb_transport.cpp:285, src/gui/cli_send_preview.cpp:380 and :391, src/qt/cli_studio_route.cpp:1294 (AI verbs);
src/gui/provider_studio.cpp:1563 (the check of a connection); src/gui/provider_studio.cpp:779 with src/ai/provider/batch_send.cpp (one batch, recorded before it leaves, results read later); src/cli/studio/studio_provider.cpp:531;
src/cli_ws/studio_host.cpp:787 (local model only); src/qt/factory_cli_route.cpp:122 (one song of the factory run above).

### No paid request from the product today

| Place | Why |
|---|---|
| src/orchestration/autonomy/autonomy_loop.cpp:706 | `studio auto` takes `offline` or `mock` only |
| src/mcp/studio/studio_roles.cpp:433, :436 | mock or replayed answers only |
| src/orchestration/pairwise_judge.cpp:824 | its only caller, src/cli/judge_cli.cpp:117, uses mock judges; the listening panel only shows a stored decision |
| src/composer/album_bible_arm.cpp:127 | its only caller, src/cli/studio/studio_auto.cpp:914, passes a stand-in that answers nothing |
| src/orchestration/full_song_workflow.cpp:809, :821, :856 | the MCP tool and the command line (src/cli_ws/ws_cli.cpp:2645) run the offline variant only |
| src/evolution/comparative_benchmark.cpp:584, :595 | `studio lab` runs offline; the arms that ask an AI are run by the experiment tool |
| src/orchestration/concurrent_realisation.cpp:83, long_plan.cpp:84, plan_rule_arms.cpp:102 and :107, plan_tool_loop.cpp:72, batch_campaign.cpp:860 | no caller in `src/` |
| src/ai/bar_diff_request.cpp:188 | no caller in `src/` |
| src/orchestration/routing.cpp:282 | `RoutedDispatcher` has no caller in `src/` |
| src/cli/studio/studio_mgl.cpp:320, src/gui/provider_studio.cpp:1433, src/cli/studio/studio_toolsafety_inject.cpp, src/mcp/studio/studio_toolsafety_*.cpp, src/orchestration/gen_f16_mock.cpp | mock answers only |

The remaining calls of `send` are layers that pass one request on (consent, privacy, budget, key ring, audit, pause, identity, output limit, lock note, offer, fault injection, the gate of a Composer run, parallel roles, keeping an answer, counting) and src/qt/midi_devices.cpp:508, which sends to a MIDI port.

Result: every place that sends several paid requests for one action keeps its answers. The place that R5 marked "needs its own id" is repaired by MG-4103.
