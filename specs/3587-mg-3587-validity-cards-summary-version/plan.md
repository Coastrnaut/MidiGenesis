# Implementation Plan: New validity cards and summary version, held by a read-only check

**Branch**: `feat/mg-3587-validity-cards-version` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

`tests/evidence/mg3587_validity_cards/mg3587_validity_cards.cmake` holds the four facts of the new version without
changing a file (FR-001..FR-005). A planted mode copies the governed files into the build tree, plants one fault per
case and expects each to fail naming its hold (FR-006). The two tests are registered in `tests/evidence/CMakeLists.txt`
inside `if(TARGET midigenesis_ws)` (label evidence, judged by exit code).

## Technical Context

**Language**: CMake 3.25 script, git, the studio CLI `midigenesis_ws` (renderer) | **Testing**: CTest | **Storage**: none
**Constraints**: no Python; read-only; LF-normalised comparisons; string comparison only for hold 3; QT_QPA_PLATFORM=offscreen
**Scale**: 1 script, 1 registration, 134 card files compared | **Unknowns**: none (see research.md)

## Constitution Check

| Principle | Plan |
|---|---|
| I. Qt-free core | test-only; the renderer is the existing Qt studio CLI; mg_core untouched; registered only when that target exists |
| V. Honest verification | each hold has a planted fault; a missing renderer or missing history fails, never skips |
| Frozen records | read only; the kept version is compared with git at 2f8f8241e |
| Research owns numbers | nothing recomputed: the shipped renderer renders, the check compares text |

Gate: pass (re-checked after design: pass).

## Design

- Inputs: `-DROOT` (repository, for git) `-DGIT -DSTUDIO -DWORK [-DMODE=check|planted] [-DDATA=<root of the data, default ROOT>]`.
  Paths under DATA: `docs/lab/engineering/rounds/round6/results/validity/`, `.../validity-summary.md`,
  `tests/resources/generated/engineering/rounds/round6/metric-cards/`.
- Hold 1 (FR-002), run first: for every `files[]` item, the file exists under DATA and its LF sha256 equals `sha256`;
  the set of top-level `*.json` in the validity folder other than `index.json` equals the set of listed files.
- Hold 0 (FR-001): run `STUDIO studio metrics card --all --results <listed files joined by ","> --markdown WORK/render --overwrite --json`
  with the working directory DATA; then every `*.md` under the rendering equals the committed page (LF) and the two
  name sets are equal.
- Hold 2 (FR-003): `git cat-file -e 2f8f8241e^{commit}` (else "history missing"); `git show 2f8f8241e:<path>` for the two
  files; each equals DATA's file as LF text.
- Hold 3 (FR-004): parse the summary's three tables (rows starting `| \``); split cells on ` | `; skip a row of dashes;
  the field "relation X" is `relations["X"]` on the metric's entry in the cited file, any other field is the entry's
  key; the verdict and source result compare as text. A redundancy row (cluster, metrics, file, source) needs each listed
  metric to have an entry with a `redundancy` key in the cited file. E41's row standing (the outcome cell after "contrary, ") equals the
  index's E41 `standing`; the counts line yields "failing N" and "untested N", and the string "untested U, failing F"
  must occur in `version.json`'s `superseded_by`.
- Planted (FR-006): copy the three governed paths into WORK/planted/<case>/, plant, run check mode with DATA there, and
  expect a failure naming the hold: `cards` (a card page number edited), `index_files` (an unlisted `E-99.json`;
  a listed file removed), `previous_version` (version.json edited), `summary` (a verdict changed; the untested count
  changed). The kept-version and git checks still read ROOT's git.

## Project Structure

```text
tests/evidence/mg3587_validity_cards/mg3587_validity_cards.cmake   # NEW
tests/evidence/CMakeLists.txt                                      # registration
```
