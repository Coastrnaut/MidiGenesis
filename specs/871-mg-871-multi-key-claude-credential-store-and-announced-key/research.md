# Research: MG-871 multi-key Claude credential store and announced key rollover

## R1 Where the rollover policy lives
- Decision: a pure function plus a `ModelProvider` decorator in mg_core (`ai` module), beside the MG-172 account failover.
- Rationale: the owner scope requires pure decision logic in the Qt-free core; the decorator pattern is how every
  provider rule (budget, consent, account failover) is composed by the MG-482 factory.
- Alternatives: extending `AccountFailoverProvider` (rejected: its documented policy forbids switching on spend limits,
  and key-file accounts are a separate source; mixing the two would blur both rules).

## R2 Where the per-key spend lives
- Decision: a dedicated key-ring ledger file (`mg.keyring_ledger/1`) owned by the host, outside workspaces.
- Rationale: keys and their caps are machine-wide; the MG-485 workspace budget ledger is per project and travels in the
  portable archive. The per-request workspace budget still reserves and settles as before; the key ring is an extra,
  outer guard "beside" it.
- Alternatives: a new workspace table (rejected: per project, archived, schema migration for machine-wide state).

## R3 What counts as credit exhausted
- Decision: `FailureKind::SpendLimit` (HTTP 402, Anthropic `billing_error`), the existing mapping in src/ai/provider.cpp,
  src/ai/stream.cpp and src/qt/claude.cpp.
- Alternatives: parsing message text (rejected: unstable, and messages must never be trusted for control flow).

## R4 Uncertain requests
- Decision: timeout, network, cancelled, server error and malformed response keep the worst-case reservation charged
  and never trigger a rollover or a resend.
- Rationale: the constitution's no-automatic-resend rule and the MG-340 journal semantics (uncertain stays uncertain
  until a person resolves it).

## R5 Secret storage
- Decision: reuse MG-169 `WindowsCredentialStore` with one generic credential per label under
  `MidiGenesis/claude-api-key/ring/<label>`; tests use `MidiGenesis/test/<uuid>/ring/`.
- Alternatives: one credential holding all keys (rejected: a partial write would risk every key; removal would rewrite
  others).
