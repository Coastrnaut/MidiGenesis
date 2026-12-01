# MG-437 Section editing: evidence

This was a worktree agent run on 2026-11-30, on top of main c9b8f55, which contains the MG-432..MG-436 timeline module.

## Red phase and builds

- `red-phase-build.log`: `section_edit_check` failed to link with LNK2019 (`previewSectionEdit`, `commitSectionEdit`, `SectionEditPreview::text`). The test and the header were written first. The `arrange` module was not yet an `MG_CORE_MODULES` entry.
- `configure.log` and `build-release.log`: the full Release build (/W4 /WX) had 0 warnings and 0 errors.
- `build-release-panel-fix.log`: a rebuild of the two MG-437 targets after the panel fix described below.

## Targeted tests

`ctest-release-targeted.log` shows 78/78 passing:

- `core.section_edit` (Qt-free) covers:
  - every operation and policy against a per-item bar-arithmetic oracle
  - preview equal to commit, compared on the canonical JSON
  - exact undo through `UndoHistory`, and the preview never changing its input
  - determinism
  - every lock kind refused with the song unchanged:
    - a locked section that is moved, resized, split or shifted
    - a locked note
    - a locked chord, including one that would be shortened
    - a locked track whose notes would shift, or that would receive copies
    - the markers-only policy allowed with a locked track
    - more than 20 locked items reported as "... and N more"
  - refusals for a stale preview, overlapping sections, a meter change (refused when content follows, allowed for markers only) and bad index, target, size or split
  - the tempo notice
  - a 10,533-note duplicate preview, measured at 6.04 ms on this machine (assert: under 1 s)
- `test_section_edit_panel` (offscreen):
  - the MG-529 naming scan reports no defects
  - by keyboard: choose a section and destination, Preview (Space), then Commit (Space); the committed song equals the core preview, adds exactly one undo step, and undo restores the song
  - a document change invalidates the preview
  - a locked refusal names the track, keeps Commit disabled and leaves the song unchanged
  - a split through the bars field
- Regression: the `core.timeline_*` suites including `core.timeline_readonly` (the new code is in `src/arrange`, so the timeline stays a pure read model), `test_timeline_view`, `test_core_model`, `test_edit`, `regression.*`, `oracle.*`, `governance.architecture`, and all `ux.*`, `docs.*` and research tests.

## Core preset

`core-configure.log`, `core-build-debug.log` and `ctest-core-debug.log` cover the Qt-free core preset, running `core.section_edit` and `core.timeline_*`.

## Other checks

- `arch-check.log`: clean. `src/arrange` and `include/midigenesis/arrange` were added to the `core` layer in docs/architecture/dependency-rules.json, so the Qt-free and network-free rules apply to them.
- `research-check.log`: S570 was added; the research and research-review checks are clean.
- `ux-capability-check.log`: 11 capability-map rows were added for the undocked panel controls.

## Fixes found by the tests (made before the logs above)

- The first panel run flagged three names ending in "edit" (MG-529 `name.role`). They were renamed.
- The panel test computed the undo depth by undoing and redoing after the preview. That changes the document, which correctly invalidates the preview. The test now measures depth before previewing and reads the status before measuring.

## Spec Kit and checklists

- The analysis found 0 critical and 0 high issues.
- Converge appended one task, T020 (low: data-model field names), and it was completed.
- Checklists are left unchecked for the lead: requirements.md 0/16 and section-editing.md 0/27.

## Limitations and seams

- The panel is not docked (the lead hosts it).
- The commit goes through `StudioDocument::apply` (the MG-327 seam).
- Tempo changes stay at their absolute ticks.
- Partial-bar edits and drag gestures are non-goals.
- No listening or user evidence is claimed.
