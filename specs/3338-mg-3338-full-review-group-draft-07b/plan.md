# Implementation Plan: Mark an intended reprise in the album near-duplicate guard (MG-3338)

**Branch**: `feat/spec-ahead-9` (spec ahead) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The album gets optional reprise marks (written only when set). `studio album reprise` lists, adds and removes them as
album revisions. `studio album duplicates` checks each mark against the notes: the two marked passages compared alone
must reach the span limit of each representation whose flag is lifted, and after masking them the covered flags must be gone.
Only then is the mark honoured and its flags lifted; otherwise the pair keeps its verdict and the mark says why.

## Technical Context

**Language/Version**: C++20, CMake presets (Windows MSVC primary; Linux and macOS development platforms)
**Primary Dependencies**: mg_core album layer (include/midigenesis/composer/album.h, src/composer/album.cpp), the MG-746
guard (include/midigenesis/analysis/album_duplicates.h, src/analysis/album/album_duplicates.cpp) and its MG-743
representations, the album store (include/midigenesis/workspace/album_store.h `AlbumService::commit`), the studio
command line (src/cli/studio/studio_album_duplicates.cpp, studio_album_common.h)
**Storage**: the album revision (schema mg.album/1; new optional member `reprise_marks`)
**Testing**: CTest `cli.album_reprise_marks` (new, tests/r6/autonomy/album_duplicates/album_reprise.cmake over
midigenesis_ws and planted fixtures in tests/r6/autonomy/album_duplicates/fixtures; album-reuse is a
generated folder whose test refuses any other file); existing `cli.r6_album_duplicates`,
`cli.album_dup_controls`, `governance.r6_studio_catalog_docs`, `governance.r6_cli_parity`
**Constraints**: mg_core Qt-free; offline; deterministic; albums without marks keep their canonical bytes (12 KiB cap
unchanged: 16 marks of at most ~300 bytes fit only beside a small album, so the cap check names the marks)

## Constitution Check

- Qt-free core (II): marks and the check live in mg_core (pass).
- Honest verification (V, VI): a mark never clears a pair the notes do not support; planted fault "clear from the mark
  alone" (pass).
- Historical fixtures: no change to thresholds or to the output of albums without marks; the command catalog golden
  gains one command (`album reprise`) and the `reprise_marks` member of `album duplicates` (named in the commit).
- Human control (Studio 2.0): only the person or the system writes marks; stale base refused (pass).

## Design

| Piece | File | Change |
|-------|------|--------|
| Mark schema | include/midigenesis/composer/album.h, src/composer/album.cpp | (new include/midigenesis/analysis/reprise_mark.h) `struct RepriseMark {from, fromPart, fromBars, to, toPart, toBars, note}`; `Album::repriseMarks` (vector, JSON `reprise_marks`, written only when non-empty); `onlyKeys` gains `reprise_marks`; validate: at most 16, track ids of the album's id form, part 1..64 bytes, bars 1..2048 with first <= last, note <= 200 bytes, no two equal marks (`ws.album.reprise.*`) |
| Guard | include/midigenesis/analysis/album_duplicates.h, src/analysis/album/album_duplicates.cpp | `albumDuplicates(songs, motifs, marks = {})`; for each mark on a measured pair: (a) the passage notes (the part's notes with onset in the bars) compared alone with `compareRepresentations` per representation; (b) the pair re-compared with both passages masked; status honoured / not_in_notes / too_short / not_covering / unused / stale with the covered flags and, for not_in_notes, the pair's flagged span references (track, bars) as the located span; covered flags move from `flags` to the mark; verdict from the remaining flags |
| Report | `albumDuplicatesJson` | `reprise_marks` list only when marks were given |
| Command | src/cli/studio/studio_album_duplicates.cpp | pass `al.repriseMarks` |
| Other readers | src/composer/autonomous_album.cpp, src/composer/album_findings.cpp | the loop passes the marks; the findings name the mark in the statement |
| New command | src/cli/studio/studio_album_reprise.cpp (new; picked up by the source glob of src/CMakeLists.txt), src/cli/studio/studio_core.h (`addAlbumRepriseCommand`), tests/cli/studio/parity/parity-map.json (the new command row) | `studio album reprise [--mark --from T:PART:A-B --to T:PART:A-B [--note]] [--unmark N] --base TOKEN` (the base is required with `--mark` and `--unmark`); writes through `AlbumService::commit` with reason "reprise mark" / "reprise unmark"; list mode read-only |
| Catalog | tests/resources/generated/reference/cli/command-catalog.md (+ cli-reference.md) | regenerated |
| Tests | tests/r6/autonomy/album_duplicates/album_reprise.cmake (new), tests/cli/CMakeLists.txt | `cli.album_reprise_marks`; the source check of r6_album_duplicates.cmake (no near-literal mechanism in the guard files) stays green for the changed files |

Test regex: `^(cli\.album_reprise_marks|cli\.r6_album_duplicates|cli\.album_dup_controls|governance\.r6_studio_catalog_docs|governance\.r6_cli_parity)$`.

## Project Structure

Only the files in the Design table change.

## Complexity Tracking

None. Estimate about 3 h; no split needed (the studio window button is a later id, see spec Notes).
