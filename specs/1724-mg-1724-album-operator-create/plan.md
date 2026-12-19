# Implementation Plan: Album bible and track list (MG-1724)

**Branch**: `feat/w1-g027-album` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

Extend `studio album create` (src/cli/studio/studio_album_export.cpp) with `--tracks` and `--track-titles`: build the
planned tracks from the bible (keys, tempo band) and commit them with the bible in one album revision; print
`track_list`. Catalogue parameters and output schema extended in the same row.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_studio_cli (album store, catalogue rows) | **Storage**: album
store (one revision) | **Testing**: cmake -P script through midigenesis_ws, test
`backlog.cap_0265.ac01_run_album_bible_track_list_request` (tests/cli/CMakeLists.txt) | **Target Platform**: Windows x64
| **Project Type**: CLI | **Constraints**: offline; output unchanged without the options | **Scale/Scope**: up to 16 tracks

## Constitution Check

Qt-free core untouched (CLI layer only, no Qt). Offline. Transactional: one album revision (FR-001). PASS.

## Project Structure

```text
src/cli/studio/studio_album_export.cpp      # plannedTracks helper, cmdAlbumCreate, catalogue row
tests/cli/studio_album_create_tracks.cmake  # the acceptance script
tests/cli/CMakeLists.txt                    # registration
```

## Phases

Phase 0 [research.md](research.md); Phase 1 [data-model.md](data-model.md), [contracts/album-create-tracks.md](contracts/album-create-tracks.md),
[quickstart.md](quickstart.md). Constitution check unchanged after design.

## Plan step (Skill tool, 2026-12-19)

Re-run through `/speckit-plan`: no NEEDS CLARIFICATION; the constitution check passes before and after design (offline,
no provider, catalogue kept in step). One change to the design: FR-005's "catalogue entry in step" also covers the
checked-in generated outputs read from that entry. They are regenerated with
`cmake -DBUILD=OFF -P cmake/regen_generated.cmake` and committed with the feature:
tests/resources/generated/reference/cli/command-catalog.md, cli-reference.md, scripts/experiments/studio.py (generated
api block: `album_create(..., track_titles=..., tracks=...)`) and tests/resources/generated/reference/interfaces/interface-index.json.
research.md, data-model.md, contracts and quickstart.md otherwise agree with the spec.
