# Implementation Plan: Album hook links (MG-1879)

**Branch**: `feat/w1-g027-album` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free analysis reading: per measured album song, pick up to four hooks (six-note fingerprint figures recurring at
least twice, MG-687 fingerprint, top lines), hold out bible figures, search each hook in the album with the MG-703 album
motif-map detector (three forms, chance baseline), and report a link for every other song with a whole use found above
chance, with source and target places.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (diversity fingerprint, album motif map, time map, JSON)
**Storage**: none | **Testing**: `album_hook_links_check` in mg_core_tests, test `album.hook_links` (tests/composer.cmake)
**Target Platform**: Windows x64 (Linux/macOS dev) | **Project Type**: library
**Performance Goals**: at most 4 hooks per song, one detector run per hook over the album
**Constraints**: Qt-free, offline, seeded, deterministic, canonical JSON | **Scale/Scope**: albums of up to ~20 songs

## Constitution Check

Qt-free core: PASS (mg_core only). Offline/seeded: PASS. No quality claims: the JSON note says similarity against chance
(FR-005). Reuse, not a new matcher: the MG-703 detector is the only search (FR-002). PASS.

## Project Structure

```text
include/midigenesis/analysis/album_hook_links.h
src/analysis/album/album_hook_links.cpp
tests/album/checks/album_hook_links_check.cpp
tests/composer.cmake    # album.hook_links
```

## Phases

Phase 0 [research.md](research.md); Phase 1 [data-model.md](data-model.md), [contracts/album-hook-links.md](contracts/album-hook-links.md),
[quickstart.md](quickstart.md). Post-design constitution check unchanged.

## Plan step (Skill tool, 2026-12-19)

Re-run through `/speckit-plan`: no NEEDS CLARIFICATION; the constitution check passes before and after design (Qt-free
core, offline, seeded, canonical JSON); research.md, data-model.md, contracts and quickstart.md agree with the spec. No
artifact changed.
