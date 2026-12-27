# Implementation Plan: a song asked for in a compound metre plays at the asked speed

**Branch**: `fix/compound-tempo` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4204-mg-4204-compound-metre-tempo-in-every-request/spec.md`

## Summary

The number to write goes into the brief's own text, because the brief is in every request. Which text a brief gives is
stored in the brief: a new optional field `tempo_text: 2`, written only for compound metres. Pools, plans and requests
made before this change have no such field and keep their bytes. The post-step gets one remark for a compound chart that
starts at the felt number. No prompt sheet changes.

## Technical Context

**Language/Version**: C++20, CMake 3.25 test scripts

**Primary Dependencies**: none new

**Storage**: `mg.factory.brief/1` gets one optional field; `mg.factory.post/1` gets one optional list

**Testing**: CTest: `core.factory_brief`, `core.factory_prompt`, `cli.factory_compound_tempo` (new), and the existing
factory tests

**Target Platform**: Windows x64 of record; Linux and macOS build the same code

**Project Type**: library, command-line program and desktop window

**Performance Goals**: none; one small file read more per posted reply

**Constraints**: requests, briefs, pools and records outside compound metres stay byte for byte; no sheet change; core
stays free of Qt; nothing contacts a provider

**Scale/Scope**: about 8 source files, 1 new test script, 2 extended core tests, the command-line documentation

## Constitution Check

| Principle | Check |
|---|---|
| I Native toolchains | C++ and CMake only |
| II Local, offline, deterministic | text is a function of the stored brief; no request is sent, resent or switched |
| III Modular engines | the change stays in orchestration and the command line; no edge between modules is added |
| IV Verified MIDI | the MIDI bytes of a posted reply don't change; a test compares their hashes |
| V Proportionate, honest verification | each acceptance criterion has a test on the command line with a planted fault |
| VI Honest measurement | the remark states two numbers; whether models follow the line is left to research |
| VII Provenance, privacy | the version is in the brief hash, the pool hash and the plan hash; the remark holds a hash, not the request |

No violation. Checked again after the design below: unchanged.

## Design

1. **Brief** (`factory_brief`): `FactoryBrief` gets the tempo text version (1 when absent). Making a brief and importing
   a pool set it to 2 when the metre is compound. The stored form writes the field only when it is 2. Reading refuses
   any other stored value. The range check refuses 2 on a metre that isn't compound. One public function says whether a
   metre is compound (den 8, numerator a multiple of 3 from 6 up); the prompt code uses the same one.
2. **Request text** (`factory_prompt`): `briefBlock` writes the longer tempo line for version 2. A function reads the
   asked tempo and metre back from a request text.
3. **X1** (`factory prompt --x1-brief-sha256` without `--sent-brief`): the block is made with version 1, the text the old
   harness sent.
4. **Plan note** (`factory plan`): counts the pool's compound briefs without version 2 and prints one line.
5. **Post-step** (`factory_post`): the asked tempo comes from the options (a re-proof), else the pinned prompt, else
   `request.txt` beside the reply. The speed and the metre of the chart are read from the built song's first tempo and
   metre events, so a map or a tempo line of the first section counts as well. The remark is added to the record before
   it is written, only when it applies.
6. **Re-proof** (`factory_reprove`): gives the archived remark's asked tempo, or "none known" when the archive has none.
7. **Documentation**: `docs/cli/README.md`, sections on briefs and pools, on the plan and on the post-step.

## Project Structure

```text
include/midigenesis/orchestration/factory_brief.h    version field, compound test, count of old texts
include/midigenesis/orchestration/factory_prompt.h   asked tempo read back
include/midigenesis/orchestration/factory_post.h     asked tempo in the options
src/orchestration/factory_brief.cpp
src/orchestration/factory_prompt.cpp
src/orchestration/factory_post.cpp
src/orchestration/factory_reprove.cpp
src/cli/factory_cli.cpp                               X1 text
src/cli/factory_batch_cli.cpp                         plan note
src/cli/factory_post_cli.cpp                          remark lines
docs/cli/README.md
tests/core/test_factory_brief.cpp, tests/core/test_factory_prompt.cpp
tests/cli/factory_compound_tempo.cmake, tests/cli/CMakeLists.txt
```

**Structure Decision**: existing files; no new source file, so a build needs a configure only for the new test entry.

## Complexity Tracking

None.
