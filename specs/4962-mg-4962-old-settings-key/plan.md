# Implementation Plan: An old settings file never costs a Claude key

**Branch**: `feat/mg-4962-old-settings-key` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4962-mg-4962-old-settings-key/spec.md`

## Summary

The take-over of old settings asks the key store whether something is stored, not only whether a key can be read. It writes only after a clear "nothing", and only a usable stored key counts as one. A usable
key that isn't moved stays in the file; the report counts it, and the Models panel says so.

## Technical Context

**Language/Version**: C++20 (MSVC; GCC and Clang on the development platforms)

**Primary Dependencies**: `CredentialStore::holds` (MG-4683), `validateClaudeApiKey` (MG-4060), `migrateProviderSettings` (MG-172)

**Storage**: the studio's settings file and the computer's key store; no new place

**Testing**: CTest with stores in memory, made-up keys and settings files in a temporary folder

**Target Platform**: Windows x64; Linux and macOS as development platforms

**Project Type**: desktop program

**Performance Goals**: at most one more question to the store per key found in the file; none for a file without one

**Constraints**: no key text in a message or report line; nothing is tried again before the next start

**Scale/Scope**: 3 product files, 2 test files, 1 guide

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Pass: the same rule for all three stores |
| II Local-first, deterministic core | Pass: no request |
| III Modular engines | Pass: the change is in the Qt layer; the core is untouched |
| IV Verified MIDI | Not touched |
| V Proportionate, honest verification | Pass: one test over the faults, one through the window, four plants |
| VI No unsupported claims | Pass |
| VII Provenance, privacy | Pass with a named change: MG-172 always removed a key from the file; now a usable one stays while the store can't take it, and the person is told |

Re-checked after the design: no change. The point under VII is the reason for this feature and is listed for the owner.

## Project Structure

```text
src/qt/providersettings.cpp                   the rule
include/midigenesis/qt/providersettings.h     secretsKept in the report
src/gui/panels.cpp                            the line below the state of the key
docs/guides/privacy-security.md               the case in which a key stays in the file
tests/qt/test_provider_settings.cpp           migrationLosesNoKeyWhenTheStoreFails, migrationLosesNoKeyWhenTheStoredValueIsUnusable, aKeptKeyIsNeverReadAsAModelOrAnAddress
tests/gui/test_provider_panel.cpp             aKeyLeftInTheSettingsFileIsNamed, aKeyLeftBesideAnUnusableStoredValueIsNamed
```

**Structure Decision**: every change sits where the fault was; no new file.

## Design

The rule for each key-like value is the table in [data-model.md](data-model.md). A value that stays is registered as a secret, so the studio's texts mask it.
It keeps its name: the take-over of old model ids and the address passes over it, and reading the settings gives an empty model id or address for a value that looks like a key.

The panel adds its line only while no usable key is stored. As soon as the person saves one, the line would be wrong: the next start then removes the old key.

`specs/172-…` is not edited: that feature is recorded. This spec names what changes in its rule.

## Complexity Tracking

None.
