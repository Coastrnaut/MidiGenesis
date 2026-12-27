# Implementation Plan: Replacing a bundle never touches a neighbour (MG-3924)

**Branch**: `feat/r7-g093-export` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Split of**: MG-2119 part e ([plan §e](../2119-mg-2119-exported-midi-or-package-system-persist-part-2-of-2/plan.md))

## Summary

A check of existing behaviour, no product change unless it fails. The bundle replace (src/export/package.cpp, staging
`<safe>.partial-<token>`, old bundle moved to `<safe>.previous-<token>`) touches only folders with its own fresh token, and
bundle_recovery.cpp's previousTokens accepts only `<safe>.previous-<valid token>` that the volume treats as that exact name. Section
clips: sectionClips numbers names whose folder keys collide ("Verse:1 2"), and productionClips refuses an explicit list with two
names of one folder key as `duplicate name`. The new test `bundle_neighbour_check` proves both.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets)
**Primary Dependencies**: mg_core (exporter::exportBundle, BundleOptions::failAfterFile/failAfterSwap/replace;
exporter::sectionClips, clipPreview, ProductionOptions::clips)
**Testing**: mg_core_tests program `bundle_neighbour_check`, registered as `backlog.cap_0502.ac06_replace_keeps_similar_folder`
**Constraints**: offline; Qt-free; writes only under its scratch folder
**Scale/Scope**: one test (~180 lines), registration, one tsv row; product files only on a failure

## Constitution Check

- Qt-free core test, no provider, no spend. Pass.
- Planted fault `touch-neighbour`. Pass.
- Byte identity: no product change planned. Pass.

## Design of the check

1. In `<scratch>/parent`: export song version A as bundle "song" (first export, its BundleResult::files are the fault points).
2. Neighbours, each with two small files (one nested): "song 2", "song.previous-x", "song.partial-x"; "Song" only when creating it
   does not resolve to "song" (fs::equivalent false), else logged "not told apart on this volume".
3. Snapshot every neighbour: sorted relative names and bytes.
4. For each file of 1 and for failAfterSwap: exportBundle(version B, replace = true, the fault): the result fails; the snapshot is
   unchanged; "song" still exists. Then one successful replace: snapshot unchanged.
5. Planted `touch-neighbour`: the test appends a byte to one neighbour file; the snapshot comparison must report it (then restored).
6. Section clips: a song with sections "Verse/1" (bars 1-2) and "Verse:1" (bars 3-4): clipPreview with opt.clips =
   sectionClips(c) lists two different `folder=` values; with opt.clips = {"Verse/1"=1-2, "Verse:1"=3-4} it is refused and the
   message names `duplicate name`.

## Project Structure

```text
tests/core_standalone/bundle_neighbour_check.cpp           # new
tests/core/CMakeLists.txt, core-step-dropped-tests.tsv     # registration
src/export/bundle_recovery.cpp, src/export/production_midi.cpp  # only on a failure
```
