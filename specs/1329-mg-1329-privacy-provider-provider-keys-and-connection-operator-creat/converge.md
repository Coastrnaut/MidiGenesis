# Outside converge: MG-1329
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (4)
Skill result: tasks_appended (Phase 7, T022..T023)

Note: every task box in tasks.md is still `[ ]`, but the code for T002..T021 is on fc642405e1 (checked below); boxes were not ticked (outside reader).

Entry chains used below:
- "PIN": studio window: any Claude action builds a chain through src/qt/provider_factory.cpp:489-497 (pinned when the
  settings' pin equals the model; shared PinStop per pin) → RecordingProvider::send src/ai/consent/audit.cpp:497,539-566.
  Connect dialog: src/gui/ai_connection.cpp:273-275 clearPinStops → provider_factory.cpp:246.
- "SWEEP": operator tool `mg_evidence secret-sweep` — tools/evidence/commands.cpp:39 → hash_commands.cpp:501/523
  (command row) → secret-sweep code from :381. mg_evidence is the operator evidence tool (tools/), not src/cli; counted as
  the operator's product command because the spec asks for "one command" for the operator.
- "BATCH": studio window provider studio collect/stop src/gui/provider_studio.cpp:749,787 → src/ai/provider/batch_send.cpp:499 (servedModel), :429 (price).
- "CC": studio verb panel with Claude Code → src/qt/cli_studio_route.cpp:761 keepOtherModel → src/qt/claude_cli_provider.cpp:111 → cli_studio_route.cpp:817,830 → src/gui/cli_verb_transport.cpp:125.

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | connectCredentialSource src/qt/key_ring_vault.cpp:63 (plan from src/ai/keys/keyfile.cpp:229); no product caller: src/gui/panels.cpp:886 start-up still calls reloadKeyFile; keyRingLabel is only loaded/saved (src/qt/providersettings.cpp:181,217) | no (tests only) | backlog.cap_0043.ac01_apply_key_ring_connect (tier_gate) | Passed | n/a | n/a | key-ring connect not reached from the studio window (MG-1329-gui split) [privacy] |
| FR-002 | keyfile.cpp:229-240 refusals `connect.ring_label_invalid` / `connect.ring_key_missing`; reached only via connectCredentialSource (no product caller) | no | backlog.cap_0043.ac01_apply_key_ring_connect | Passed | "the stored key-ring label (N bytes) ..." keyfile.cpp:234 | ac01 checks codes only | not reached [privacy] |
| FR-003 | PIN: provider_factory.cpp:489-497 → audit.cpp:551-565 (`connect.served_model_mismatch` / `_not_reported`, text/tool calls cleared) | yes | core.r6_pin_model (tier_gate); backlog.cap_0043.ac01_apply_key_ring_connect (uses ProviderFactory, cap_0043_key_ring_connect_check.cpp:90,172-200) | Passed; Passed | "this run is pinned to X; the answer came from Y and was not kept. Nothing was sent again" audit.cpp:562-564 | codes checked; text not checked | — |
| FR-004 | PIN: audit.cpp:539-546 refuses before send while PinStop set; cleared on Connect ai_connection.cpp:274 | yes | backlog.cap_0043.ac01_apply_key_ring_connect (stop, clearPinStops :191); core.r6_pin_model | Passed | "... nothing was sent. Connect again or change the pinned model to go on" audit.cpp:544-546 | not checked by text | — |
| FR-005 | Refusal records via PIN (audit.cpp:589 pinned model only, key never in record); the key-ring label in a connect record exists only on the unreached connectCredentialSource route | partial | backlog.cap_0043.ac01_apply_key_ring_connect; core.claude_connect (tier_gate) | Passed | n/a | n/a | label-in-record not reached from a product route [privacy] |
| FR-006 | `studio critique run --provider local:qwen`: src/cli/studio/studio_critique.cpp:203 `studio.consent.required` | yes | backlog.cap_0043.ac02_apply_real_provider_studio_cli (tier_gate); cli.studio_critique.local_qwen (tier_gate) | Passed; Passed | `studio.consent.required` (exit 8) | ac02 (exit code and stand-in connection count) | — |
| FR-007 | SWEEP hash_commands.cpp:381-500 | yes (operator tool) | backlog.cap_0043.ac04_run_final_secret_sweep_one_command (evidence,tier_gate) | Passed | "secret-sweep: clean\|found\|incomplete listed=n scanned=n skipped=n" | ac03/ac04 (secret_sweep.cmake:68,76,96) | — |
| FR-008 | SWEEP dropNamed hash_commands.cpp:255; blobs read via git, never the working tree | yes | backlog.cap_0043.ac04_run_final_secret_sweep_one_command | Passed | n/a | ac04 sentinels | — |
| FR-009 | SWEEP; exits 0/5/3 | yes | backlog.cap_0043.ac03_run_final_secret_sweep_file_count (evidence,tier_gate) | Passed | summary line | ac03 | — |
| FR-010 | SWEEP findings "<path>:<offset>: key" | yes | backlog.cap_0043.ac03_run_final_secret_sweep_file_count | Passed | finding line, never the value | ac03 | — |
| FR-011 | Unpinned chains untouched (provider_factory.cpp:490 condition); keyRingLabel missing = empty (providersettings.cpp:181) | yes | core.r6_pin_model; core.claude_connect; test_claude_connect (tier_gate) | Passed | n/a | n/a | — |
| FR-012 | BATCH and CC chains above | yes | backlog.cap_0043.us4_batch_answer_other_model (tier_gate); test_batch_control (tier_gate); test_claude_cli_other_model (tier_gate) | Passed | "The model 'X' answered, not 'Y', which you asked for. The answer was paid for, so it is kept. Nothing was sent again." src/ai/consent/model_names.cpp:53-56 | test_claude_cli_other_model, test_batch_control | — |
| FR-013 | BATCH batch_send.cpp:429-431 (higher price) | yes | backlog.cap_0043.us4_batch_answer_other_model | Passed | n/a | n/a | — |
| SC-001 | as FR-001 | no | backlog.cap_0043.ac01_apply_key_ring_connect | Passed | — | — | key file still loaded at studio start-up (panels.cpp:886); key-ring path tests-only [privacy] |
| SC-002 | as FR-003/FR-004 | yes | core.r6_pin_model; ac01 | Passed | — | — | — |
| SC-003 | as FR-009 | yes | ac03 | Passed | — | — | — |
| SC-004 | as FR-009 | yes | ac03 | Passed | — | — | — |
| SC-005 | as FR-008 | yes | ac04 | Passed | — | — | — |
| SC-006 | tests use mocks/planted loopback | n/a (test property) | all of the above | Passed | — | — | — |
| SC-007 | as FR-012 | yes | us4_batch_answer_other_model; test_claude_cli_other_model | Passed | — | — | — |

## Gaps
1. FR-001: `connectCredentialSource` (src/qt/key_ring_vault.cpp:63) has no product caller; the studio window still loads the plain-text key file at start-up (src/gui/panels.cpp:886, :1074). The spec defers this to the MG-1329-gui split. [privacy]
2. FR-002: the no-fallback refusals (src/ai/keys/keyfile.cpp:229-240) are reachable only through that uncalled function. [privacy]
3. FR-005: the key-ring label in the connect record exists only on that unreached route. [privacy]
4. SC-001: same cause as FR-001; proved only in the unit-level Qt test. [privacy]
