# Implementation Plan: Multi-key Claude credential store and announced key rollover

**Branch**: `feat/mg-688-872-keys-roles-probes` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/871-mg-871-multi-key-claude-credential-store-and-announced-key/spec.md`

## Summary

A key ring of up to five labelled Claude keys. The policy half is pure and Qt-free (mg_core module `ai`): the key-ring
ledger (per-key caps and spend, combined cap, active key, exhausted marks, rollover log), its validated JSON form and
atomic file persistence, the rollover decision function and the `KeyRolloverProvider` decorator that reserves, sends at
most once, settles, decides and announces. The secret half reuses the MG-169 secure credential layer (src/qt): one
Windows generic credential per label under `MidiGenesis/claude-api-key/ring/<label>`, exposed to Qt-free callers
through the core `KeyVault` interface (MG-872's CLI uses it through host injection). The provider factory gains the
Claude-only layer `key_ring` at the account-failover position. Rollover journal entries are workspace events
`provider.key_rollover` (the workspace request journal's event log), written through a sink.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); Qt 6 only in src/qt and tests/qt
**Primary Dependencies**: mg_core (`ai`, `workspace`, `core/json`), mg_qtsupport (MG-169 `CredentialStore`, provider factory)
**Storage**: key ring ledger: one JSON file `mg.keyring_ledger/1` (path chosen by the host; GUI default
`<AppLocalData>/keyring-ledger.json`, outside every workspace and archive), written by temp file + rename; secrets:
Windows Credential Manager generic credentials (CRED_PERSIST_LOCAL_MACHINE, existing store)
**Testing**: Qt-free `r6_multikey_check` program (core.r6_multikey_rollover, core.r6_multikey_caps,
core.r6_multikey_no_resend), QtTest `test_credentials_multikey`, `governance.r6_multikey_redaction` (Qt program with a
SQLite workspace and a portable archive)
**Target Platform**: Windows x64
**Project Type**: desktop application + libraries
**Performance Goals**: decision and ledger write per request well under 50 ms (ledger is a few KiB)
**Constraints**: Qt-free core, offline default, no network in tests, no key text outside the credential store, no resend
**Scale/Scope**: at most 5 keys, at most 10 000 rollover records kept (older ones are never dropped: the ring refuses to
roll over and stops paid work with `keyring.log_full`, which cannot happen within the 491.71 USD cap at sane prices)

## Constitution Check

- I Native Windows toolchain: MSVC + CMake, wincred through the existing MG-169 store. PASS.
- II Local-first, offline, deterministic core: the decision logic is pure and in mg_core with no network or Windows
  calls; tests use provider doubles only (0 outbound connections). PASS.
- III Safe optional integrations: Claude stays opt-in; one provider, several keys; no silent provider switch; the
  offline fallback is announced. PASS.
- V Test-first: the five named tests are written before the code they guard. PASS.
- VII Privacy: keys only in secure credential storage; labels and amounts only in the ledger, journal, notices and
  logs; redaction on every failure text; planted-key scan. PASS.
- Studio 2.0: no automatic resend of uncertain requests, budget reserved durably before dispatch, paid work pauses when
  the reservation cannot be written. PASS.

Re-check after design: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/871-mg-871-multi-key-claude-credential-store-and-announced-key/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/key-ring.md
├── checklists/requirements.md, checklists/build.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/key_ring.h        # Qt-free: constants, labels, ledger, JSON, decision, KeyVault, KeyRingSession, KeyRolloverProvider
src/ai/key_ring.cpp
include/midigenesis/workspace/key_rollover_journal.h   # Qt-free: rollover record -> workspace event provider.key_rollover
src/workspace/key_rollover_journal.cpp
include/midigenesis/qt/key_ring_vault.h  # Qt: CredentialStore-backed KeyVault + ring credential source + default ledger path
src/qt/key_ring_vault.cpp
src/qt/provider_factory.cpp              # layer "key_ring" (Claude only; refused together with key-file accounts)
include/midigenesis/qt/provider_factory.h
tests/r6/multikey/multikey_check.cpp     # core.r6_multikey_rollover | caps | no_resend
tests/r6/multikey/multikey_redaction_check.cpp   # governance.r6_multikey_redaction (Qt, SQLite, archive)
tests/r6/multikey/multikey.cmake
tests/qt/test_credentials_multikey.cpp   # auto-registered by the tests/qt glob
```

**Structure Decision**: policy in mg_core (`ai` and `workspace` modules, already in MG_CORE_MODULES), secrets in
mg_qtsupport. No new CMake target; the new core sources are picked up by the existing module globs (re-run configure).

## Design

1. **Ledger** (`KeyRingLedger`): keys in ring order (label, cap_micros, spent_micros, reserved_micros, exhausted,
   removed), `active` label (empty = none), `combined_cap_micros` (491711733), `rollovers` (records). Pure mutators
   return `Status`: `addKey` (label rule, max 5 live keys, duplicate refused even against removed keys so history is
   unambiguous), `removeKey` (a person action: marks removed and keeps the spend; when it was the active key the next usable key becomes active and one record with reason `key_removed` is written and announced; this is not an automatic rollover), `setCap` (0 < cap; > 200 USD needs `ownerOverride`; never below spent+reserved
   - refused `keyring.cap_below_spent`).
2. **Decision** (`decideRollover(ledger, trigger, worstMicros)` → {Stay | Rollover to | Stop reason}): triggers
   `Preflight` (before send) and `CreditExhausted` (after a sent request). Preflight: combined spent+reserved+worst >
   combined cap → Stop `combined_cap`; active usable and covers worst → Stay; else the next usable key in ring order
   after the active one (wrapping once) that covers worst → Rollover reason `key_cap_reached`; none → Stop
   `all_keys_exhausted`. CreditExhausted: mark active exhausted, next usable key (any remaining cap) → Rollover
   `credit_exhausted`, none → Stop `all_keys_exhausted`. Every other failure kind maps to no trigger.
3. **KeyRingSession** (thread-safe, mutex; `removeKey(label, KeyVault&)` deletes the credential, then marks the key removed): ledger + `persist` (Status(ledger)), `journal` sink, `notices` sink,
   `vaultHas(label)` (skip keys whose credential is missing, with a notice). `reserve`, `settle`, `rollover` each
   persist before returning; a persist failure refuses the send (`keyring.ledger_write`, spend limit kind, nothing sent).
4. **KeyRolloverProvider** (ModelProvider decorator): send(req): worst = preflightEstimate(req, prices, model).cost in
   micros (ceil); unknown → refuse `keyring.unreservable`; preflight decision (Rollover is applied + announced + recorded
   before sending); Stop → refuse with kind SpendLimit, code `keyring.<reason>`, notice "paid work stopped ...
   continuing offline" (the announced offline fallback is the caller's existing path for a SpendLimit failure);
   reserve on the active key; call inner exactly once; settle: ok → charge reported cost (estimateCost of the usage;
   unknown → keep worst), overrun marked; failure kinds Timeout, Network, Cancelled after dispatch, ServerError,
   MalformedResponse → uncertain or sent: worst stays charged (never released, never resent); FailedUnsent kinds
   (Offline, PolicyRefused, ConsentRequired, CredentialMissing, InvalidRequest) → reservation released; SpendLimit →
   reservation released (refused, not billed) and the CreditExhausted trigger. The decorator never loops: one send()
   = at most one inner call.
5. **JSON** `mg.keyring_ledger/1`, closed objects, labels validated, integers non-negative and within caps
   (spent may exceed cap only by a recorded overrun), unknown fields refused → `keyring.ledger_corrupt`. Saved with
   sorted keys via mg::Json dump; atomic temp + rename; load of a missing file = empty ring.
6. **Vault** (src/qt): `CredentialKeyVault(shared_ptr<CredentialStore>, prefix)` implements `ai::KeyVault`
   (`put`, `remove`, `has`) plus `read(label)`; `makeKeyRingCredentialSource(vault, session)` reads the active label's
   key on every send and registers it as a session secret (redaction). Prefix default `MidiGenesis/claude-api-key/ring/`;
   tests use `MidiGenesis/test/<uuid>/ring/`.
7. **Journal**: `ws::appendKeyRolloverEvent(WorkspaceStore&, IdGenerator&, const ai::RolloverRecord&)` writes one event
   `provider.key_rollover` (subject none, payload = the record JSON: labels, reason, spent per key, time). The studio
   binds the session's journal sink to its open workspace; without a workspace the sink is an in-memory list surfaced
   by MG-872's rollover log (the ledger copy is always written).
8. **Factory**: `ProviderChainOptions::keyRing` (shared_ptr<ai::KeyRingSession>) → layer `key_ring` at the
   `account_failover` position, Claude only (`factory.key_ring_local`), never with `accounts`
   (`factory.key_ring_with_accounts`).

## Evidence

Under `.autonomy/evidence/MG-871/`: `named-tests.log` (the five named tests, command, exit code, log sha256,
revision) and `redaction-scan.json` (written by governance.r6_multikey_redaction: scanned outputs, byte counts, 0 hits).

## Assumptions

- The person's labels are not secret; they may appear in notices, the ledger, journal and logs.
- Spend accounting uses the person's price table (existing MG-176 preflight estimate and cost estimate). The cap is
  therefore an estimate-based guard, labelled as such; provider-reported billing is not read (no billing API calls).
- A credit-exhausted refusal is `FailureKind::SpendLimit` (HTTP 402 / `billing_error`), the existing mapping.
- Uncertain = a failure after which the request may have reached the provider (timeout, network, cancelled, server
  error, malformed response); the worst case stays charged until the person resolves it (MG-872 has no resolve verb;
  resolving uses the existing request-journal resolution, out of scope here).
- Rollover order is ring order; MG-872 manages the ring.
- Two processes sharing one ledger file: the later writer wins (single-user desktop). Recorded as a known issue.
- The ledger file location is chosen by the host; it is never inside a workspace or archive.

## Known issues

- Terminology: the spec's "request journal" entry for a rollover is the workspace event `provider.key_rollover` in the
  same event log as the MG-340 request journal (analyze I1).
- A cancelled request is always treated as uncertain (worst case stays charged), as a cancel before dispatch cannot be
  told apart from one after it at this layer (analyze A1, conservative).

- Concurrent processes on one ledger file are not locked (single-user desktop assumption); MG-872 documents it.
- Cap enforcement is estimate-based (person's prices), not provider billing.

## Complexity Tracking

None.
