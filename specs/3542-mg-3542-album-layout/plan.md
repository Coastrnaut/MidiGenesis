# Implementation Plan: Album layout

**Branch**: `feat/b1000-midi-export` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

One command exports several songs with one layout; the album document can carry the layout.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: the files named in the contract

**Testing**: CTest: `cli.lanes.album`, `core.album_lane_layout`; written and compiled, not run in this build phase

**Target Platform**: all; Windows x64 is the record platform

**Project Type**: desktop application with command lines

**Performance Goals**: an export of a 10,000-note song stays well under a second on the record platform

**Constraints**: default exports byte-identical; Qt-free core; no network

**Scale/Scope**: up to 64 lanes and 256 parts

## Constitution Check

- I (native toolchains, Qt-free core): core code uses no Qt. Pass.
- II (offline, deterministic): no network, no clock in any output. Pass.
- III, IV (modules, MIDI correctness): the written files are read back by the independent reader. Pass.
- V (test first): each test has a planted or refused case; running them is left to the final test run. Pass.
- VI (honest results): nothing is claimed about a DAW, a notation program or a device. Pass.
- VII (privacy, provenance): no new data is stored or sent. Pass.

Re-checked after design: no violation.

## Project Structure

```text
src/cli/lanes_cli.cpp                                                    # lanes album
include/midigenesis/composer/album.h, src/composer/album.cpp             # optional field
src/cli/studio/studio_album_export.cpp                                   # album commands
```

**Structure Decision**: small files beside the existing exporters; the commands have their own source file.

## Complexity Tracking

No violation.
