# Implementation Plan: Every contract option exists in the tool (MG-3727)

**Branch**: `feat/mg-3728-import-fidelity` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

A new `mg_evidence contract-options` command reads the specs folder's contracts, finds `mg_evidence` command lines in
fenced code blocks and compares the options they name with mg_evidence's own command table (`builtinCommands()`), the
single source of its options. A known list keeps frozen historical drift visible without editing gated folders.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_evidence_lib (command table, files, Json)
**Storage**: reads specs/*/contracts/*.md and one text list | **Testing**: CTest `evidence.contract_options_*`
**Target Platform**: Windows, Linux, macOS | **Project Type**: CLI tooling
**Performance Goals**: the whole specs folder in well under a second | **Constraints**: read-only; no Python
**Scale/Scope**: about 90 contracts name mg_evidence today

## Constitution Check

- C++ tooling, no new Python. PASS. - Offline, read-only. PASS. - Qt-free core untouched. PASS.
- Gated spec folders never edited: historical drift goes to the known list. PASS.

## Design

1. `contract_options_commands.cpp`: `contractOptionsCommands()` returns `contract-options` (value options `specs`,
   `known`). It lists `<specs>/*/contracts/*.md` in sorted order; tracks fence state (``` or ~~~); a line whose trimmed
   text starts with `mg_evidence ` (or `$ mg_evidence `) opens a command line; following lines in the block that start
   with a space or tab and do not themselves start with `mg_evidence` extend it.
2. Words after `mg_evidence`: if the first starts with `--`, skip the line (`--help`, `--version`). Else match the
   longest command name among `builtinCommands()` (two words first). No match: finding `unknown command WORD`.
3. Options: each word holding `--` at its start after stripping `[`, `(`, `` ` ``; the name is `[a-z0-9-]+` after `--`.
   Allowed: value, list, flag options, `json`, `help`. Raw commands (`raw` set): counted, not checked.
4. Known list: lines `path<TAB>command<TAB>option<TAB>reason`; `#` comments. Keys match findings exactly
   (option `-` for an unknown command).
5. Result `mg.evidence.contract_options/1`: contracts, lines, raw_lines, findings[], known[], stale[]; text form one line
   per finding. Exit 5 `evidence.validation.contract_option` when an unknown finding exists (the error message lists the
   first ones; the counts are in the message).
6. Registration in commands.cpp; source in tools/evidence/CMakeLists.txt.
7. Tests: `test_contract_options.cpp` (`planted` builds a temp specs folder; `tree` runs on `${PROJECT_SOURCE_DIR}/specs`
   with the real list and expects exit 0).

## Project Structure

```text
tools/evidence/contract_options_commands.cpp, commands.cpp, CMakeLists.txt, contract_options_known.txt
tests/evidence/contract_options/test_contract_options.cpp, tests/evidence/CMakeLists.txt
```

## Complexity Tracking

None.
