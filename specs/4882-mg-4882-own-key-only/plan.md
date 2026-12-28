# Implementation Plan: A paid run uses only its own ring's keys

**Branch**: `feat/mg-4882-own-key-only` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4882-mg-4882-own-key-only/spec.md`

## Summary

One rule, `ownKeyStored`, compares an entry's check value with the stored key. The ring session asks it in the step that reserves money, while the ring's
list is locked and before anything in it changes. The part that hands the key to the sender compares the very key it read. The free check and the model
list ask the same rule. Contract: [contracts/own-key.md](contracts/own-key.md).

## Technical Context

**Language/Version**: C++20 (MSVC; GCC and Clang on the development platforms)

**Primary Dependencies**: `ai::KeyRingSession`, `ai::KeyVault::holdsMarked` (MG-4683), `qt::CredentialKeyVault`

**Storage**: none new; the ring's list and the key store are only read by the check

**Testing**: CTest, with made-up keys in memory

**Target Platform**: Windows x64; Linux and macOS as development platforms

**Project Type**: library, paid-run tool

**Performance Goals**: at most one more read of the key store per paid request, and one hash

**Constraints**: Qt-free core; no key text in a message; no change for rings without check values

**Scale/Scope**: 4 product files, 1 tool, 4 test files

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Pass: no platform code |
| II Local-first, deterministic core | Pass: the check is local and comes before any request |
| III Modular engines | Pass: the core asks through the `KeyVault` port |
| IV Verified MIDI | Not touched |
| V Proportionate, honest verification | Pass: one core test, two Qt tests, a plant for each check |
| VI No unsupported claims | Pass: the spec says that old entries can't tell |
| VII Provenance, privacy | Pass: no part of a key is shown; the other key's owner is not guessed |

Re-checked after the design: no change, no violation to justify.

## Project Structure

```text
include/midigenesis/ai/key_ring.h, src/ai/keys/key_ring.cpp        ownKeyStored, KeyRingSession::setKeyStore, preflight, refusal kind
include/midigenesis/qt/key_ring_vault.h, src/qt/key_ring_vault.cpp   makeKeyRingCredentialSource compares the key it read
tests/tools/real_validation.cpp                                    paid runs, model list and free check
tests/ai/multikey/multikey_check.cpp, multikey.cmake               core.r6_multikey_own_key
tests/qt/test_credentials_multikey.cpp, test_real_validation_connect.cpp
```

**Structure Decision**: the rule lives beside the ring's other money rules; no new file.

## Design

**Before the reservation**: `preflight` decides which key pays (the one in use, or the next). For that entry it asks `ownKeyStored` inside the locked
change; a refusal leaves the list as it was. The question about terms (MG-3528) comes after it.

**The store is given, not a function**: `setKeyStore(vault)` replaces the three places that passed only "is a key there?". Practice runs keep that
function and have nothing to compare.

**At the send**: `makeKeyRingCredentialSource` reads the entry and the key, compares, and hands out nothing when they differ. The sender then refuses for a
missing key, and the reservation is released (a refusal on this computer costs nothing).

**Kind of refusal**: a policy refusal, as for missing terms. A spending refusal would mark the key as used up and move on to the next one.

## Complexity Tracking

None.
