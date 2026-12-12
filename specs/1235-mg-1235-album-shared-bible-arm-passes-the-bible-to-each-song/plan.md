# Implementation Plan: Album shared-bible arm passes the bible to each song

**Branch**: `feat/mg-1227-1254-provider-audit` (group G-D) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free composer module realises one album arm over a list of songs: per song it builds a request (with the bible
text and id for the shared-bible arm, without for the no-bible arm), sends it through any provider (a mock in the
evidence), takes the answer as the song's MGL plan (the brief's plan when the answer is empty), applies the bible to the
plan (key, tempo), compiles at the arm seed and hashes the MIDI file. The result lists one record per song.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (composer album types, mgl parser/compiler, midi SMF
writer, ai provider interface and audit request digest) | **Storage**: none | **Testing**: CTest `ai.album_bible_arm`
(mg_core_tests program) | **Target Platform**: Windows x64, Linux, macOS | **Project Type**: library module
**Performance Goals**: two short songs well under a second | **Constraints**: Qt-free, network-free, mock provider only,
no copied music (planted plans are written for the test) | **Scale/Scope**: 1 header, 1 source, 1 test

## Constitution Check

- Qt-free / network-free core: the module is in src/composer, uses only the provider interface. PASS.
- No copied songs, no artist imitation: planted plans are written for the test. PASS.
- Mocks never count as real models: the evidence states the provider is a mock. PASS.
- Historical records preserved: E31 records and steps unchanged. PASS.

## Project Structure

```text
include/midigenesis/composer/album_bible_arm.h
src/composer/album_bible_arm.cpp
tests/ai/album/album.cmake            # CTest ai.album_bible_arm
tests/ai/album/album_bible_arm_check.cpp
tests/CMakeLists.txt                  # include album.cmake
```

## Complexity Tracking

None.
