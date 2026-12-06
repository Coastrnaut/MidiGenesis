# Implementation Plan: Multi-key UI and CLI: key list, caps and rollover log

**Branch**: `feat/mg-688-872-keys-roles-probes` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/872-mg-872-multi-key-ui-and-cli-key-list-caps-and-rollover/spec.md`

## Summary

Four studio commands (`keys list`, `keys add`, `keys remove`, `keys caps`) in a new Qt-free handler file
`src/cli/studio_keys.cpp` over the MG-871 key ring, reached through a new optional host port (`Host::keyRing`) that
`midigenesis_ws` fills with the Windows credential vault and `midigenesis_studio_core` leaves empty
(`studio.host.no_key_store`, exit 7). The list view is one Qt-free function in the core (`ai::keyRingView`) shared by the
CLI and a new Qt Widgets `KeysPanel` (src/gui/keys_panel.*) opened from the Provider studio.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (panel and host only)
**Primary Dependencies**: MG-871 `mg::ai` key ring, `mg::qt::CredentialKeyVault`, studio command core (MG-662/684)
**Storage**: key-ring ledger file (`--ledger FILE`, default `defaultKeyRingLedgerPath()`), Windows Credential Manager
**Testing**: `cli.r6_studio_keys` and `cli.r6_studio_keys_redaction` (C++ driver over `midigenesis_ws`, scratch credential
prefix through `MIDIGENESIS_KEYRING_TEST_PREFIX`, scratch ledger), `gui.r6_keys_panel` (QtTest, offscreen)
**Target Platform**: Windows x64
**Constraints**: no key text in argv, stdout, stderr, JSON, logs or files; Qt-free command library; R6-061 exit codes only
**Scale/Scope**: 4 commands, 1 panel

## Constitution Check

- Qt-free core and command library: the handlers include no Qt; the vault and clipboard come through the host port. PASS.
- Offline: no provider call anywhere in this feature. PASS.
- Privacy: keys from stdin or clipboard only; a `--key` option is refused before parsing finishes; outputs labels and
  amounts only; planted-key scan. PASS.
- Accessibility (gui set): keyboard path and accessible names for every panel control; active key marked by text. PASS.
- Test-first: the three named tests precede the code. PASS.

## Project Structure

```text
include/midigenesis/ai/key_ring.h, src/ai/key_ring.cpp   # + keyRingView(ledger, has) -> Json (shared view)
src/cli/studio_core.h, src/cli/studio_core.cpp            # Host::keyRing port, Invocation::host/in, keys options, --key refusal, exit codes
src/cli/studio_keys.cpp                                    # keys list|add|remove|caps (catalog records)
src/cli/studio_commands.cpp                                # addKeysCommands(r)
src/cli_ws/studio_host.cpp                                 # fills Host::keyRing (vault, default ledger, clipboard, test prefix)
src/gui/keys_panel.h, src/gui/keys_panel.cpp               # KeysPanel widget
src/gui/provider_studio.cpp                                # "Claude keys..." button opening the panel
tests/cli/studio/keys/keys.cmake, keys_cli_check.cpp       # cli.r6_studio_keys, cli.r6_studio_keys_redaction
tests/gui/test_r6_keys_panel.cpp                           # gui.r6_keys_panel (registered by name)
docs/lab/reference/cli/command-catalog.md, studio-action-audit.*, coverage-map.json  # regenerated / entries
```

## Design

1. **Host port** (`studio_core.h`): `struct KeyRingAccess { std::shared_ptr<ai::KeyVault> vault; std::string
   defaultLedger; std::function<Result<std::string>()> readClipboard; }` and `std::function<Result<KeyRingAccess>()>
   keyRing` in `Host`. `Invocation` gains `const Host* host` and `std::istream* in`.
2. **Options**: `--key-from`, `--cap-usd`, `--ledger`, `--combined-usd` (values), `--owner-override`,
   `--clear-exhausted` (flags). `--key` anywhere → `studio.keys.key_on_command_line` (exit 2) before the request is
   built; the message never repeats the value.
3. **Commands** (all `songOptional`, sideEffect `read` for list and `write` for the rest, needsConsent false):
   - `keys list` → `keyRingView` + `ledger` path hash-free: result `{keys[], active, combined_cap_usd,
     combined_spent_usd, combined_reserved_usd, combined_remaining_usd, rollovers[]}`; amounts are JSON numbers in USD
     with six decimals.
   - `keys add <label> --key-from stdin|clipboard [--cap-usd N] [--owner-override]`: ledger add on a copy first (all
     ring rules), then `vault.put`, then persist; persist failure → `vault.remove` (rollback), exit 3.
   - `keys remove <label>` → `KeyRingSession::removeKey`.
   - `keys caps <label> --cap-usd N [--owner-override] [--clear-exhausted]`; `--combined-usd` → exit 7
     `studio.keys.combined_cap_fixed`.
4. **Exit mapping** (exitCodeFor, studioErrorCodes): `keyring.bad_label`, `keyring.cap_invalid`, `cred.*` → 5;
   `keyring.cap_above_default`, `keyring.too_many_keys`, `keyring.duplicate_label`, `keyring.unknown_label`,
   `keyring.cap_below_spent`, `studio.keys.combined_cap_fixed`, `studio.host.no_key_store` → 7;
   `keyring.ledger_corrupt` → 4; `keyring.ledger_read`, `keyring.ledger_write`, `studio.io.key_input` → 3;
   `studio.keys.key_on_command_line`, `studio.usage.key_from` → 2.
5. **midigenesis_ws host**: vault = `CredentialKeyVault(WindowsCredentialStore, prefix)`, prefix =
   `MIDIGENESIS_KEYRING_TEST_PREFIX` only when it starts with `MidiGenesis/test/` and ends with `/`, else the production
   ring prefix; clipboard via the Win32 clipboard (CF_UNICODETEXT, no window), wiped after use.
6. **Panel**: `KeysPanel(std::shared_ptr<ai::KeyVault>, QString ledgerPath, std::function<QString()> clipboard)`;
   table (Label, Active, Spent, Remaining, Cap, State), combined label, rollover log list, label field, cap spin box,
   buttons Refresh (F5), Add from clipboard (Ctrl+Shift+V), Remove (Delete), Set cap (Ctrl+Shift+C), each with
   accessible names; status line shows results by label only.

## Implementation decisions (2026-12-06, reversible)

- `midigenesis_ws` may link only mg_core, mg_workspace_qt and mg_studio_cli (MG-332 allow-list), so its key store is a
  small Win32 Credential Manager vault inside `src/cli_ws/studio_host.cpp` (same target names, blob format and
  persistence as the MG-169/MG-871 `CredentialKeyVault`), not the Qt one. The key shape check moves to the Qt-free
  `ai::validateKeySecret` (same codes as `validateApiKey`).
- The default ledger of `midigenesis_ws` is `%LOCALAPPDATA%/MidiGenesis/MidiGenesis Studio/keyring-ledger.json`, the
  path the studio resolves for `defaultKeyRingLedgerPath()`. With a valid `MIDIGENESIS_KEYRING_TEST_PREFIX`,
  `MIDIGENESIS_KEYRING_TEST_LEDGER` (when set) replaces it, so catalog-wide tests never read the person's ledger.
- `keys list --ledger FILE` also runs on `midigenesis_studio_core` (read-only, `credential_present` false, warning) so
  every catalog example gives the same exit code on both hosts (FR-009 updated).
- `keys caps` takes no required parameter: `--combined-usd` is refused (exit 7) before the label is checked.

## Evidence

`.autonomy/evidence/MG-872/`: `named-tests.log` (command, exit code, log sha256, revision) and the
`cli.r6_studio_keys` transcript (labels and amounts only).

## Assumptions

- The rollover log is part of `keys list` (no separate `keys log` verb).
- Amount display uses USD with six decimals; JSON numbers are doubles rounded to the micro.
- The panel opens from the Provider studio dock ("Claude keys..."), not as a new main-window dock.

## Known issues

- GUI and CLI writing the same ledger at the same moment: the later write wins (single-user desktop; MG-871 note).

## Complexity Tracking

None.
- The keys panel sets every object name with a literal `setObjectName("...")` so the GUI inventory (ia catalogue)
  reads them; the helper only sets accessible names.
