# Implementation Plan: MG-3349 A variant's difference shows timing, contour and accompaniment changes apart

**Branch**: `spec/mg-3349-difference-apart` (spec ahead) | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

## Summary

`VariantJobService::difference` gains three counts (melody timing, melody contour, accompaniment) and a flag for "the song has a melody track", computed from the stored candidate and its base, like the existing bar range. The variant panel adds them after its existing Difference text and spoken description. Nothing stored changes.

## Technical Context

**Language/Version**: C++20; core part Qt-free (src/orchestration), GUI part Qt 6 Widgets
**Primary Dependencies**: `VariantDifference` (include/midigenesis/orchestration/variant_jobs.h:157-160); `VariantJobService::difference` (src/orchestration/variants/variant_jobs.cpp:781-814: it already loads the candidate score `cand`, the base score `baseScore` and the patch); `NotePatch`/`NoteModify` (include/midigenesis/orchestration/result_ingestion.h:68-79); `TrackRole::Lead` (include/midigenesis/core/score.h:43-45); the panel's Difference cell (src/gui/variant_generation_panel.cpp:463-479).
**Testing**: tests/gui/test_variant_generation_panel.cpp (studio test on mg_studio_tests, existing case `duplicatesAndDifference` at 380-415) gains a case with five planted stored variants; a planted copy under `MG_TEST_PLANT=split-from-total`. A core check in the same test calls `difference` directly for the numbers.
**Constraints**: the existing text "+A -R ~M notes, bars F-T" stays byte-identical at the start of the cell; stored records, evaluation counts and MG-1072 keys unchanged; core stays Qt-free.
**Scale/Scope**: about 2 h.

## Design

1. **Counts** (in `difference`, after the bar range):
   - Classify each touched note by the role of its track in the candidate (removed notes: in the base). Melody = role Lead; accompaniment = any other role. `hasMelody` = the candidate has at least one Lead track.
   - For each `patch.modify` entry, find the note by id in `cand` and in `baseScore` and compare the values (not the presence of the optional fields: a provider reply may repeat an unchanged value, result_ingestion.cpp:505). Melody note: start or duration differ → timing += 1; pitch differs → contour += 1. Accompaniment note: accompaniment += 1 if any value differs.
   - `patch.add` and `patch.remove` on accompaniment tracks: accompaniment += 1 each; on melody tracks: no split count (spec Edge Cases).
   - New fields: `std::size_t melodyTiming = 0, melodyContour = 0, melodyBoth = 0, accompaniment = 0; bool hasMelody = false;` (melodyBoth = melody notes counted in both timing and contour, see 3).
2. **Text** (panel): after the existing `diffText`, `"; melody: timing %1, contour %2; accompaniment %3"`, with " (a note can count in both)" after the contour number when one note is in both; without a melody track `"; no melody track; accompaniment %1"`. The spoken description adds `"; melody: %1 timing changes, %2 contour changes; accompaniment: %3 notes"` (or "no melody track; accompaniment: %1 notes"). The "difference unavailable" path is unchanged.
3. **Both-count note**: the "can count in both" remark is shown only when at least one melody note changed both pitch and timing; the service returns `melodyBoth` (count) for that.
4. **Planted copy** (test only): the test computes the expected split from the changed total (all timing) and asserts the panel shows it; this must fail, proving the test reads the split, not the total.

## Constitution Check

- I/II: core change is Qt-free and offline; the panel stays a reader. PASS
- V: each scenario has a planted variant; the planted copy fails. PASS
- VI/VII: no stored record or frozen hash changes; the existing text is byte-identical. PASS

## Project Structure

```text
include/midigenesis/orchestration/variant_jobs.h
src/orchestration/variants/variant_jobs.cpp
src/gui/variant_generation_panel.cpp, src/gui/variant_generation_panel.h (header comment)
tests/gui/test_variant_generation_panel.cpp
```

## Interfaces

No contracts folder: `VariantDifference` has one reader, the variant panel (no CLI or MCP command calls `VariantJobService::difference` at 5a4c65af3e), and the shown text is given word for word in the spec. The ledger name runs only the new slot: `backlog.mg3349.ac01_difference_split` = `mg_studio_tests test_variant_generation_panel differenceSplit` (the runner takes a function name, as tests/qt/CMakeLists.txt:954 does).

## Complexity Tracking

None.
