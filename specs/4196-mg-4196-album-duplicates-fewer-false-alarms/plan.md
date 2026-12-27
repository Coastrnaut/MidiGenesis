# Implementation Plan: the album's duplicate check shows weak signs as hints (MG-4196)

**Branch**: `fix/album-job-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The MG-746 guard keeps every measurement, threshold and stored word. Lead ruling 2026-12-22: `verdict` stays as stored
today; (1) a new pair field `level` is `worth_a_look` when every flag is a contour flag, and the album gets `level` when
all its flagged pairs are worth a look; (2) the mask also takes a prime-form "bent" use (data-model.md). The new keys and
`detector.hints_version` `mg-4196/1` are written only when they apply, so every other report keeps its bytes. Album
findings word a worth-a-look pair as a hint.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (src/analysis/album, Qt-free); the studio command in mg_studio_cli
**Storage**: none (a report)
**Testing**: CTest: a new `mg_core_tests` program tests/core_standalone/album_dup_hints_check.cpp (library, synthetic songs)
and a studio case in the same program through the in-process studio; the existing guard tests in
tests/r6/autonomy/album_duplicates stay: the recorded guard report and its checksum stay as they are
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: library plus command line
**Performance Goals**: the bent check runs only on fragmented prime occurrences of declared motifs (a few per song)
**Constraints**: the guard source names no near-literal mechanism outside comments (r6_album_duplicates.cmake:139-152);
the motif detector, the motif map and the representations are not changed; `verdict` keeps its meaning (E31 registered,
tools/evidence/entries/e31.cpp not touched); recorded results and the recorded guard report keep their bytes. The
recorded E31 and E32 results of spec User Story 4 scenario 2 are tests/evidence/entries/e31 and tests/evidence/entries/e32
(moved here from the spec on 2026-12-25)
**Scale/Scope**: about 80 lines in album_duplicates.cpp/.h, 2 lines in album_findings.cpp and album_duplicate_controls.cpp,
one new test, the output description, README rows

## Constitution Check

- Qt-free core: src/analysis only. PASS
- Offline, deterministic: no provider; the bent check is a fixed rule. PASS
- Preserve historical fixture hashes or version changes explicitly: the recorded report keeps its bytes; new keys only
  when they apply, named by `hints_version`. PASS
- No artist imitation, no copied music: synthetic test songs only. PASS
- Tests with planted faults on the user's way: the studio command case and the library case. PASS

## Project Structure

```text
include/midigenesis/analysis/album_duplicates.h   kAlbumDupHintsVersion, DupPair.level, AlbumDupReport.level, MaskedSpan.kind
src/analysis/album/album_duplicates.cpp           bent-use mask, levels, JSON keys only when they apply
src/composer/album_findings.cpp:129               worth-a-look statement (kind and count unchanged)
src/cli/studio/studio_album_duplicates.cpp        output description names level and hints_version
tests/core_standalone/album_dup_hints_check.cpp   new test (5 cases)
tests/core/CMakeLists.txt                         registration
docs/cli/README.md                                the command row
```

## Complexity Tracking

| Deviation | Why | Simpler alternative rejected |
|---|---|---|
| The guard checks a found fragment's rhythm itself (MG-746 said the guard keeps no matching code of its own) | FOLLOW HARMONY moves pitches, so the detector only reports fragments; the guard needs to see that the rest of the motif is there in rhythm | changing the motif detector would change its scores and every development metric (AC-4 forbids) |
