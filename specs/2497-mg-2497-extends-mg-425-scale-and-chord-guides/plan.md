# Implementation Plan: MG-2497 Key source beside the note margin

**Branch**: `feat/spec-ahead-6` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free (mg_core), include/midigenesis/pianoroll/guides.h and src/pianoroll/guides.cpp:

1. `GuideRegion` gains `int keyChangeBar = -1;` (scale regions only): -1 when the region's key is `song.key`, else the stored 0-based `KeyChange::bar` of the change that starts it. `harmonyRegions` (guides.cpp:39-56) carries it through the `keys` vector (a third member next to the tick and key; the initial entry has -1; the "later change at the same position wins" pop keeps the surviving change's bar). The defaulted `operator==` stays correct; existing checks compare fields they set and are unaffected.
2. New `std::string keySourceText(const GuideRegion& r)`: "Key <label>, the song's key" when `keyChangeBar < 0`, else "Key <label>, from the key change at bar <keyChangeBar + 1>"; for `!r.known` the label part is `unknown scale "<scale>"` (the label already holds tonic and scale name; the plan uses `r.label` with the " (unknown scale)" suffix that `describeGuides` uses, giving "Key X lydianx (unknown scale), from the key change at bar 5"; Clarifications Q3 wording is met in substance).
3. `guideLayer` (guides.cpp:79-139): when `settings.scale`, after the region loop, find the scale region containing `vp.tickAtX(0)` (clamped to >= 0) and append one `TextCmd{2, 24, keySourceText(r)}` to the same Label-layer text batch (y 24 is below the key labels at y 0 and the chord labels at y 12). With the scale guide off nothing is added (FR-005; the chord-only draw list is unchanged).
4. `describeGuides` (guides.cpp:159-185) is left unchanged: its exact texts are MG-425's checks (pianoroll_guides_check.cpp:68-79; test_layered_roll_guides.cpp:72 checks a contained sentence). A new `std::string describeKeySource(const std::vector<GuideRegion>& regions, const GuideSettings& settings, Tick at)` returns `keySourceText(region at 'at') + "."` with the scale guide on, "" otherwise.

GUI (src/gui/pianoroll_raster.cpp): `LayeredRollWidget::guideText()` (line 835) appends `" " + describeKeySource(...)` at the same tick when it is not empty, so the accessible description and tooltip gain one sentence, e.g. "Guides: key A minor; no chord. Key A minor, from the key change at bar 4." (test_layered_roll_guides.cpp:72 and test_roll_additions.cpp:275-276 use `contains`, so they still pass).

The paint path (pianoroll_raster.cpp:816) already calls `guideLayer(harmonyRegions(*song_), ...)`, so the pinned line appears in both roll hosts with no new wiring. The keyboard strip sits left of the roll widget, so x = 2 in roll coordinates is "beside the note margin".

## Edit path and song kinds

None: read-only over `Composition::key` and `keyChanges`; covers classic `.mgproj` songs and song-workspace songs alike (both load into the same Composition). No `roll::applyEdit`, `StudioDocument::apply` or workspace commit is involved; no lock applies.

## Technical Context

**Language/Version**: C++20 (mg_core, Qt-free); Qt 6 Widgets unchanged
**Testing**: new mg_core_tests program pianoroll_key_source_check (backlog.r8_224.ac01); regression core.pianoroll_guides; studio roll tests that read guideText
**Constraints**: Qt-free core; deterministic; no song change
**Scale/Scope**: about 2 h

## Constitution Check

- Qt-free core (guides stay in mg_core): PASS
- Non-colour cues (text): PASS
- Stored songs unchanged (read-only): PASS
- No provider, no metric rows, nothing the CHART reads: PASS
Re-check after design: PASS.

## Project Structure

```text
include/midigenesis/pianoroll/guides.h, src/pianoroll/guides.cpp
tests/core_standalone/pianoroll_key_source_check.cpp (new), tests/core_standalone/pianoroll_guides_check.cpp
tests/pianoroll.cmake
```

## Complexity Tracking

None.
