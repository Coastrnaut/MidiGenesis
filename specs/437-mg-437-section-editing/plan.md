# Implementation Plan: MG-437 Section editing

**Branch**: worktree branch (spec dir `437-mg-437-section-editing`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Section edits (move, duplicate, resize, split) are pure functions over a copy of the `Composition`, computed in the
Qt-free `arrange` module (new mg_core module `src/arrange`; the MG-432 timeline module stays a pure read model, enforced
by `core.timeline_readonly`). A preview returns the resulting song, a summary and a
base fingerprint; commit recomputes the same deterministic function on the current song, refuses a fingerprint
mismatch as stale, and the studio applies it through `StudioDocument::apply` as one undo step (the MG-327 workspace
bridge seam: the bridge will call the same `commitSectionEdit` inside one durable revision transaction and compare the
durable revision instead of the fingerprint). The timeline read model is rebuilt from the document after the commit; it
never stores a second score.

- **Core** (Qt-free, new MG_CORE_MODULES entry `arrange`): `include/midigenesis/arrange/section_edit.h`,
  `src/arrange/section_edit.cpp`:
  - `enum class SectionOp { Move, Duplicate, Resize, Split }`, `enum class ContentPolicy { FollowSection, StayInPlace }`
  - `struct SectionEditRequest { SectionOp op; int section; int value; ContentPolicy notes, harmony; }`
  - `struct SectionEditSummary` (counts, notices, section lines before/after) and `struct SectionEditPreview`
    (`baseFingerprint`, `result`, `summary`, `text()`)
  - `tl::songFingerprint` (existing MG-432 SHA-256 of the canonical JSON) is reused
  - `Result<SectionEditPreview> previewSectionEdit(const Composition&, const SectionEditRequest&)`
  - `Status commitSectionEdit(Composition&, const SectionEditRequest&, const std::string& expectedFingerprint)`
  - `std::string sectionEditLabel(const Composition&, const SectionEditRequest&)` (undo label)
- **GUI**: `src/gui/section_edit_panel.{h,cpp}`: `SectionEditPanel(StudioDocument&)`, not docked (the lead docks it).
  Controls: `sectionEditSection`, `sectionEditOperation`, `sectionEditTarget` (move destination), `sectionEditValue`
  (new length or split offset), `sectionEditNotePolicy`, `sectionEditHarmonyPolicy`, `sectionEditPreview`,
  `sectionEditCommit`, `sectionEditSummary` (read-only text). Commit is enabled only for a valid preview whose
  fingerprint still matches; any `changed()` from the document invalidates the preview.

## Technical Context

**Language/Version**: C++20 /W4 /WX (MSVC), Qt 6 Widgets for the panel only
**Primary Dependencies**: existing `mg::Composition`, `TimeMap`, `sha256Hex`, `toJson`; timeline `songFingerprint` (MG-432)
**Storage**: none new. The committed song persists through the existing document save, undo history and recovery
journal; previews are transient.
**Testing**: QtTest-free unit test `tests/core_standalone/section_edit_check.cpp`, core standalone check
`tests/core_standalone/section_edit_check.cpp`, GUI test `tests/gui/test_section_edit_panel.cpp` (RUN_SERIAL)
**Target Platform**: Windows x64
**Performance Goals**: an edit over a 7-track, 5-minute song (about 10^4 notes) previews in well under 100 ms; one
linear pass per policy (no per-note allocation beyond the result copy).
**Constraints**: no schema change; existing fixture hashes unchanged; uniform meter over the affected range.
**Scale/Scope**: four operations, two policies each for notes (incl. track controller events) and harmony (chords and
key changes).

## Algorithm (bar mapping)

Sections are addressed by their index in `Composition::sections` (as in the timeline read model) and must not overlap (else `section.overlap`); the result lists them in start-bar order. Each operation is expressed as a bar
mapping over uniform-length bars (length `L` ticks) from the first affected bar `a` to the end of the song:

- Move section `[s,e)` before boundary `B` (start of section `value`, or end of the last section when
  `value == sections`): if `B < s`, `[s,e)` shifts by `-(s-B)` and `[B,s)` by `+(e-s)`; if `B > e`, `[s,e)` shifts by
  `+(B-e)` and `[e,B)` by `-(e-s)`. `B` inside `[s,e]` is `section.bad_target` (no change).
- Duplicate: material owned by `[s,e)` is copied with offset `+(e-s)` (new note ids, unlocked); material with onset
  bar `>= e` shifts by `+(e-s)`; a section "<label> (copy)" is inserted.
- Resize to `n >= 1` bars, `d = n-(e-s)`: `d > 0` shifts onset bars `>= e` by `+d`; `d < 0` deletes the time
  `[e+d, e)`: material with an onset there is removed, material overlapping it is shortened by the overlap, material with
  onset `>= e` shifts by `d`.
- Split at offset `k` (`0 < k < bars`): sections only.

Ownership is by onset bar (FR-003). `StayInPlace` leaves the corresponding material byte-identical. Section markers
always follow the operation. Locks (FR-006) are evaluated on the computed difference: any locked section whose bars
change, any locked note or chord that moves, shortens or disappears, and any added/removed/changed note or controller
event on a locked track is collected; a non-empty list refuses the edit (`section.locked`). Meter: every meter change at
a bar `> a` must keep `L` (`section.meter_varies`). Tempo changes after tick(`a`) produce a notice and are not moved.

## Constitution Check

- I/II: core code Qt-free and deterministic; panel in the GUI layer only. Pass.
- IV: locks fail closed with a typed error listing the locked items; original song unchanged on refusal. Pass.
- V: tests written first (red-phase log); Release and Qt-free core builds; targeted CTest. Pass.
- VI: preview summary reports exact counts; no quality claims. Pass.
- Studio 2.0: single mutation path (`StudioDocument::apply`, MG-327 seam), stale refusal, no second score. Pass.

## Project Structure

```text
specs/437-mg-437-section-editing/ (plan.md, research.md, data-model.md, contracts/section-edit.md, quickstart.md, tasks.md)
include/midigenesis/arrange/section_edit.h, src/arrange/section_edit.cpp (new)
src/gui/section_edit_panel.{h,cpp} (new, not docked)
tests/core_standalone/section_edit_check.cpp, tests/core_standalone/section_edit_check.cpp, tests/gui/test_section_edit_panel.cpp
tests/CMakeLists.txt, src/CMakeLists.txt (add `arrange` to MG_CORE_MODULES), tests/arrangement.cmake
docs/round3/research/mg-437-section-editing.md, docs/research/sources.json, docs/research/source-register.md,
docs/round3/research/research-review.md (S570)
.autonomy/evidence/MG-437/
```

## Complexity Tracking

None.
