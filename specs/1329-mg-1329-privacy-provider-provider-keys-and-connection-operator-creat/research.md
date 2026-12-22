# Research: MG-1329

## R1. Where the served model is checked
- Decision: in `RecordingProvider::send` (src/ai/consent/audit.cpp:282), beside MG-657's request-side pin guard.
- Rationale: every audited send passes it, it already knows the pin (`audit_.modelSelection`) and already computes
  `pinHeld` (audit.cpp:357). One place, no new chain layer, so the chain layer names checked by
  `route.api.*` (src/ai/api_verb_route.cpp:122) and factory tests stay the same.
- Alternatives: a new decorator layer in src/qt/provider_factory.cpp (adds a layer name every chain test lists; rejected);
  a check in the Claude adapter (misses the CLI-stream adapter, whose served model comes from stream records,
  src/ai/provider/claude_cli_stream.cpp:170; rejected).

## R2. Empty served model under a pin
- Decision: refused (spec FR-003). Risk: scripted mocks in pinned tests that return no `model`. Task T004 runs
  `core.r6_pin_model`, `core.r6_audit_fields` and `core.claude_connect` and sets the model on any pinned scripted mock
  that left it empty (test fixtures only; no product default changes).
- Alternative: refuse only non-mock replies (would let the planted fault pass in tests; rejected).

## R3. Session stop after a mismatch
- Decision: a flag `pinStopped` on the session audit (beside `capabilityStopped`, MG-1155, audit.cpp:301), not serialised,
  so audits keep their bytes. A new connect builds a new audit selection, clearing it.

## R4. Key-ring connect without the key file
- Decision: `ProviderSettings::keyRingLabel`; Qt-free `connectKeyPlan(ringLabel, ringHasKey)` returns the source
  (KeyRing) and `readKeyFile=false`, or the refusal `connect.ring_key_missing`. The Qt service applies it and receives the
  key-file loader as a function, so the test counts loader calls (must be 0).
- Rationale: the key file is loaded by the window at start (src/gui/panels.cpp:825); the decision must be shared by the
  window (MG-1329-gui) and the service layer.
- `KeySource::KeyRing` is appended to the enum, so existing names keep their values; `keySourceName` gives "key-ring".

## R5. The sweep's listing
- Decision: reuse `lane-files` (tools/evidence/hash_commands.cpp): git objects of one revision with the holdout pathspec
  excludes (hash_commands.cpp:198), plus a second filter dropping any path containing "holdout" in any case (covers file
  names and folder names not in kHoldoutFolders). Blobs read with `git cat-file blob`; the working tree is never walked.
- Rationale: the listing is already proved holdout-safe (`evidence.r7_sha256_lane_files`).
- Alternative: extend tests/cmake/repo_hygiene_test.cmake (it reads the working tree, skips files over 8 MiB silently
  and is not one operator command; rejected, left unchanged).

## R6. The sweep's key rules
- Decision: the hygiene rules: `sk-ant-` + 3+ lower-case letters/digits + `-` + 20+ `[A-Za-z0-9_-]`, exempt when the match
  contains "fake" or "not-real" in any case; tracked files named `claude-api.txt`, `*.keys.txt`, `*-api-keys.txt` are
  findings. Positions are byte offsets. Over 8 MiB: counted skip `size_limit`; unreadable blob: skip `unreadable`.
- Exit codes: 0 clean, 1 found, 4 incomplete (found wins), 2 usage, 3 io, 7 refused (a holdout root), matching the
  evidence tool's exit table.
