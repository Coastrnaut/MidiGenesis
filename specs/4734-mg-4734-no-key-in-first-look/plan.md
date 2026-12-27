# Implementation Plan: MG-4734 The first look for a local model server carries no key

**Branch**: `feat/mg-4734-no-key-in-first-look` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

The local detection reads and sends a stored key only for a look that names one picked server. The first look has no picked server, so
it neither reads nor sends a key. A server that answers 401 or 403 is reported with its address. On the AI settings page the existing
button of the detected model picks that server when a key is stored for its address, and starts one look there with that key.

## Technical Context

**Language/Version**: C++20, Qt 6
**Primary Dependencies**: `mg_qt` (local detection, guarded transport, key store), the studio window
**Storage**: none (detection results are not stored; the key store is only read)
**Testing**: Qt Test through CTest, offscreen, recording listeners on 127.0.0.1, invented keys in memory
**Target Platform**: Windows x64 of record; Linux and macOS build the same code
**Project Type**: desktop program
**Constraints**: loopback only; no key in a text, result or log; never port 1234 in a test
**Scale/Scope**: 1 detection source, 2 callers, 1 page

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Pass: no new tool or platform code |
| II Local-first, offline | Pass: fewer data sent, no new connection, the gates of MG-589 stay |
| III Modular engines | Pass: `mg_core` is untouched and stays free of Qt |
| IV MIDI correctness | Not touched |
| V Proportionate verification | Pass: window tests and detection tests, plant logs named in tasks.md |
| VI Honest claims | Pass: listeners are stand-ins, never a real model |
| VII Privacy | Pass: this is the purpose; no resend, no silent switch |

Re-checked after the design: unchanged.

## Project Structure

```text
include/midigenesis/qt/local_detect.h    pickedServer (options), keyNeeded (result)
src/qt/local_detect.cpp                  key only for pickedServer; the picked address is checked
src/gui/ai_connection.cpp                Connect AI: no key source in the options
src/gui/ai_settings_page.h/.cpp          names the server that needs its key; the button picks it
tests/qt/test_local_detect.cpp           detection rules
tests/gui/test_mg4734_first_look_no_key.cpp   the real window against recording listeners
specs/589-mg-589-local-model-auto-detect/amendments/   note that FR-011 is replaced
```

**Structure Decision**: the rule sits in the detection itself, so that a caller which still hands over a key source can't leak a key.

## Callers of a look for a local server (checked 2026-12-25)

| Place | Kind | Key today | After |
|---|---|---|---|
| Connect AI, Compose with AI (`ai_connection.cpp`, StudioConnectionFlow) | first look | sent | none |
| AI settings page opened, Detect button (`ai_settings_page.cpp`) | first look | sent | none, then one picked look |
| Studio start and reopen | no look (PlainLaunch is refused) | none | none |
| Status line Retry (`ai_connection_wiring.cpp` localCheck) | chosen connection, on a press | sent to the chosen address | same address and key; now read from the window's key store, and tested (FR-007) |
| Provider studio Check status (`provider_studio.cpp`) | chosen connection, on a press | sent to the chosen address | unchanged (FR-007) |

## Complexity Tracking

None.

## Limit of the proof

Compose with AI starts the same flow as Connect AI (one function, `detectLocalModels` with the same options). The window test drives
Connect AI only.
