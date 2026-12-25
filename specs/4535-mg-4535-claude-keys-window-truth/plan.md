# Implementation Plan: The Claude keys window truth and key-free import output (MG-4535)

**Branch**: `spec/t1-parts` (part M) | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

## Summary

Two word-and-output changes: `KeysPanel::refresh` (src/gui/keys_panel.cpp:130-135) builds its summary from a pure function in mg_core that takes the
ledger, the stop text and now, and says what the ring governs; `studio keys import` drops the `masked` field (src/cli/studio/studio_keys.cpp:308, :390) and
its schema.

## Technical Context

**Language/Version**: C++20. **Dependencies**: none new. **Storage**: none changed.
**Testing**: `backlog.mg_4535.ac01` (claude_key_routes_check, mg_studio_tests, offscreen), `backlog.mg_4535.ac02` (keys_cli_check over the binary with an
isolated credential prefix).
**Constraints**: no key characters in output; no change to caps, keys or sends; translatable strings.

## Constitution Check

- Secrets: fewer key characters out, none in. PASS. Money: no spend path changes. PASS. Qt-free core: the summary function is plain C++ in mg_core. PASS.

## Design

1. `mg::ai::keyRingGovernanceFacts(const KeyRingLedger&, const std::string& stopText, std::chrono::system_clock::time_point now)` in
   include/midigenesis/ai/key_ring.h: returns the facts (combined cap line "for the lanes that use the key ring", "stopped since" or "stops at", empty ring)
   as a small struct; the panel renders it with `tr()` and adds "The studio's own sends use the Claude account key and the budget in Provider studio > Cost
   and budget."
2. Clock seam (new; KeysPanel takes no clock today, src/gui/keys_panel.h:27): the constructor gains an optional `std::function<QDateTime()> now` (default
   `QDateTime::currentDateTime`). The stop date is parsed from `kKeyRingHardStopText` (EST) once. `backlog.mg_4535.ac01` builds the panel with a time before the
   stop ("stops at") and one after it ("stopped since"). `setHardStop` of a session (key_ring.h:211) is not used for the window.
3. `studio keys import`: remove `r["masked"]` and `maskedLast4`; drop `masked` from the JSON schema near :505; the result's `imported` rows hold `line`,
   `label`, `cap_usd`.
4. The keys CLI check scans every `studio keys` command's output and the ledger for any 4-character window of each fixture key (extends :619).

5. Public page: docs/cli/README.md:3889 (the `studio keys import` row) loses "masked last 4 at most"; the command catalog entry is regenerated from the
   command's description; `docs.mg_4535_keys_text` (new, CI docs) checks both.

## Code places (from the spec's gap)

The window: src/gui/keys_panel.cpp:106-136 (summary :130-135), opened from src/gui/provider_studio.cpp:208-221; the date `kKeyRingHardStopText`
(include/midigenesis/ai/key_ring.h:40). The ring's credential source `makeKeyRingCredentialSource` (src/qt/key_ring_vault.cpp:54), called only by tests and
real_validation.cpp:3271 and :6980; `connectCredentialSource` (:63) has no caller. The masked field: src/cli/studio/studio_keys.cpp:308 and :390. Tests: the
masked assertion at tests/cli/studio/keys/keys_cli_check.cpp:559 and the output scan at :619.

## Same place, other ids

MG-872, MG-4060, C32, C34, MG-4554, MG-4558.

## Project Structure

```text
include/midigenesis/ai/key_ring.h, src/ai/provider/key_ring.cpp     governance facts
src/gui/keys_panel.cpp                                                summary sentence
src/cli/studio/studio_keys.cpp                                        masked field removed, schema
tests/gui/claude_key_routes_check.cpp, tests/qt/CMakeLists.txt        keysPanelSaysWhatGoverns, backlog.mg_4535.ac01
tests/cli/studio/keys/keys_cli_check.cpp (+ its CMake)                masked inverted, backlog.mg_4535.ac02
docs/cli/README.md:3889 and the command catalog entry                README row of spec FR-008
src/gui/keys_panel.h                                                  clock seam
```

## Complexity Tracking

None.
