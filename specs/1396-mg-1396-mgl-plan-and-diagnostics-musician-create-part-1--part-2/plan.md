# Implementation Plan: A stated genre in an MGL plan (MG-1396)

**Branch**: `feat/language-lane-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

One optional field `genre` in the plan, with its text form `GENRE <id>`. The semantic check looks it up in the genre
profiles; the compiler writes it to the song's metadata as `mgl.genre`. `midigenesis analyze` gets `--brief FILE` and one
report block.

## Technical Context

**Language/Version**: C++20, Qt-free core. **Dependencies**: none new.

**Constraints**: additive language change in the same revision as MG-1393 (grammar 2, schema 4); one revision for both
keeps the frozen copies and the corpus to one step.

**Testing**: command-line test `mgl.genre.kept_and_checked` (written, run deferred).

**Files**: include/midigenesis/mgl/ast.h; src/mgl (parser, format, ast_json, schema, semantic, compiler, coverage,
grammar_export, diagnostic_registry, diagnostic_census); src/cli/main.cpp; tests/cli/mgl_genre.cmake.

## Constitution Check

| Rule | Result |
|---|---|
| Core stays free of Qt, network and file access | Pass: the brief file is read by the command-line tool |
| Recorded outputs change only with a stated version | Pass: the revision of MG-1393; no MIDI file changes |
| No silent loss | Pass: the statement is listed as recorded, not played |
| No new dependency, no new Python | Pass |

## Research

| Decision | Why | Not chosen |
|---|---|---|
| Metadata key `mgl.genre` | the compiler's other record keys have the same form; projects keep metadata | a new project field, which changes the project format |
| Key only when stated | projects of old plans stay byte-identical | an empty value |
| `--brief` on analyze | the brief is a file of its own | guessing from the `preset` key, which compiled plans do not have |

## Phases

1. Statement, check and record. 2. Analysis. 3. Test and guide.
