# Outside converge: MG-1362

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g1 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this feature)
- Outcome: **converged**

Product entry points: studio Settings > provider parameters page (src/gui/settings_window.cpp:345-351 builds
ProviderParametersPanel) and the Connect Claude dialog (src/gui/connect_claude_dialog.cpp:149). The panel shows values in
`refresh()`/`showValues` (src/gui/provider_parameters_panel.cpp:168, 200). The retirement date arrives only with the person's
connect: src/qt/claude_connect_service.cpp:171 and src/gui/ai_connection.cpp:248 call `deriveAndApply`
(src/qt/provider_parameters.cpp:140-143 keeps the previous date), fed by the model-list parse at
src/ai/provider/claude_connect.cpp:221-223.

| Item | (a) caller from a product entry point | (b) registered gate test (labels, result in join-r1-product.log) | (c) user-visible promise text, checked? | Verdict |
|---|---|---|---|---|
| FR-001 unknown limit labelled assumed | settings_window.cpp:348 -> provider_parameters_panel.cpp:168 -> :179-183 (`limitsView`) | backlog.cap_0076.ac01_mark_model_limit_assumed_unknown_fam (tier_gate, Passed) | "assumed: <source>", "assumed, not stated by the provider"; checked test_provider_parameters_panel.cpp:269-272 | met |
| FR-002 provider / your setting sources | same path | backlog.cap_0076.ac01_... (Passed) | "from the Claude model list" (test :278), your-setting case (test :280-288) | met |
| FR-003 retirement date read, kept, shown | connect: claude_connect_service.cpp:171 -> claude_connect.cpp:221 -> provider_parameters.cpp:140; show: provider_parameters_panel.cpp:205 | backlog.cap_0076.ac02_core_retirement_metadata (Passed); backlog.cap_0076.ac02_show_model_retirement_date_provider_ (Passed) | "Retires on <date>" (model_parameters.cpp:513) | met |
| FR-004 changed date shows previous | provider_parameters.cpp:141-143 -> model_parameters.cpp:507 | backlog.cap_0076.ac02_show_... (Passed) | "Retires on 2099-03-01, changed from 2099-01-15" checked test :312 | met |
| FR-005 not stated / unreadable | model_parameters.cpp:503 | ac02_core (Passed), ac02_show (Passed) | "No retirement date stated by the provider" checked test :321 | met |
| FR-006 no song/project change | provider settings file only | ac02_show (Passed): project files hashed before/after (test :295-326) | n/a | met |
| FR-007 old settings read back | metadataFromJson (model_parameters.cpp) on panel load | ac02_core (Passed, round-trip) | n/a | met |
| FR-008 no provider contact | panel reads saved metadata only | ac02_core, ac02_show (Passed; scripted stand-in) | n/a | met |
| FR-009 planted lists only | tests | same | n/a | met |
| FR-010 label only on screen | describeParameters/derivedToJson unchanged | core.claude_connect (Passed) | n/a | met |
| FR-011 accessible names, word in text | provider_parameters_panel.cpp:112, :183 | ac01 (Passed) checks accessibleDescription | "Retirement" accessible name | met |
| SC-001 2 of 2 / 0 of 2 | as FR-001 | ac01 (Passed), test :277 | | met |
| SC-002 new + previous date | as FR-004 | ac02_show (Passed) | | met |
| SC-003 0 changed bytes | as FR-006 | ac02_show (Passed) | | met |
| SC-004 old snapshot reads back | as FR-007 | ac02_core (Passed) | | met |
| SC-005 zero outbound | tests use stand-ins | all above (Passed) | | met |

Unticked tasks T001, T008, T013-T015 are housekeeping already satisfied at this commit: the two GUI tests are registered
(tests/qt/CMakeLists.txt:1844-1845) and passed; core.claude_connect and governance.interface_index passed in the gate.

Gaps: 0.
