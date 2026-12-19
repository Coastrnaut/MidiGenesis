# Implementation Plan: Lyric prosody from the brief

**Branch**: `feat/w1-g006-workspace` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

The brief record gets an optional `lyrics` text (written only when set, so existing briefs keep their bytes and hashes). A
Qt-free generator module parses it (syllables, words, lines, leading-apostrophe stress marks) and places one note per
syllable on an eighth-note grid, stressed syllables on the metre's strong slots and unstressed ones off them, each line in
a new bar. The song request carries the lyric (`ComposeRequest::lyrics`, stored in packages only when set); `composeSong`
replaces the lead track's notes in the lyric span with the placement, keeping the composed lead pitches where one sounds.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: brief record (new optional key `lyrics`), song package request (new optional key `lyrics`)

**Testing**: CTest `backlog.cap_0223.ac06_lyric_prosody_from_brief` (mg_core_tests, Qt-free)

**Target Platform**: all; Windows x64 is the record platform

**Project Type**: desktop application with a Qt-free core

**Performance Goals**: none

**Constraints**: Qt-free core; deterministic; without a lyric every brief, request, package and song is byte-identical

**Scale/Scope**: one new header and source; small edits in brief, song request, composer and package; one test

## Constitution Check

- I (Qt-free core): mg_core only. Pass.
- II (offline, deterministic): placement is a pure function of lyric, song and lead notes. Pass.
- III, IV (modules, MIDI correctness): no overlaps; notes inside the song; existing route unchanged without a lyric. Pass.
- V (proportionate verification): one named test over several metres plus refusals and the unchanged route. Pass.
- VI (honest results): stress only from marks, never detected; left-out syllables reported. Pass.
- VII (privacy, provenance): lyric text stays in the brief and package; nothing sent. Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/generators/lyric_prosody.h, src/generators/lyric_prosody.cpp   # parseLyric, strong slots, placeLyric
include/midigenesis/generators/song.h, src/generators/song.cpp                     # ComposeRequest::lyrics, applied last
include/midigenesis/composer/brief.h, src/composer/brief.cpp                       # SongBrief::lyrics, issues, request
src/export/package.cpp                                                             # lyrics stored when set
tests/core_standalone/lyric_prosody_check.cpp, tests/workspace_alternatives.cmake
```

## Complexity Tracking

No violation.
