# Implementation Plan: Origin records for references and licence labels in the ledger (MG-2151)

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

mg_ledger (tools/ledger, Qt-free, no mg_core) gains an optional top-level ledger block `references` and one command
`reference` with sub-commands `add`, `relabel` and `list`.

1. **New tools/ledger/references.h / references.cpp** (added to `mg_ledger_lib` in tools/ledger/CMakeLists.txt after archive.cpp):
   - `std::vector<std::string> referenceViolations(const Value& doc)`: empty when the doc has no `references` key; else one
     message per reference or label whose origin is missing or has an empty or malformed field, naming the reference id,
     the label index and the field (`obtained_from`, `obtained_on`, `recorded_by`, `licence_source`).
   - `int cmdReference(const Paths&, const std::vector<std::string>& rest)`: parses `add`, `relabel`, `list` (spec
     Clarifications), checks every rule BEFORE loading for write (missing field, date form via a strict YYYY-MM-DD with a
     real calendar day, forbidden values case-insensitive "out/r6-holdout", "holdout-backup", "MidiGenesis-out",
     "chart2/lock", duplicate id, unknown id); a refusal prints the code and reason on stderr, exits 2 and never calls
     saveLedger, so the ledger file is byte-identical. On success `loadLedger` → append → `saveLedger` (byte-faithful
     writer, keeps key order and line endings).
2. **tools/ledger/validate.cpp**: after the `path_repins` block (~439), when `d_.find("references")`, append
   `referenceViolations(d_)` messages. Ledgers without the key take the old route: identical output.
3. **tools/ledger/main.cpp**: add "reference" to `kCommands` (~362); in `writesLedger` (~211) return true for
   `reference add` and `reference relabel` (not `list`), so the ledger lock is taken; dispatch in `runCommand`.

Stored shape (one entry):
```json
{"id": "REF-0001", "kind": "dataset", "title": "...",
 "labels": [{"licence": "CC-BY-4.0", "origin": {"obtained_from": "...", "obtained_on": "2026-12-18",
             "recorded_by": "agent:engineering", "licence_source": "..."}}]}
```
The current label is the last; relabel appends (FR-006).

Test: tests/ledger_cpp/references.cmake (cmake -P driver), registered in tests/ledger_cpp/CMakeLists.txt as
`backlog.cap_0519.ac01_record_origin_datasheet_reference_li` with PASS_REGULAR_EXPRESSION "references.cmake: all reference
checks behave", labels governance;ledger_cpp. It copies a small fixture ledger (tests/ledger_cpp/fixtures, an existing
minimal one) into SCRATCH with a fresh `git init`, then: a complete `add` exits 0 and `list --json` shows it; each of the 5
incomplete forms (no origin flags at all, then each of the 4 fields empty) plus a bad date and a forbidden value exit 2 with
the named code and the file hash unchanged; a duplicate id is refused; `relabel` keeps both labels; a planted ledger with a
label missing `recorded_by` makes `validate` fail naming REF id and field; the fixture without `references` gives the same
`validate` output and exit code as before the change (compared with the recorded expected output of the validate case set).

No split (no GUI).

## Technical Context

**Language/Version**: C++20 (portable, no platform branches)

**Primary Dependencies**: mg_ledger_lib (ordered JSON Value, loadLedger/saveLedger, ledger lock), mg_platform

**Storage**: `.autonomy/ledger.json`, new optional `references` block

**Testing**: `^backlog\.cap_0519\.`; rerun `^governance\.r6_ledger_cpp_`

**Target Platform**: Windows x64 record; Linux, macOS

**Project Type**: CLI tool

**Performance Goals**: linear in references

**Constraints**: byte-identical save and validate output for ledgers without references; refusals write nothing; never record forbidden paths

**Scale/Scope**: 2 new sources, 3 edited sources, 1 test driver, 1 CMake edit

## Constitution Check

- Tooling in C++/CMake, no Python. PASS.
- Old route kept: a missing `references` block changes nothing. PASS.
- Holdout and forbidden folders never recorded or opened. PASS.
- The lead's single ledger-writer rule is unchanged (the command takes the ledger lock). PASS.

Re-check after design: PASS.

## Project Structure

```text
tools/ledger/references.h
tools/ledger/references.cpp
tools/ledger/validate.cpp
tools/ledger/main.cpp
tools/ledger/CMakeLists.txt
tests/ledger_cpp/references.cmake
tests/ledger_cpp/CMakeLists.txt
```

## Complexity Tracking

None.
