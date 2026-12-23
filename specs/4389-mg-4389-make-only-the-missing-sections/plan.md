# Implementation Plan: Make only the missing sections of a stopped song (MG-4389)

**Branch**: `feat/mg-4389-continue-a-stopped-song` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4389-mg-4389-make-only-the-missing-sections/spec.md`

## Summary

A time stop writes one record into the song's store: request, missing parts, fingerprint of the planned song. `compose DIR --continue BRANCH` reads it, plans the same song again, checks that it is the same, and runs the existing stages for the missing parts only, starting from the
draft instead of an empty plan. Nothing is sent.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); no Qt

**Primary Dependencies**: none new; `exporter::requestToJson` / `requestFromJson` exist (`include/midigenesis/export/package.h:315-316`)

**Storage**: the song's own store: one event with one blob, written in one transaction; no new table

**Testing**: CTest: new check in tests/core_standalone beside time_stop_check.cpp; tests/scripts/compose_cli_check.cpp for the command; tests/core_standalone/full_song_check.cpp with the scripted stand-ins of full_song_mocks.h

**Target Platform**: Windows x64 (record), Linux and macOS (development)

**Project Type**: command line over a Qt-free core

**Performance Goals**: planning the song again takes as long as at the first start; writing takes the share of the missing parts

**Constraints**: a compose without a stop stores the same versions and gives the same answer; no provider

**Scale/Scope**: 2 source files and 1 header changed, 1 small module new, 3 test files, 1 manual page

## Constitution Check

- II, offline core: built-in engines, no Qt, no network. PASS.
- III, safe integrations: nothing is sent; a draft that needs an AI is refused; what an approval must hold is written in contracts/approval.md. PASS.
- V, honest verification: the finished song is compared with one written without a stop; the stop falls on a known part. PASS.
- VI, backward compatibility: songs without a stop unchanged; older programs ignore the event; a folder without the record is refused with the reason. PASS.
- VII, privacy: the record holds what the person typed for this song (title, brief as read, lyrics) and stays in the song folder; it goes into a portable archive with the song, and the page says so. PASS.
- Studio 2.0: draft only, main untouched, one writer, stale drafts refused by the store. PASS.

Checked again after the design: no change.

## Project Structure

### Documentation (this feature)

```text
specs/4389-mg-4389-make-only-the-missing-sections/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/command.md, approval.md
└── checklists/requirements.md, continuing.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/compose_stop.h, src/orchestration/compose_stop.cpp   new: the stop record, stored and read; the comparison of requests
include/midigenesis/orchestration/full_song_workflow.h, src/orchestration/full_song_workflow.cpp   writes the record; continues from a draft with a list of parts
src/cli_ws/ws_cli.cpp                                                                 --continue, its checks and its answer; the line at the stop
docs/cli/README.md                                                                    command, exit codes, what the archive holds
specs/1631-…/amendments/001.md                                                        the additional line of the output (when built)
```

**Structure Decision**: one small module for the record, so that the workflow file does not grow further.

## Complexity Tracking

None.
