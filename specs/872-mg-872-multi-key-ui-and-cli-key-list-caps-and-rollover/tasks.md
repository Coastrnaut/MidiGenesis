# Tasks: Multi-key UI and CLI: key list, caps and rollover log (MG-872)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/studio-keys.md, quickstart.md
**Tests**: required (test-first).

## Phase 1: Setup

- [x] T001 Create tests/cli/studio/keys/keys.cmake (included from tests/CMakeLists.txt) registering cli.r6_studio_keys and cli.r6_studio_keys_redaction (driver keys_cli_check, modes cli|redaction, midigenesis_ws, Qt bin on PATH, MIDIGENESIS_KEYRING_TEST_PREFIX per run) and gui.r6_keys_panel (tests/gui/test_r6_keys_panel.cpp, offscreen)

## Phase 2: Foundational

- [x] T002 Add `ai::keyRingView(ledger, has)` (fields of data-model.md: keys[] = {label, active, cap_usd, spent_usd, reserved_usd, remaining_usd, exhausted, removed, credential_present}, combined_*, rollovers[]) in include/midigenesis/ai/key_ring.h and src/ai/key_ring.cpp
- [x] T003 Host port `KeyRingAccess` / `Host::keyRing`, `Invocation::host` and `Invocation::in`, keys options (`--key-from`, `--cap-usd`, `--ledger`, `--combined-usd`, flags `--owner-override`, `--clear-exhausted`), the `--key` refusal and the exit mapping of plan Design 4 in src/cli/studio_core.h and src/cli/studio_core.cpp

## Phase 3: User Story 1 - Manage keys from the command line (P1)

**Independent test**: cli.r6_studio_keys

- [x] T004 [US1] Write mode `cli` of tests/cli/studio/keys/keys_cli_check.cpp: the ten scenarios of spec User Story 1 against midigenesis_ws (scratch prefix and ledger), plus midigenesis_studio_core exit 7, plus an in-process host double (mg_studio_cli `run` with a fake vault and a fake clipboard): `--key-from clipboard` stores the clipboard key, an empty clipboard exits 5 (`cred.empty`), never touching the real clipboard, cleanup of the scratch credentials; write the transcript (labels and amounts only)
- [x] T005 [US1] Implement `keys list|add|remove|caps` with catalog records in src/cli/studio_keys.cpp and register `addKeysCommands` in src/cli/studio_commands.cpp
- [x] T006 [US1] Fill `Host::keyRing` in src/cli_ws/studio_host.cpp (CredentialKeyVault over WindowsCredentialStore; test prefix only when it starts with `MidiGenesis/test/` and ends with `/`; Win32 clipboard reader)

## Phase 4: User Story 2 - No key material in any output (P1)

**Independent test**: cli.r6_studio_keys_redaction

- [x] T007 [US2] Write mode `redaction` of tests/cli/studio/keys/keys_cli_check.cpp: every command and refusal with planted keys; scan stdout, stderr, JSON envelopes, the ledger file and the run log for each key and each 8-character run; positive control

## Phase 5: User Story 3 - Keys panel (P2)

**Independent test**: gui.r6_keys_panel

- [x] T008 [P] [US3] Write tests/gui/test_r6_keys_panel.cpp: scripted MG-871 rollover in a scratch ledger, fake in-memory vault and clipboard; rows, amounts, active marked by text, rollover log, keyboard shortcuts and accessible names, add from clipboard does not show the clipboard text
- [x] T009 [US3] Implement KeysPanel in src/gui/keys_panel.h and src/gui/keys_panel.cpp; open it from a "Claude keys..." button in src/gui/provider_studio.cpp

## Phase 6: Polish

- [x] T010 Coverage-map entries and regenerated studio action audit (tests/cli/studio/audit/coverage-map.json, docs/lab/reference/cli/studio-action-audit.*), regenerated command catalog (docs/lab/reference/cli/command-catalog.md) and any catalog counts
- [x] T011 Test-count check (3 named tests), run them, write .autonomy/evidence/MG-872/; checklist count 0

## Dependencies

T002-T003 before US1/US2; US2 reuses the US1 driver; US3 needs only T002.

## Implementation strategy

US1 first (scripted management for paid runs), then the redaction proof, then the panel.
