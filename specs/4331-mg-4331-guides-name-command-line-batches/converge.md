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
