# Implementation Plan: `studio album export` keeps files the person changed (MG-4478)

**Branch**: `feat/mg-4721-album-export-safe` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

Before the first write of an `--overwrite` run, `cmdAlbumExport` reads the old `album.export.manifest.json` (`files[]`:
name, sha256), asks MG-4915's shared `mg::notAsWritten(DIR, written, {}, true)` what in DIR is not as written, keeps only
the entries whose name the export is about to write (except the manifest itself), drops those named in `replace_changed`,
and refuses `studio.output.exists` (exit 7) naming the rest. Nothing else changes.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (`mg::notAsWritten`, include/midigenesis/core/written_folder.h, taken from MG-4915 by MG-4721)
**Storage**: files in DIR
**Testing**: `core.r6_studio_album` (tests/cli/studio/album_export/studio_album_export_check.cpp, in process)
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: CLI (`midigenesis_studio`, mg_studio_cli)
**Performance Goals**: one SHA-256 per existing album file; no measurable change
**Constraints**: Qt-free; offline; files the export does not write are never changed
**Scale/Scope**: one function and its schema, one test file

## Constitution Check

- Qt-free core and studio CLI code. PASS
- No new Python, offline. PASS
- Never lose a person's work: the change only adds a refusal. PASS
- Spec Kit with MG id MG-4478, own folder. PASS (ledger bind requested from the lead)

## Design

1. Schema: `"replace_changed": {"type": "string", "maxLength": 4096}` (research R2), CLI `--replace-changed`.
2. In `cmdAlbumExport`, after `checkTargets` and before `manifestPlace`, when `overwrite` is set (dry run included): read
   `DIR/album.export.manifest.json` (missing or unreadable: an empty list); `written` from `files[]`; call
   `notAsWritten(DIR, written, {}, true)`; keep entries whose name is a planned bundle name; drop the ones in
   `replace_changed`; if any remain, fail `studio.output.exists` with the owner wording (research R1).
3. Exit 7 comes from the existing table for `studio.output.exists`.

## Project Structure

```text
src/cli/studio/studio_album_export.cpp
tests/cli/studio/album_export/studio_album_export_check.cpp
```

## Complexity Tracking

None.
