# Data model: MG-1301

No stored format changes. New in-memory types:

- **LocalDetectResult::offers** (`std::vector<LocalModelOffer>`): every loaded chat model of the answering port, server
  order; `offer` equals `offers.front()` when not empty. With only an OpenAI-compatible list it holds the single chat
  model, as today.
- **ClaudeKeySourceKind**: `ring` | `saved_key` | `none`.
- **ClaudeKeySource**: kind, ring label (ring only), announcement (`Claude key: ring <label>` | `Claude key: saved key`
  | empty), error code (`keyring.ledger_corrupt`, `status.no_key`) and, in the qt service, a `CredentialSource`.
  Invariant: never holds key text.
- **Usable ring key**: in the ledger, not removed, not exhausted, the active label, and the vault `has(label)`.
- **KeyRingLocation**: environment lookup + platform → absolute ledger path, or an error `keyring.no_location` when the
  base variable is missing.
- **saved_key listing entry**: `{present: bool, used: bool}`; `used` = (source kind == saved_key).
- **RoutingTableStore**: settings file (empty = per-user default), `load()`, `save(table)` → `Status`
  (`routing.save_failed`, or the MG-484 validation codes).
