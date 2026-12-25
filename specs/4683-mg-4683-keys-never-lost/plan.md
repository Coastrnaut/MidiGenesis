# Implementation Plan: A stored Claude key is never lost silently

**Branch**: `feat/mg-4683-keys-never-lost` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4683-mg-4683-keys-never-lost/spec.md`

## Summary

The key store gets one new question, `KeyVault::stored(label)`. One function, `ai::storeNewCredential`, asks it and stores under a
lock that all programs of the person share; add, import and the panel store keys only through it. The undo compares the stored key
with the one it stored before it deletes. `ai::updateKeyRingLedger` (MG-4756) gets a step after the save; a removal deletes its key
there, and the record is put back when that fails. Contract: [contracts/key-store.md](contracts/key-store.md).

## Technical Context

**Language/Version**: C++20 (MSVC; GCC and Clang on the development platforms)

**Primary Dependencies**: `ai::updateKeyRingLedger` and `platform::NamedProcessLock` (MG-4756), Win32 credentials, Keychain, Secret Service

**Storage**: the person's key store; the key-ring record `mg.keyring_ledger/1` (format unchanged)

**Testing**: CTest programs with a key store in memory; records in the test's folder

**Target Platform**: Windows x64; Linux and macOS as development platforms

**Project Type**: desktop app, command line and library

**Performance Goals**: at most 64 store reads per imported key

**Constraints**: 5 s wait for each lock; Qt-free core; no key text in any message; no test touches the real key store

**Scale/Scope**: 7 product files, 1 test program extended, 1 new test program

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Pass: each platform's store answers the new question with its own "not found" |
| II Local-first, deterministic core | Pass: no network; record bytes unchanged |
| III Modular engines | Pass: the rule is in the Qt-free `ai` module, behind the `KeyVault` port |
| IV Verified MIDI | Not touched |
| V Proportionate, honest verification | Pass: a test and a plant per fault |
| VI No unsupported claims | Pass: the limits (other tools, shared stored key) are in the spec |
| VII Provenance, privacy | Pass: labels only; keys are compared inside the store's port and wiped |

Re-checked after the design: no change, no violation to justify.

## Project Structure

```text
include/midigenesis/ai/key_ring.h        KeyVault::stored, storeNewCredential, StoredCredential, AddedKey, KeyRingChange::afterSave
src/ai/keys/key_ring.cpp                 the two functions, the order of a removal
include/midigenesis/qt/credentials.h     CredentialStore::holds (three stores)
src/qt/credentials*.cpp, src/qt/key_ring_vault.cpp
src/cli_ws/studio_host.cpp               the command line's three vaults answer `stored`
src/cli/studio/studio_keys.cpp           add, import, remove, list
src/gui/keys_panel.cpp                   add, remove, state of a removed entry
tests/ai/multikey/key_store_check.cpp    new: backlog.mg_4683.*
tests/cli/studio/keys/keys_race_check.cpp, test_keys_panel.cpp   extended
```

## Design

### Storing

`askStore(vault, label, secret)`: the same key is there: true; nothing is there: false; anything else is there: `keyring.label_stored`;
the store cannot say: `keyring.store_unreadable`.

`storeNewCredential` takes the lock `mgkeyring-store`, asks, and calls `put` only for "nothing is there". When `put` reports a fault
although exactly this key is now stored, it is taken out again. It returns whether this call stored the key.

Lock order is always record, then store, so two programs cannot wait for each other.

### Undo

`takeBackCredentials(vault, keys)` gets label and key of what this call stored. Under the store lock it deletes a label only when the store
still holds exactly that key.

### Import

For each new key: (1) a label of the prefix that already holds this key, numbers 1 to 64; (2) the first number that is neither in the record
nor in the store. All of it runs inside `apply`, on the fresh record. A store that cannot answer ends the import before anything is stored.

### Removal

1. `apply`: mark removed, move the active key. 2. Save. 3. `afterSave`: delete the key; a reported fault counts as done when the store then
says that nothing is stored. 4. On a fault: save the record as it was read, under the same lock. The rollover notice is given only
after step 3 worked.

A save that is in place but not confirmed goes on with step 3 and reports `keyring.ledger_unconfirmed`.

### Leftovers

`keys list` adds a warning, and the panel the state text, when `stored` is true for a removed entry. The output's fields stay the same.

## Complexity Tracking

None.
