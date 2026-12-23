# Implementation Plan: One key ring, a choice of local models and a saved routing table (MG-1301)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Five small seams, each with its own test, and the studio-window wiring left as GUI splits:

1. **Local offers (AC-1)**: `chooseOffer` (src/qt/local_detect.cpp:271) returns only the first loaded chat model, and
   `detectLocalModels` (:385) stops there. Add `offersFor(models, deriver)` (every loaded chat model in server order,
   built with the existing private `makeOffer`/`offerable`) and `offerById(models, id, deriver)` (refuses
   `detect.not_offered`), and a `LocalDetectResult::offers` list filled from the same port's models. `chooseOffer`
   and `offer` stay (the first offer), so every current caller keeps its behaviour.
2. **Claude key source (AC-2, AC-4)**: `makeKeyRingCredentialSource` (src/qt/key_ring_vault.cpp:60) exists but no
   studio code uses it; the route builder and `claudeChecker` in src/gui/ai_connection.cpp (:273, :465) read only
   `kClaudeCredentialTarget`. Add a pure rule `mg::ai::chooseClaudeKeySource` (key_ring.h) and a service
   `qt::resolveClaudeKeySource` (key_ring_vault.h) that loads the ring ledger (missing file → old route; corrupt →
   `keyring.ledger_corrupt`), checks the vault, and returns the source, its announcement and a `CredentialSource`.
3. **One ledger location (AC-3)**: the keys panel gets its path from `qt::defaultKeyRingLedgerPath()`
   (QStandardPaths AppLocalDataLocation, key_ring_vault.cpp:69, called by src/gui/provider_studio.cpp:189), while
   `openKeyRing` (src/cli_ws/studio_host.cpp:508) rebuilds `LOCALAPPDATA/MidiGenesis/MidiGenesis Studio` and
   `HOME/Library/Application Support/...` by hand and refuses on Linux. Add a Qt-free `mg::ai::keyRingLedgerLocation`
   (env lookup + platform) used by both; on Linux it gives `$XDG_DATA_HOME` or `$HOME/.local/share` +
   `MidiGenesis/MidiGenesis Studio/keyring-ledger.json`, and `studio keys list` reads it read-only there.
4. **Saved-key entry (AC-4)**: `KeyRingAccess` (src/cli/studio/studio_core.h:90) gains `hasSavedKey`; the ws host fills
   it from the same secure store target (under the test prefix in tests); `cmdKeysList` (studio_keys.cpp:92) adds
   `saved_key: {present, used}` using the same rule as 2.
5. **Routing save (AC-5)**: `qt::saveRoutingTable` (src/qt/provider_profiles.cpp:69) exists but nothing calls it and it
   reports nothing. Add `qt::RoutingTableStore` (load, `save` = validate via `RoutingTable::fromJson(toJson())`, write,
   sync, read back, compare; `routing.save_failed` otherwise).

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core ai (`key_ring.h`), orchestration (`routing.h`, unchanged); mg_qtsupport
(`local_detect`, `key_ring_vault`, `provider_profiles`, `credentials`); studio CLI (`studio_keys.cpp`, `studio_core.h`)
and the ws host (`src/cli_ws/studio_host.cpp`)
**Storage**: no new file. Ring ledger `mg.keyring_ledger/1` unchanged; settings group `routing` (version 1) unchanged;
secure-store targets unchanged (`MidiGenesis/claude-api-key`, ring prefix `MidiGenesis/claude-api-key/ring/`)
**Testing**: Qt tests (tests/qt/CMakeLists.txt, `mg_add_backlog_qtest`, offscreen): `local_offers_check`,
`claude_key_source_check`, `ring_location_check`, `routing_save_check`; CLI mode `saved_key` in
tests/cli/studio/keys/keys_cli_check.cpp. Test names (ledger acceptance, kept exactly):
`backlog.cap_0015.ac01_choose_among_several_loaded_local_mo`, `backlog.cap_0015.ac02_let_connect_use_key_ring`,
`backlog.cap_0015.ac03_manage_api_key_ring_gui`, `backlog.cap_0015.ac04_cli_key_ring_vs_gui_saving_one_api_k`,
`backlog.cap_0015.ac05_edit_role_routing_table_studio`. Regression: `test_local_detect` (tests/qt/test_local_detect.cpp),
`cli.r6_studio_keys`, `cli.r6_studio_keys_redaction`, `cli.r6_studio_keys_import`, `gui.r6_keys_panel`
(tests/cli/studio/keys/test_keys_panel.cpp), `backlog.cap_0014.*` (MG-1300) unchanged
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core, CLI and MCP
**Performance Goals**: none (local reads only)
**Constraints**: zero outbound connections (planted model lists, in-memory `CredentialStore`, test key prefix and test
ledger); no key text in any output; no silent switch between ring and saved key; mg_core stays Qt-free
**Scale/Scope**: about 250 lines across five files, four Qt test programs, one CLI test mode

## Constitution Check

- I Native toolchains / platform seams: the location rule is one Qt-free function; Windows paths are unchanged
  byte-for-byte (same folder names). PASS
- II/III Offline core, safe integrations: resolution and listing never send; no silent fallback or switch (the source
  is announced; a corrupt ledger is reported, not skipped); no automatic resend (ring rules unchanged). PASS
- V Proportionate verification: one focused test per acceptance item, existing tests as regression. PASS
- VII Privacy: listings show labels and booleans only; the saved-key entry never holds text. PASS
- Studio 2.0: no competing mutable store: the panel and the CLI share one ledger file. PASS

Post-design re-check: PASS (no new dependency, no Qt in core, no golden rewritten).

## Project Structure

### Documentation (this feature)

```text
specs/1301-mg-1301-privacy-provider-provider-keys-and-connection-musician-inter/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/keys-and-routing.md
└── checklists/requirements.md, checklists/keys-connection.md
```

### Source Code (repository root)

```text
include/midigenesis/qt/local_detect.h, src/qt/local_detect.cpp     # offersFor, offerById, LocalDetectResult::offers
include/midigenesis/ai/key_ring.h, src/ai/keys/key_ring.cpp        # chooseClaudeKeySource, keyRingLedgerLocation
include/midigenesis/qt/key_ring_vault.h, src/qt/key_ring_vault.cpp # resolveClaudeKeySource; defaultKeyRingLedgerPath delegates
include/midigenesis/qt/provider_profiles.h, src/qt/provider_profiles.cpp   # RoutingTableStore
src/cli/studio/studio_core.h, src/cli/studio/studio_keys.cpp       # KeyRingAccess::hasSavedKey, keys list saved_key
src/cli_ws/studio_host.cpp                                         # openKeyRing: location rule, hasSavedKey, Linux read-only
tests/qt/local_offers_check.cpp, claude_key_source_check.cpp, ring_location_check.cpp, routing_save_check.cpp
tests/qt/CMakeLists.txt, tests/cli/studio/keys/keys.cmake, tests/cli/studio/keys/keys_cli_check.cpp
tests/governance/gate_core_step/core-step-dropped-tests.tsv        # rows for new tests the core filter drops
tests/resources/generated/reference/interfaces/interface-index.json # regenerated (keys list output schema)
```

Shared with: MG-1302 and MG-1303 (same area; MG-1302 adds a session-only credential store in src/qt/credentials and
MG-1303 adds connect-dialog presentation and error notices in src/ai; no file function is planned twice);
MG-1321 (adds `retry_authorizations`/`cell_attempts` to the same ledger and rows to studio_keys.cpp: this feature adds
no ledger field and only the `saved_key` output field). src/gui/ai_connection.cpp is not changed here.

**Structure Decision**: extend the existing seams; no new library or file format.

## Splits (GUI, studio window slot, new ids needed)

- Local model picker: the AI settings page and start-screen offer list show `LocalDetectResult::offers` and apply the
  chosen one (src/gui/ai_settings_page.cpp, src/gui/start_screen.cpp).
- Route wiring: the Claude route and `claudeChecker` in src/gui/ai_connection.cpp use `qt::resolveClaudeKeySource`,
  wrap ring sends in `KeyRolloverProvider`, and show the announcement.
- Routing editor: a studio-window editor for the routing table that saves through `qt::RoutingTableStore`
  (src/gui/mainwindow.cpp reads it today).

## Complexity Tracking

None.
