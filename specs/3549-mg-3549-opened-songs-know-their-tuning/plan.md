# Implementation Plan: Opened songs know their low tuning

**Branch**: `feat/b1000-album-app` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

`theory` gets the rule and the change; the places that open a song (song text, workspace import, command line, window) call it once and pass the remark on.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: none new | **Storage**: the existing metadata entry `mgl.low_tuned`

**Testing**: CTest `core.opened_song`; written and compiled, not run in this build phase

**Target Platform**: all | **Constraints**: Qt-free core; song without low notes is byte-identical

## Constitution Check

I Qt-free core: pass. II deterministic: pass. III modules: no new edge. V test first: each case has its counterexample: pass. VI honest results: the person is told: pass. VII privacy: no data: pass.

**Constitution Check, again with `/speckit-plan` on 2026-12-13, after the corrections:** I same code on all platforms, Qt only in the window: pass. II offline, same seed and same input give the same result: pass. III no new edge between modules: pass. IV no note changes; only the allowed range does: pass. V tests were written with a counterexample for each rule, not run in this phase: pass so far, proof at the final test run. VI the person is told in one remark: pass. VII no data leaves the machine, no new source: pass.

## Project Structure

```text
include/midigenesis/theory/low_tuning.h, src/theory/low_tuning.cpp   # rule, setting, synth bass of an opened song
include/midigenesis/core/provenance_rights.h, src/core/provenance_rights.cpp   # "was read from a file"
src/composer/song_text.cpp, src/workspace/legacy_import.cpp, src/cli/main.cpp, src/gui/mainwindow.cpp   # opening
src/arrange/song_from_source.cpp   # a song made from this one keeps the tuning
src/cli/studio/studio_edit.cpp, studio_core.cpp   # studio edit tuning
tests/core_standalone/opened_song_check.cpp, tests/gui/test_develop_idea_task_path.cpp
```

**Structure Decision**: No new file in the product.
