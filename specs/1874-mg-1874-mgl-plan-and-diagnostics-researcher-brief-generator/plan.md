# Implementation Plan: Seeded brief generation and automatic grammar validation (MG-1874)

**Branch**: `feat/r7-g049-mgl` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

New tools/evidence/brief_grammar.cpp with two mg_evidence commands registered in tools/evidence/commands.cpp:

- `brief generate --seed HEX64 --k N --grammar-sha256 HEX` prints `mg.brief.generate/1` {grammar_sha256, k, choices
  [{name, digest, index, value}], fields (the F1-F9 text, LF line ends)}; `--out FILE` writes only the field text.
- `brief check --brief FILE [--seed HEX64 --k N]` prints `mg.brief.check/1` {pass, failed [rule ids], applied
  [V1..V8], not_applicable [V7 when no seed], reading_checks_not_run [V9, copying, artist_imitation]}.

Grammar v3's fixed content (F3 block, plans P1-P4, the four lists, the required-roles names) is a constant table in
the file, with grammar v3's sha256 `6ae567c4efb322a88501e477e8ad2abf241af090e38b4fba807fdd59ad0feafb` as the only
accepted hash. The seed rule uses the tool's sha256 (files.h) on the 32 seed bytes plus the ASCII label; the first 16
hex digits are read as a big-endian 64-bit number.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_evidence (cli.h, files.h); no Qt, no network
**Storage**: reads one brief file; `--out` writes one new file
**Testing**: evidence.brief_grammar (tests/evidence/brief/brief_grammar.cmake, exit status only)
**Target Platform**: Windows x64 primary; Linux/macOS dev
**Project Type**: CLI tool
**Constraints**: byte-identical output for the same inputs; offline; the grammar is never edited
**Scale/Scope**: about 250 lines plus one test script

## Constitution Check

- C++ tooling, offline, no provider, no Python. PASS
- No copied music: briefs carry no notes (F9 none). PASS
- New CLI commands: the interface index is regenerated if it lists mg_evidence commands. PASS (tasks)

## Project Structure

```text
tools/evidence/brief_grammar.cpp      the table, generator and checker
tools/evidence/commands.cpp           registration (one line, shared file)
tools/evidence/CMakeLists.txt         source list (one line)
tests/evidence/brief/brief_grammar.cmake  test vector, determinism, refusals, one planted defect per V1-V8
tests/evidence/CMakeLists.txt         registration
```

## Complexity Tracking

None.
