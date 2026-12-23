# Implementation Plan: Song and album guide, reading which section failed (MG-2608)

**Branch**: `feat/r7-g146-album` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

One paragraph in the MG-640 part of `docs/guides/ai-composer.md` (stage S4 Measure), between the markers
`<!-- mg2608:start -->` and `<!-- mg2608:end -->`, explains how to read the structure part of `midigenesis adherence`.
A new CMake script test `backlog.r8_335.ac01` (`tests/docs/song_album_sections/song_album_sections.cmake`) generates a
song, runs the real adherence command against a brief that fails section 1's bar count and excludes the bass role the song has,
checks the guide's field names against the real report, finds the failing section the guide's way, checks the four
role statements and rejects the planted guide without the marked text. No product code.

## Technical Context

**Language/Version**: CMake script (3.25, `string(JSON)`), Markdown | **Primary Dependencies**: `midigenesis` (generate, adherence)
**Storage**: build-tree work folder | **Testing**: CTest | **Target Platform**: all three platforms
**Project Type**: docs + test | **Performance Goals**: under 60 s | **Constraints**: offline, no regular expression a reader must know
**Scale/Scope**: one paragraph, one test

## Constitution Check

- Tooling in C++/CMake: a cmake -P script, no Python. Pass.
- Offline: generate and adherence run locally. Pass.
- No quality claims in the guide (MG-640 rule). Pass.
- Docs count limit: no new doc file. Pass.

## Project Structure

```text
docs/guides/ai-composer.md                                   # marked paragraph in S4 Measure
tests/docs/song_album_sections/song_album_sections.cmake      # the test script
tests/song_album_guide.cmake                                  # registers backlog.r8_335.ac01 beside the MG-640 tests
```

**Structure Decision**: register beside the MG-640 guide tests, gated on the `midigenesis` target only.

## Complexity Tracking

None.
