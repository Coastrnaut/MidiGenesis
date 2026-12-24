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
2. The stop date is parsed from `kKeyRingHardStopText` (EST) once; the panel passes `QDateTime::currentDateTime()`; tests pass fixed times.
3. `studio keys import`: remove `r["masked"]` and `maskedLast4`; drop `masked` from the JSON schema near :505; the result's `imported` rows hold `line`,
   `label`, `cap_usd`.
4. The keys CLI check scans every `studio keys` command's output and the ledger for any 4-character window of each fixture key (extends :619).

## Same place, other ids

MG-872, MG-4060, C32, C34, MG-4554, MG-4558.

## Project Structure

```text
include/midigenesis/ai/key_ring.h, src/ai/provider/key_ring.cpp     governance facts
src/gui/keys_panel.cpp                                                summary sentence
src/cli/studio/studio_keys.cpp                                        masked field removed, schema
tests/gui/claude_key_routes_check.cpp, tests/qt/CMakeLists.txt        keysPanelSaysWhatGoverns, backlog.mg_4535.ac01
tests/cli/studio/keys/keys_cli_check.cpp (+ its CMake)                masked inverted, backlog.mg_4535.ac02
docs/guides/ (the Claude keys paragraph)                              promise text
```

## Complexity Tracking

None.
