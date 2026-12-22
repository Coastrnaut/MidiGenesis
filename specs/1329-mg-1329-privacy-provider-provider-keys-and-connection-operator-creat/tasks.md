# Tasks: MG-1329 Key-ring connect held to the pinned model, and one counted, holdout-safe secret sweep

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/ in this folder
**Tests**: requested by the acceptance criteria (backlog.cap_0043.ac01..ac04); every test uses mocks, a planted in-memory
credential store with a key generated at run time and marked FAKE, a planted loopback stand-in and planted scratch git
repositories. Zero provider calls, zero outbound connections, 0 USD.

**Targeted CTest regex** (cycle-time rule 2):

```
^(backlog\.cap_0043\.ac0[1-4]_.*|core\.r6_pin_model|core\.r6_audit_fields|core\.claude_connect|core\.provider_routing|evidence\.r7_sha256_lane_files|cli\.studio_critique\.local_qwen|governance\.interface_index)$
```

Split view: MG-1329 = `ac01|ac02` plus the core and cli tests; MG-1329a = `ac03|ac04` plus `evidence.r7_sha256_lane_files`.

**Planted faults** (each must make its test fail; proved once by hand during implement, then reverted):
- K1: `connectCredentialSource` calls the key-file loader when a ring label is set -> ac01 fails ("key file read").
- K2: the served-model check is skipped (a reply from another model is kept) -> ac01 and core.r6_pin_model fail.
- K3: an empty served model is accepted under a pin -> ac01 fails.
- K4: a missing ring key falls back to the key-file account -> ac01 fails.
- C1: the AC-2 command sends without recorded consent -> ac02 fails (stand-in sees a connection).
- S1: the sweep skips files by extension (.mid, .wav, .png, .zip, .exe) -> ac03 fails (count and the planted key).
- S2: the sweep drops the second holdout filter (a file named `Notes-HOLDOUT.txt` in a folder not in kHoldoutFolders) ->
  ac04 fails (path listed and read).
- S3: the sweep reads the working tree instead of git blobs -> ac04 fails (a planted untracked file inside a
  holdout-named folder of the working tree is opened; detected by a sentinel marker in the output).

## Phase 1: Setup

- [ ] T001 Bind and merge: `git merge main` once at the start; read include/midigenesis/ai/audit.h, src/ai/consent/audit.cpp:282-375, include/midigenesis/ai/keyfile.h:76-90, src/qt/key_ring_vault.cpp, tools/evidence/hash_commands.cpp and tests/cmake/repo_hygiene_test.cmake before editing

## Phase 2: Foundational

- [ ] T002 Append `KeySource::KeyRing` to the enum in include/midigenesis/ai/keyfile.h and give it the name "key-ring" in `keySourceName` in src/ai/keys/keyfile.cpp (existing values and names unchanged)
- [ ] T003 Add the not-serialised, shared stop `pinStop` beside `capabilityStopped` on the session audit in include/midigenesis/ai/audit.h (no new JSON field; audits keep their bytes), one per pinned model id in `ProviderFactory`; `claudeConfigFrom` hands the pin to the chain and the factory marks the audit as pinned; `clearPinStops` after a successful Connect (src/gui/ai_connection.cpp)

## Phase 3: User Story 1 - key-ring connect held to the pin (P1, MG-1329)

**Goal**: FR-001..FR-005, FR-011. **Independent test**: backlog.cap_0043.ac01_apply_key_ring_connect.

- [ ] T004 [US1] In `RecordingProvider::send` (src/ai/consent/audit.cpp) after `inner_.send`, under a pin: a reply with `ok` and `model` != pin or empty becomes `ok=false`, failure `connect.served_model_mismatch` (another id) or `connect.served_model_not_reported` (no id; MG-1331 part B) (FailureKind::PolicyRefused, `retryable=false`), message per contracts/served-model-pin.md, `text`, `toolCalls` and `contentBlocks` cleared, `model` kept as the served id; set the shared `pinStop`; when it is already set, refuse before `inner_.send` with the same code; the audit record keeps `pin_held` false. Unpinned runs untouched
- [ ] T005 [US1] Extend tests/core_standalone/r6_pin_model_check.cpp with cases: served id equal (kept), different (refused, record pin_held false, served id kept), empty (refused), a second send after the refusal (refused, the scripted mock's call count unchanged); set the reply model on any pinned scripted mock that left it empty (research R2), fixtures only
- [ ] T006 [US1] Add `ConnectKeyPlan connectKeyPlan(std::string_view ringLabel, bool ringHasKey)` to include/midigenesis/ai/keyfile.h and src/ai/keys/keyfile.cpp: empty label -> `oldRoute`; a label failing `validateKeyLabel` -> refusal `connect.ring_label_invalid`; a valid label with no key -> refusal `connect.ring_key_missing`; else source KeyRing. Never holds key text
- [ ] T007 [US1] Add `QString keyRingLabel` to `ProviderSettings` in include/midigenesis/qt/providersettings.h with load/save in src/qt/providersettings.cpp ("1..32 of A-Z a-z 0-9 . _ -"; a missing key loads as empty = old route)
- [ ] T008 [US1] Add `connectCredentialSource(const QString& keyRingLabel, std::shared_ptr<CredentialKeyVault>, const std::function<CredentialSource()>& oldRoute)` to include/midigenesis/qt/key_ring_vault.h and src/qt/key_ring_vault.cpp: applies `connectKeyPlan`; with a label the source reads that label from the vault on every send (no ledger session, so no rollover during the connect) and `oldRoute` is never called; refusals return the typed failure before any request
- [ ] T009 [US1] New tests/qt/cap_0043_key_ring_connect_check.cpp registered in tests/qt/CMakeLists.txt with `mg_add_backlog_qtest(backlog.cap_0043.ac01_apply_key_ring_connect cap_0043_key_ring_connect_check qt/cap_0043_key_ring_connect_check.cpp)`: an in-memory CredentialStore holding a run-time FAKE key under label `ring-a`, a key file in the test's scratch folder holding a different FAKE key, a counting key-file loader (must stay 0), a scripted mock adapter recording the key it received (must be the ring key) and replying with the pin, then another model, then no model (refused, then stopped); a missing label key and a malformed label refused with no loader call and no adapter call. Planted K1..K4
- [ ] T010 [US1] Record the interface change: regenerate tests/resources/generated/reference/interfaces/interface-index.json for keyfile.h, audit.h, key_ring_vault.h and providersettings.h (governance.interface_index)

## Phase 4: User Story 2 - studio CLI with the loopback model after consent (P2, MG-1329)

**Goal**: FR-006 (already on main). **Independent test**: backlog.cap_0043.ac02_apply_real_provider_studio_cli.

- [ ] T011 [US2] In tests/cli/studio/critique/critique.cmake add `backlog.cap_0043.ac02_apply_real_provider_studio_cli` running the existing `studio_critique_local_ws_check` against `$<TARGET_FILE:midigenesis_ws>` in its own scratch folder `${CMAKE_CURRENT_BINARY_DIR}/cap_0043_ac02` (inside the same `MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws` block, same PASS_REGULAR_EXPRESSION, TIMEOUT 600). No product change. Planted C1 is the check's existing no-consent case

## Phase 5: User Story 3 - final secret sweep (P1, MG-1329a)

**Goal**: FR-007..FR-010. **Independent tests**: backlog.cap_0043.ac03_run_final_secret_sweep_file_count and backlog.cap_0043.ac04_run_final_secret_sweep_one_command.

- [ ] T012 [US3] Add `secret-sweep` to tools/evidence/hash_commands.cpp (registered in `hashCommands()`): parse `--repo`, `--rev`, `--json`; list through the lane-files code path with sha256; drop every path whose lower-cased text contains "holdout"; read each remaining blob once with `git cat-file blob` through proc.h; skip `size_limit` (over 8388608 bytes) or `unreadable`, counted and named; scan every byte with the rules of research R6 (`sk-ant-` + 3+ [a-z0-9] + `-` + 20+ [A-Za-z0-9_-], exempt when the match contains "fake" or "not-real" in any case; key-file names `claude-api.txt`, `*.keys.txt`, `*-api-keys.txt`); findings by path and byte offset, never the value; output and exits per contracts/secret-sweep.md (0 clean, 5 found, 3 incomplete or io, found wins; 2 usage, 7 refused); header comment naming the contract
- [ ] T013 [US3] New tests/evidence/secret_sweep/secret_sweep.cmake (`cmake -P`, -DEXE -DGIT -DWORK, writes only below WORK) and two add_test entries in tests/evidence/CMakeLists.txt beside `evidence.r7_sha256_lane_files`: `backlog.cap_0043.ac03_run_final_secret_sweep_file_count` (a planted repository with text files and binary-named files .mid .wav .png .zip .exe, one holding a planted key assembled at run time from pieces (not marked fake, FR-010) so no key shape is committed; the independent count is the script's own `git ls-tree -r --name-only <rev>` with every path containing "holdout" in any case dropped; expects listed = that count = scanned + skipped and the planted key found in the binary-named file; a 9 MiB planted blob gives `incomplete`) and `backlog.cap_0043.ac04_run_final_secret_sweep_one_command` (a planted `Data/HoldOut-set/` folder and a `Notes-HOLDOUT.txt` file, each holding a sentinel that fails the run if it appears in any output, plus an untracked sentinel file in the working tree; expects one command, none of them listed, read or reported, and exit 0 on the clean variant). Planted S1..S3
- [ ] T014 [US3] Run the sweep on the agent's own checkout once (`mg_evidence secret-sweep --repo <slot> --rev HEAD`) and record the three counts in the branch report (no file committed)

## Phase 6: Polish

- [ ] T015 Add `connect.served_model_mismatch`, `connect.served_model_not_reported`, `connect.ring_key_missing` and `connect.ring_label_invalid` to any diagnostic-code list the build checks (search tests/ for `connect.pinned_unavailable` to find them)
- [ ] T016 Run the targeted regex above through the test token after the final `git merge main`; prove each planted fault once by hand and revert it

## Dependencies

- T002, T003 before US1. US1 (T004-T010), US2 (T011) and US3 (T012-T014) are independent; US3 is the MG-1329a split.
- MG-1329-gui (studio-window split): src/gui/panels.cpp start-up skips `reloadKeyFile` when `keyRingLabel` is set and
  uses `connectCredentialSource`; the AI settings page offers the label. After T008.

## Parallel examples

- T005 [core test] beside T007 [Qt settings]; T011 beside any US1 task; T012-T013 on another slot.

## Implementation strategy

MVP: US1 (the pin and the key source). Then US2 (test only). US3 as MG-1329a.
