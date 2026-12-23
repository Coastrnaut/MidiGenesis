# Implementation Plan: Song clips into a saved Ableton Live set (study)

**Branch**: `feat/mg-3543-ableton-study` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

A study, not a build. The findings (research.md) combine three kinds of evidence, each labelled: public pages,
repository files, and the private file-level prototype of 12 December (read in full, summarized, not committed).
quickstart.md holds the optional five-minute owner trial and the decision rule. data-model.md describes the objects
a later build would handle. Nothing is built; MG-295's exclusion of .als generation stands until the owner decides.

## Technical Context

**Language/Version**: none (documents only).
**Primary Dependencies**: none.
**Storage**: this spec folder only; nothing under docs/ (the docs count is unchanged).
**Testing**: no tests; the study is checked by its checklists (source labels, no tested-Live claim, scope).
**Target Platform**: Windows, Live 12.4 as recorded in docs/guides/professional.md.
**Project Type**: study.
**Constraints**: no product code; no tested-Live claim; no private data committed; no network use needed (public
sources are those the prototype read on 12 December, cited with the date and marked where only a search summary was
seen).
**Scale/Scope**: one template of about 26 MIDI lanes per album; songs of a few thousand notes.

## Constitution Check

- Qt-free core, C++/CMake tooling: untouched now. A later build would sit in the Qt-free export code; the study
  records the open question of reading and writing the compressed set file without a new dependency (owner choice if a
  library is proposed, because of its licence). Pass.
- Offline default: nothing contacts the network; a later build would be offline too. Pass.
- No artist imitation, no copied songs: Ableton's factory sets were read only to learn the file layout; none is
  committed and a build's tests would make their own small sets. Pass.
- DAW rule (Round 8 amendment 001): no manual Ableton step is a gate or required step; the trial is the owner's free
  choice. Pass.
- Research boundary: this is an engineering study of an engineering id; no research claim. Pass.

Post-design re-check: unchanged, pass.

## Project Structure

```text
specs/3543-mg-3543-song-clips-into-live-set/
├── spec.md
├── plan.md
├── research.md        # the study: question, evidence, findings, risks, build sketch, comparison
├── data-model.md      # template set, song copy, lane table, trial file
├── quickstart.md      # optional owner trial and decision rule
├── checklists/
├── tasks.md
└── analysis.md
```

**Structure Decision**: spec folder only; no source tree change.

## Complexity Tracking

None.
