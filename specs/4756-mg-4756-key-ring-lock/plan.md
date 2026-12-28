# Implementation Plan: No program silently undoes another's change to the key ring

**Branch**: `feat/mg-4756-key-ring-lock` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4756-mg-4756-key-ring-lock/spec.md`

## Summary

One function, `ai::updateKeyRingLedger`, takes the lock of the record file, reads the record, applies one change, checks it, does
the save, then the credential step, and puts the record back when that step failed. Eight of the nine writers call it: five `studio keys`
commands and three Keys panel actions. The ninth, the paid client, follows the file (MG-5239): its session takes the same lock and does the
same steps itself. The contract is in [contracts/key-ring-update.md](contracts/key-ring-update.md).

## Technical Context

**Language/Version**: C++20 (MSVC; GCC and Clang on the development platforms)

**Primary Dependencies**: `platform::NamedProcessLock`, `platform::replaceFile`, `sha256Hex`; Qt Widgets for the panel only

**Storage**: the key-ring record file `mg.keyring_ledger/1` (format unchanged)

**Testing**: CTest programs in `mg_core_tests` and `mg_studio_tests`; a vault in memory or in the test's folder

**Target Platform**: Windows x64; Linux and macOS as development platforms

**Project Type**: desktop app, command line and library

**Performance Goals**: one change holds the lock for one read, one check, one vault call and one save

**Constraints**: 5 s lock wait; Qt-free core; no key text in any message; no real credential store in any new test

**Scale/Scope**: 4 product files, 1 tool, 1 parity map, 2 new test programs

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Pass: the lock is an existing platform seam with a Windows and a POSIX side |
| II Local-first, deterministic core | Pass: no network; the record's bytes are unchanged for the same content |
| III Modular engines | Pass: the function is in the Qt-free `ai` module; the panel and the commands call it |
| IV Verified MIDI | Not touched |
| V Proportionate, honest verification | Pass: a test and a plant per writer; two real processes; a killed lock holder |
| VI No unsupported claims | Pass: the limits (older versions, network share, other user) are in the spec |
| VII Provenance, privacy | Pass: labels and amounts only; the credential step stays behind the `KeyVault` port |

Re-checked after the design below: no change, no violation to justify.

## Design

### Order inside one update

1. Refuse at once when this thread is already inside an update (a Windows mutex would let the same thread in twice).
2. Take the record's one lock (`holdKeyRing` of MG-5239) or refuse with `keyring.ledger_busy` or `keyring.lock_failed`.
3. Read the record. A read or parse fault is returned as it is.
4. `apply` on a copy. A refusal is returned as it is; the vault is untouched.
5. Guard: spend not lower, no key or rollover entry gone, no removed key live, reservation not lower unless the change settles a cost
   (`keyring.spend_lowered`). Then the record's own reader must accept the new content (`keyring.change_invalid`).
6. Save. A fault before the file was replaced is returned: nothing was changed. "Replaced, but not confirmed" goes on and is reported at the end.
7. `credential`: store or delete. On a fault: `takeBack`, save the record as it was read, and return the fault with what is left, or that
   nothing was changed.
8. Release the lock and return the saved record.

### Writers

| Writer | Change |
|---|---|
| `keys add`, panel add | `ai::addKeyToRing` (shared): `addKey`, save, `vault.put`; put the record back when it is refused |
| `keys remove`, panel remove, session `removeKey` | session change: mark removed and move the active key, save, `vault.remove`; put the record back when it is refused |
| `keys caps`, panel set cap | `setCap` and `clearExhausted` on the fresh copy |
| `keys terms` | session `recordTerms` |
| `keys import` | labels, duplicates and ring limit computed inside `apply`; all credentials put, or all taken back |
| session `preflight`, `settle`, `creditExhausted` | the decision and the amounts computed inside `apply` |
| `tests/tools/real_validation.cpp` | its session follows the file (MG-5239): the same lock, held while it reads again, decides, changes and saves |

`KeyRingSession` keeps its old constructor for a ring held in memory by its caller (tests); `KeyRingStore` is the file one.
`saveKeyRingLedger` stays public for test fixtures; no product code calls it outside `updateKeyRingLedger` and a session that follows the file.

### First check before the person types

`keys add` and the panel still try the change on a copy first, so that a taken label or a bad cap is refused before the key is read.

## Project Structure

### Documentation (this feature)

```text
specs/4756-mg-4756-key-ring-lock/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/key-ring-update.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/key_ring.h        KeyRingChange, updateKeyRingLedger, addKeyToRing, KeyRingStore
src/ai/keys/key_ring.cpp                 the function, the guard, the session on it
src/cli/studio/studio_keys.cpp           add, remove, caps, terms, import
src/cli/studio/studio_core.cpp           exit code of keyring.ledger_busy
src/gui/keys_panel.cpp                   add, remove, set cap; refresh after refusals
tests/tools/real_validation.cpp          the paid session's store
tests/ai/multikey/key_ring_update_check.cpp   function, session, processes, killed holder
tests/cli/studio/keys/keys_race_check.cpp     the five commands
tests/cli/studio/keys/test_keys_panel.cpp     the three panel actions
tests/cli/studio/parity/parity-map.json       the calls named per command
```

**Structure Decision**: extend the files that own the key ring; two new test programs beside the existing ones.
