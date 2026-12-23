# Converge: MG-4438 (the tooltip of Offline says what is true)

Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/mg4436/ (compile checks). The tests have not run yet; the boxes in tasks.md stay open until a log exists.
Nothing is missing, nothing contradicts the spec.

| Item | Met by | Test |
|---|---|---|
| FR-001, US1/AC1, AC2, SC-001 | src/gui/panels.cpp:561, :563, :567 | tests/gui/test_unchosen_network_mode.cpp tooltipsNameTheBatchThatGoesOn |
| FR-002, SC-002 | the same | the same: no entry says "nothing leaves" |
| FR-003, SC-003 | only texts and one more sentence on the page | read |
| FR-004 | same exception and same way to stop as docs/guides/ai-composer.md and docs/guides/privacy-security.md | docs.command_line_batches (guides), the tooltip test (panel) |
| FR-006, US2/AC1, SC-004 | src/ai/consent/privacy.cpp:420, :471; src/ai/consent/privacy_summary.cpp:44, :45 | tests/gui/test_mg4318_settings_keep_newer.cpp receiverFollowsTheProvider; tests/ai/privacy/mg2355_retention_role_check.cpp |
| US2/AC2 | the texts with a provider are not touched | receiverFollowsTheProvider |
| FR-005 | no provider, no real program | all of the above |
