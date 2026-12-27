# Contract: MG-1301 keys, offers and routing

## Local offers (mg::qt, local_detect.h)
- `std::vector<LocalModelOffer> offersFor(const std::vector<LocalModelFacts>&, const LocalParameterDeriver&)`: every
  `offerable` model with `loadedKnown && loaded`, in order; if none and exactly one offerable model has no loaded state,
  that one; else empty.
- `Result<LocalModelOffer> offerById(const std::vector<LocalModelFacts>&, const QString& id, const LocalParameterDeriver&)`:
  the offer from `offersFor` whose `model.id == id`; else `detect.not_offered`.
- `LocalDetectResult::offers`; `offer` unchanged in meaning (the first).

## Key source (mg::ai, key_ring.h; mg::qt, key_ring_vault.h)
- `ClaudeKeySourceKind chooseClaudeKeySource(const std::optional<KeyRingLedger>&, const HasCredential&, bool savedPresent, std::string* label)`.
- `Result<std::string> keyRingLedgerLocation(const std::function<std::string(const char*)>& env, KeyRingPlatform)`;
  `KeyRingPlatform { Windows, MacOS, Linux }`.
- `qt::ClaudeKeySource resolveClaudeKeySource(std::shared_ptr<CredentialStore>, const QString& ledgerPath,
  const QString& savedTarget = kClaudeCredentialTarget, const QString& ringPrefix = kKeyRingCredentialPrefix)`:
  missing ledger file → rule with no ring; unreadable → error `keyring.ledger_corrupt`, kind none, no saved-key use.
  Sends nothing; reads only presence of secrets except through the returned `CredentialSource` at send time.
- `qt::defaultKeyRingLedgerPath()` returns `keyRingLedgerLocation(processEnv, currentPlatform)`.

## CLI: `studio keys list` (studio_keys.cpp)
- Output adds `"saved_key": {"present": bool, "used": bool}` (required in the output schema). Never key text. On a host
  without `hasSavedKey` (midigenesis_studio_core) `present` is false.
- ws host: `KeyRingAccess::hasSavedKey` reads the presence of `MidiGenesis/claude-api-key` (test runs: `<test prefix>saved-key`).
  Linux: `defaultLedger` from the location rule; no vault (read-only listing, `credential_present` false).

## Routing (mg::qt, provider_profiles.h)
- `class RoutingTableStore { explicit RoutingTableStore(QString settingsFile = {}); mg::orch::RoutingTable load() const;
  Status save(const mg::orch::RoutingTable&); }`: save validates through `RoutingTable::fromJson(t.toJson())`, writes
  group `routing`, syncs, reads back; differs or write error → `routing.save_failed`, previous value restored.

## Tests
| Test | Program / mode | Checks |
|------|----------------|--------|
| backlog.cap_0015.ac01_choose_among_several_loaded_local_mo | mg_qt_tests local_offers_check | 2 loaded + not loaded + embedding → 2 offers; offerById(second) settings; not_offered; single-model old route |
| backlog.cap_0015.ac02_let_connect_use_key_ring | mg_qt_tests claude_key_source_check | 4 store combinations; no ledger = old route; corrupt reported; CredentialSource returns the ring key; dialog save leaves ring unchanged |
| backlog.cap_0015.ac03_manage_api_key_ring_gui | mg_qt_tests ring_location_check | defaultKeyRingLedgerPath == location rule for planted envs; panel operations on that path, then `studio keys list` lists them |
| backlog.cap_0015.ac04_cli_key_ring_vs_gui_saving_one_api_k | r6_studio_keys_cli_check saved_key | listing has saved_key present/used, ring rows, no key text; stores unchanged |
| backlog.cap_0015.ac05_edit_role_routing_table_studio | mg_qt_tests routing_save_check | save + reopen equal; invalid edit refused, stored table unchanged; no group = default |
