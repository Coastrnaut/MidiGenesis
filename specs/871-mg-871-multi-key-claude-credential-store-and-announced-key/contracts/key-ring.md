# Contract: key ring (MG-871)

## Core API (Qt-free, `midigenesis/ai/key_ring.h`, namespace mg::ai)
- Constants: `kMaxRingKeys = 5`, `kDefaultKeyCapMicros = 200000000`, `kCombinedCapMicros = 491711733`,
  `kKeyRingLedgerFormat = "mg.keyring_ledger/1"`, `kKeyRolloverEvent = "provider.key_rollover"`.
- `Status validateKeyLabel(std::string_view)` → `keyring.bad_label`.
- Ledger mutators (`Status`): `addKey(label, capMicros = default, ownerOverride = false)`, `removeKey(label, at)`,
  `setCap(label, capMicros, ownerOverride)`, `clearExhausted(label)`.
- `RolloverDecision decideRollover(const KeyRingLedger&, RolloverTrigger, std::int64_t worstMicros, const std::function<bool(const std::string&)>& hasCredential)`.
- `Json toJson(const KeyRingLedger&)`, `Result<KeyRingLedger> ledgerFromJson(const Json&)`;
  `Result<KeyRingLedger> loadKeyRingLedger(path)`, `Status saveKeyRingLedger(path, ledger)` (atomic).
- `class KeyVault` (interface): `Status put(label, secret)`, `Result<bool> remove(label)`, `bool has(label) const`.
- `class KeyRingSession`: owns the ledger, persist/journal/notice sinks; `snapshot()`.
- `class KeyRolloverProvider : ModelProvider` (decorator; one inner call per send at most).

## Error codes (all messages free of key text)
| code | when | failure kind on send |
|---|---|---|
| keyring.bad_label | label rule | - |
| keyring.too_many_keys | sixth live key | - |
| keyring.duplicate_label | label exists (removed included) | - |
| keyring.unknown_label | no such key | - |
| keyring.cap_invalid | cap <= 0 | - |
| keyring.cap_above_default | cap > 200 USD without owner override | - |
| keyring.cap_below_spent | cap < spent + reserved | - |
| keyring.ledger_corrupt | file not a valid `mg.keyring_ledger/1` | - |
| keyring.ledger_write | ledger could not be persisted; nothing sent | spend_limit |
| keyring.unreservable | worst case unknown (no price) | spend_limit |
| keyring.combined_cap | combined cap would be exceeded | spend_limit |
| keyring.all_keys_exhausted | no usable key left | spend_limit |

## Notices (person-facing, one per record or stop)
- rollover: `Claude key "<from>" -> "<to>" (<reason>); spent <from>: <x> USD, <to>: <y> USD. The refused request was not resent.`
  (the last sentence only for credit_exhausted)
- stop: `Paid Claude work stopped (<reason>); continuing offline. Spent: <label> <x> USD, ...`

## Workspace event `provider.key_rollover`
Payload = the rollover record JSON; subject none; one event per record.

## Provider factory
`ProviderChainOptions::keyRing` → layer `key_ring` (Claude only: `factory.key_ring_local`; not with `accounts`:
`factory.key_ring_with_accounts`).

## Qt vault (`midigenesis/qt/key_ring_vault.h`)
`CredentialKeyVault(std::shared_ptr<CredentialStore>, QString prefix = kKeyRingCredentialPrefix)`; `read(label)`;
`makeKeyRingCredentialSource(vault, session)`; `defaultKeyRingLedgerPath()`.
