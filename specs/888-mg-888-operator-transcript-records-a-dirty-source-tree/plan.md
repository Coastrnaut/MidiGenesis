# Implementation Plan: Operator transcript records a dirty source tree instead of failing

**Branch**: `feat/mg-887-893-amend1206b` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)
**Input**: specs/888-mg-888-operator-transcript-records-a-dirty-source-tree/spec.md; scope and acceptance from the
MG-888 entry of docs/lab/engineering/autocreator.md (amendment followups1206b).

## Summary

The build stamps `sourceCommit` as `<sha>-dirty` on a dirty configure (cmake/MidiGenesisBuildProvenance.cmake). The
operator wrapper copies it into the header's build block, and the transcript schema
(docs/lab/engineering/rounds/round6/operator/schema/transcript.schema.json) only allows `^[0-9a-f]{7,64}$`, so
`op verify --schema` reports `schema_invalid` and the transcript tests fail. Fix: the schema accepts the `-dirty`
suffix; the wrapper adds `source_dirty` (true/false/null) per program and records `unknown` as null; the guide
documents both; a new CTest plants a dirty build value and checks the record, so the tests no longer depend on the
developer's working tree.

## Technical Context

**Language/Version**: Python 3 standard library (`python -I`, scripts/experiments/studio.py, the operator wrapper),
CMake script tests.
**Primary Dependencies**: the operator wrapper (MG-729/MG-737/MG-740), the transcript schema, the studio hosts'
`version` output.
**Storage**: session folders under the test's scratch directory.
**Testing**: `governance.r6_operator_transcript_schema|chain|redaction` (unchanged expectations) and new
`governance.r6_operator_transcript_dirty` (cmake -P).
**Target Platform**: Windows x64.
**Project Type**: experiment and paper-evidence pipeline (scripts/experiments/, the only allowed Python).
**Performance Goals**: none beyond today's test time.
**Constraints**: no C++ or build-stamp change; transcripts recorded before stay verifiable; transcript schema id
`mg.r6.operator.transcript/1` unchanged (additive optional field).
**Scale/Scope**: one wrapper function, one schema property, one guide paragraph, one test file and its registration.

## Constitution Check

- Python only in scripts/experiments/ (CLAUDE.md, owner 2026-12-05): the change sits in studio.py; the test is CMake. PASS
- Honesty / no silent defaults: the dirty state is explicit, never dropped or defaulted (FR-006). PASS
- Historical evidence preserved: old transcripts verify (optional field). PASS
- Offline: no provider involvement. PASS
- Test-first: the dirty test is written first and fails on the current wrapper (schema_invalid). PASS

## Design

1. `scripts/experiments/studio.py` `version_records`: `commit = doc.get("sourceCommit")`; `None` or `"unknown"` ->
   `source_commit: null, source_dirty: null`; ends with `-dirty` -> kept, `source_dirty: true`; else `false`.
2. Schema `build` item: `source_commit` pattern `^[0-9a-f]{7,64}(-dirty)?$`; new optional property `source_dirty`
   type `["boolean", "null"]`; not in `required`.
3. `docs/lab/engineering/rounds/round6/operator/op-cli.md`: header row names `source_dirty` and the suffix meaning.
4. `tests/r6/operator/transcript/transcript_dirty.cmake`: records a session, rewrites the header's first program to
   a dirty commit (`<sha>-dirty`, `source_dirty: true`) with the hash chain re-linked, and checks `op verify --chain
   --schema` gives `verified`; a clean variant (`source_dirty: false`) verifies; a broken form (`<sha>-modified`) gives
   `schema_invalid` naming `source_commit`; a fresh session records `source_dirty` equal to whether its build's commit
   ends in `-dirty`. Registered in transcript.cmake's loop (`dirty`).
5. `tests/r6/operator/replay/replay_identity.cmake` (MG-740's test): its plant regex accepts the suffix, so it also runs
   on a dirty configure (one-line change, noted for slot 8).
6. Operator wrapper version string notes MG-888.

## Project Structure

Files touched: scripts/experiments/studio.py, docs/lab/engineering/rounds/round6/operator/schema/transcript.schema.json,
docs/lab/engineering/rounds/round6/operator/op-cli.md, tests/r6/operator/transcript/transcript.cmake,
tests/r6/operator/transcript/transcript_dirty.cmake (new), tests/r6/operator/replay/replay_identity.cmake.

## Complexity Tracking

None.
