# Implementation Plan: the album's duplicate check shows weak signs as hints (MG-4196)

**Branch**: `fix/album-job-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The MG-746 guard keeps every measurement and threshold. Two changes: (1) the pair verdict is `worth_a_look` when every
flag is a contour flag, and the album verdict follows (flagged, else worth_a_look, else clear); (2) the mask also takes a
prime-form "bent" use: a fragmented occurrence of a bible motif that, aligned with the motif, has every motif note in the
motif's rhythm in its voice line, at least half at the occurrence's transposition and the rest within 2 semitones. The
output becomes `mg.album.duplicates/2` (guard version `mg-4196/1`), each masked entry names its kind, and album findings
give `near_duplicate` only for flagged pairs.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (src/analysis/album, Qt-free); the studio command in mg_studio_cli
**Storage**: none (a report)
**Testing**: CTest: a new `mg_core_tests` program tests/core_standalone/album_dup_hints_check.cpp (library, synthetic songs)
and a studio case in the same program through the in-process studio; the existing guard tests in
tests/r6/autonomy/album_duplicates re-recorded where the output words change
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: library plus command line
**Performance Goals**: the bent check runs only on fragmented prime occurrences of declared motifs (a few per song)
**Constraints**: the guard source names no near-literal mechanism outside comments (r6_album_duplicates.cmake:139-152);
the motif detector, the motif map and the representations are not changed; the e32 evidence files stay as recorded
**Scale/Scope**: about 80 lines in album_duplicates.cpp/.h, 2 lines in album_findings.cpp and album_duplicate_controls.cpp,
one new test, the recorded report and its checksum, the output description, README rows

## Constitution Check

- Qt-free core: src/analysis only. PASS
- Offline, deterministic: no provider; the bent check is a fixed rule. PASS
- Preserve historical fixture hashes or version changes explicitly: the recorded report changes on purpose and is
  re-recorded with its checksum (tests/README.md:90 names that step); the schema version moves to /2. PASS
- No artist imitation, no copied music: synthetic test songs only. PASS
- Tests with planted faults on the user's way: the studio command case and the library case. PASS

## Project Structure

```text
include/midigenesis/analysis/album_duplicates.h   kAlbumDupSchema /2, kAlbumDupVersion mg-4196/1, MaskedSpan.kind, DupPair verdict words
src/analysis/album/album_duplicates.cpp           bent-use mask, pair and album verdict, masked kind in JSON, rule text
src/composer/album_findings.cpp:129               unchanged test `verdict != "flagged"` (now excludes worth_a_look by itself)
src/analysis/album/album_duplicate_controls.cpp   :262 baseline keeps `verdict != "clear"` (pairs without flags); :196/:316 unchanged
src/cli/studio/studio_album_duplicates.cpp:85     output description names mg.album.duplicates/2
tests/core_standalone/album_dup_hints_check.cpp   new test (4 modes)
tests/core/CMakeLists.txt                         registration
tests/fixtures/album_duplicates/album-dup-report.txt and r6_album_duplicates.cmake:322   re-recorded
tests/r6/autonomy/album_duplicates/album_dup_controls.cmake:77  expects /2
docs/cli/README.md                                the command row
```

## Complexity Tracking

| Deviation | Why | Simpler alternative rejected |
|---|---|---|
| The guard checks a found fragment's rhythm itself (MG-746 said the guard keeps no matching code of its own) | FOLLOW HARMONY moves pitches, so the detector only reports fragments; the guard needs to see that the rest of the motif is there in rhythm | changing the motif detector would change its scores and every development metric (AC-4 forbids) |
