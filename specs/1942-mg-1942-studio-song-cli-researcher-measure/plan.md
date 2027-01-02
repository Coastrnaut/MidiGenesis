# Implementation Plan: One song, one score fingerprint, as MusicXML and as MIDI (MG-1942)

**Branch**: `feat/small-4-0102` | **Date**: 2027-01-02 | **Spec**: [spec.md](spec.md)

## Summary

`studio export` writes `revision.score_hash` in the answer and the manifest of every form (`revisionJson`,
`src/cli/studio/studio_album_export.cpp`). This feature adds the test.

## Technical Context

CMake script test on `midigenesis_studio_core`. No product change, stored data or risk area: no research.md, data-model.md or contracts.

## Constitution Check

V (honest verification): not run yet; the log of the first green run is named when it exists. Others untouched. Pass.

## What proves each requirement

| Requirement | Test | Where |
|---|---|---|
| FR-001 to FR-003, SC-002 | `cli.fingerprint_xml_midi` | `tests/cli/studio/export/fingerprint_xml_midi.cmake`, songs `pop.mgl` and `rock.mgl` |

Not covered: two exports of a stored song with a change in between; the musical content of the two files.

## Project Structure

Registered in `tests/cli/CMakeLists.txt`.
