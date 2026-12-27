# Implementation Plan: MG-2531 Excluded-bar listing for the payload preview

**Branch**: `feat/r7-g009-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free listing of the bars a scoped payload does not carry: the song's bars outside the selection, private tracks of the
selection and private regions of the selected tracks, with one plain text line for the preview, plus a cross-check of a listing
against the context bytes and the song's bar count. It reuses the scoped context's own bar count and track references
(exposed, not copied) so the listing cannot use other bars or other names than the context. Nothing in the context or its
bytes changes.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (ai consent: context_scope), no Qt, no network
**Storage**: none | **Testing**: CTest `backlog.mg2531.ac01` on mg_core_tests
**Target Platform**: Windows x64 (Linux/macOS CI) | **Project Type**: library
**Constraints**: context bytes, payload digest, MG-2480 rows and goldens unchanged; no provider, no key
**Scale/Scope**: 1 new header, 1 new source, 2 small exposures in context_scope, 1 test

## Constitution Check

- Qt-free core: new files in src/ai/consent (mg_core). PASS
- Offline, privacy: a local listing; it holds bar numbers and the track references the context already uses, never notes or
  metadata. PASS
- Consent before the first call, no silent fallback: nothing is sent; the listing is shown before consent. PASS
- Historical outputs: the context builder's bytes are unchanged (the exposures call the same internal code). PASS
- GUI split: the dialog display is slot 8's (src/gui); reported as a split. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

```text
include/midigenesis/ai/excluded_bars.h        ExcludedBarRow, ExcludedBarListing, excludedBars(), checkExcludedBars(), excludedBarsText()
src/ai/consent/excluded_bars.cpp              implementation
include/midigenesis/ai/context_scope.h        + contextSongBars(), contextTrackRefs() (the builder's own helpers, exposed)
src/ai/consent/context_scope.cpp              the two exposures delegate to the existing helpers
tests/ai/privacy/mg2531_excluded_bars_check.cpp
tests/privacy_provider_r7.cmake               registers backlog.mg2531.ac01
tests/governance/gate_core_step/core-step-dropped-tests.tsv   sorted row
```

## Complexity Tracking

None.
