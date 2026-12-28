# Implementation Plan: A stored Claude key is never lost silently

**Branch**: `feat/mg-4683-keys-never-lost` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4683-mg-4683-keys-never-lost/spec.md`

## Summary

The key store gets one new question, `KeyVault::stored(label)`. One function, `ai::storeNewCredential`, asks it and stores under a
lock that all programs of the person share; add, import and the panel store keys only through it. The undo compares the stored key
with the one it stored before it deletes. The order of the steps, the way back and the notices are MG-4756's. Contract: [contracts/key-store.md](contracts/key-store.md).

## Technical Context

**Language/Version**: C++20 (MSVC; GCC and Clang on the development platforms)

**Primary Dependencies**: `ai::updateKeyRingLedger` and `platform::NamedProcessLock` (MG-4756), Win32 credentials, Keychain, Secret Service

**Storage**: the person's key store; the key-ring record `mg.keyring_ledger/1` (one new optional field per entry, `key_mark`; older programs refuse a record that has it)

**Testing**: CTest programs with a key store in memory; records in the test's folder

**Target Platform**: Windows x64; Linux and macOS as development platforms

**Project Type**: desktop app, command line and library

**Performance Goals**: the store is asked about at most 64 labels per imported key

**Constraints**: 5 s wait for each lock; Qt-free core; no key text in any message; no test touches the real key store

**Scale/Scope**: 7 product files, 1 test program extended, 1 new test program

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Pass: each platform's store answers the new question with its own "not found" |
| II Local-first, deterministic core | Pass: no network; a record without `key_mark` still loads |
| III Modular engines | Pass: the rule is in the Qt-free `ai` module, behind the `KeyVault` port |
| IV Verified MIDI | Not touched |
| V Proportionate, honest verification | Pass: a test and a plant per fault |
| VI No unsupported claims | Pass: the limits (other tools, shared stored key) are in the spec |
| VII Provenance, privacy | Pass: labels only; keys are compared inside the store's port and wiped |

Re-checked after the design: no change, no violation to justify.

## Project Structure

```text
include/midigenesis/ai/key_ring.h        KeyVault::stored, storeNewCredential, StoredCredential, AddedKey
src/ai/keys/key_ring.cpp                 storing, undoing, the answer after a failed deletion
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

For each new key, among the first 64 labels of the prefix that are not in the record: (1) the one that already holds this key; (2) the first one
under which the store holds nothing. Without either the import is refused (`keyring.no_free_label`). All of it runs inside `apply`, on the fresh record. A store that cannot answer ends the import before anything is stored.

### Removal and leftovers

MG-4756 deletes after the save and puts the record back on a fault. Here `removeKey` asks `stored` after a reported fault: "nothing is
stored" makes the removal complete. The panel asks before every removal in MG-4864's box (`askRemove`), with "Keep the key" as the default. `removeKey` compares the stored key with
`key_mark` before it deletes, and refuses with `keyring.confirm_delete` when the record under the lock says that the person must be asked. `leftoverKeyNotices` and the panel ask `stored` instead of `has`, so that a damaged value shows too.

## Complexity Tracking

None.
