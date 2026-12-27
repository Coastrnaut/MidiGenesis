# Outside converge: MG-4331

date 2026-12-24
commit fc642405e1
batch batch-01
outcome converged (0)

A documentation feature: the product behaviour (FR-003, SC-002, SC-004) is unchanged and is traced from the CLI.
Entry chain E1 (`midigenesis_ws factory run|stop`): `src/cli_ws/ws_cli.cpp:2757-2759` -> `src/cli/factory_batch_cli.cpp:275` runFactoryCommand -> `:389` pause/resume/stop -> `src/ai/factory/factory_run.cpp:995` / `:1632` STOP file halts with `factory.stop_file`. The studio's stored mode (`src/cli_ws/studio_host.cpp:647-651` openStudioSettings) is read only by `studio critique`, never by the factory path (no other caller in src/).
Guide check registration: `tests/song_album_guide.cmake:30-32`; behaviour test: `tests/cli/CMakeLists.txt:2878-2884`, rows at `tests/cli/factory/test_factory_auto_usage.cpp:206-226`.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|------|------|------|------|------|
| FR-001 | n/a (doc only): docs/guides/ai-composer.md:31, docs/guides/privacy-security.md:279 (after "How to stop" :272), docs/cli/README.md:775 | docs.command_line_batches; tier_fast,tier_gate; Passed | the sentence, exact text, once per guide between its two marks; checked (command_line_batches.cmake:6, :43-45) | no |
| FR-002 | n/a (doc only): no "nothing leaves this computer"/"everything stays offline" under docs/guides or docs/cli (grep) | docs.command_line_batches; tier_fast,tier_gate; Passed (:49-60; checks 2 of the guides) | checked | no |
| FR-003 | E1; mode not read on the factory path | cli.factory_auto_usage; tier_gate; Passed (rows none/offline/local) | no `net.` refusal; checked | no |
| FR-004 | n/a (doc only): ai-composer.md, privacy-security.md | docs.command_line_batches; Passed (:51-63 "Song batches that you start in the studio are stopped too") | checked | no |
| FR-005 | n/a (process only): no file under src/, include/, tools/ names MG-4331; the Models-panel/"what is sent" texts stay and were reported (spec Assumptions) | none needed | n/a | no |
| FR-006 | stand-in `fake_claude_cli` via MG_FAKE_CLAUDE (tests/cli/CMakeLists.txt:2884) | cli.factory_auto_usage; tier_gate; Passed | n/a | no |
| SC-001 | as FR-001 | docs.command_line_batches; Passed | checked | no |
| SC-002 | E1 `factory run --cap-cells 1` with each stored mode | cli.factory_auto_usage; tier_gate; Passed (cell 001 sent, 002 absent) | n/a | no |
| SC-003 | n/a (process only), as FR-005 | none | n/a | no |
| SC-004 | E1 `factory stop --run` -> factory_run.cpp:995/:1632 | cli.factory_auto_usage; tier_gate; Passed (`after.code == 5`, `factory.stop_file`, no cell 002) | "factory.stop_file" checked | no |

## Gaps

None. Note: the program still says "Nothing leaves this computer" for Offline (spec FR-005: reported, not changed); a CLI batch keeps sending to Anthropic under a stored Offline, so that program text stays an open over-promise for the lead.

## Earlier converge (author's, kept)

# Converge: MG-4331 (the guides name the batches of the command line)

Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/mg4374/. Nothing is missing, nothing contradicts the spec, nothing was added beyond it; no task was appended.

Guide check = tests/docs/command_line_batches/command_line_batches.cmake (`docs.command_line_batches`, listed in tests/gate_scope.cmake).

| Item | Met by | Test |
|---|---|---|
| FR-001, SC-001, US1/AC1-AC3 | docs/guides/ai-composer.md:29, docs/guides/privacy-security.md:190, docs/cli/README.md:747 | guide check: once in each guide, in its place |
| FR-002 | docs/guides/ai-composer.md, the paragraphs about both modes | guide check |
| FR-003, SC-002, US2/AC1 | no change | tests/cli/factory/test_factory_auto_usage.cpp:206-226, rows none, offline, local |
| FR-004 | docs/guides/privacy-security.md, "How to stop" | guide check |
| FR-005, SC-003 | no file under src/, include/ or tools/ changed for this feature | `git log --grep MG-4331 -- src include tools` is empty |
| FR-006 | the stand-in fake_claude_cli | all of the above |
| SC-004, US2/AC2 | no change | same test: after `factory stop` exit 5, factory.stop_file, no second song |
