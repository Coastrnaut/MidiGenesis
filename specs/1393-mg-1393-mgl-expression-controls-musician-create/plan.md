# Implementation Plan: Pressure and MPE in an MGL plan (MG-1393)

**Branch**: `feat/language-lane-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The song model and the MIDI writer already carry both kinds of pressure. This feature adds one patch operation,
`pressure`, with an optional key, to the plan structure, its text and JSON forms, the checks and the patch step. MPE then
needs no statement of its own. One small analysis function counts the events and finds MPE zones; `analyze` prints it.

## Technical Context

**Language/Version**: C++20, Qt-free core. **Dependencies**: none new.

**Constraints**: additive language change only: `PRESSURE` is a word known by its place, not a reserved keyword. The
grammar revision goes from 1 to 2 and the schema revision from 3 to 4 by the procedure in
docs/mgl/grammar/versioning.md. MG-1396 (`GENRE`) is added in the same revision, so both statements get one revision.

**Testing**: core program `backlog.cap_0103.ac01_express_pressure_mpe_mgl` (written, run deferred).

**Files**: src/mgl (ast_json, parser, format, patch, schema, grammar_export, coverage), new
include/midigenesis/analysis/expression_report.h and src/analysis/expression_report.cpp, src/cli/main.cpp, generated
files under docs/mgl, MGL guide, version corpus document for schema revision 4.

## Constitution Check

| Rule | Result |
|---|---|
| Core stays free of Qt, network and file access | Pass |
| One score model | Pass: the existing control events are used |
| Recorded outputs change only with a stated version | Pass: schema, grammar and model reference follow their revision rule |
| No new dependency, no new Python | Pass |

## Research

| Decision | Why | Not chosen |
|---|---|---|
| One operation with an optional key | same order as `NOTE key AT`; one place to check | two operations |
| Word known by its place | plans that use PRESSURE as a name stay valid | a reserved keyword, which is a breaking change |
| MPE as zone track plus voice tracks | a track has one channel in the song model, and the file stays readable | an MPE flag that splits a track into channels at export |
| Zone found from registered parameter 6 (controllers 101, 100, 6) | this is how receivers find it | guessing from channel use |

## Phases

1. Plan operation and its checks. 2. Analysis. 3. Revision, generated files, guide, corpus document. 4. Tests.
