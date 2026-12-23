# Research: MG-4154

## R1. Re-read of the fault on fb5dd0b012

- Decision: the fault is real. `AlbumService::addTrack` (src/workspace/album_store.cpp:186-192) finds the planned track
  by id and, when it has no branch, sets `it->key/tempo/energy` to the values of the incoming track; `cmdAlbumAddTrack`
  (src/cli/studio/studio_album_export.cpp:952-976) fills those from the song's KEY line, first TEMPO and plan energy.
  The header (include/midigenesis/workspace/album_store.h, addTrack comment) documents the overwrite.
- MG-3824's planted cases (tests/fixtures/album_stage/planted) are judged in tests/core_standalone/album_stage_cases_check.cpp
  straight from the files; no song passes through the store, so the overwrite is not seen there.

## R2. Where to keep the song's values

- Decision: optional track field `song` {key, tempo, energy, revision} in mg.album/1, written only when present.
- Rationale: MG-3826 and MG-695 added optional fields the same way ("written only when set, so albums without them
  keep their canonical bytes"); the album hash and old revisions stay as they are; readers that do not know the field
  are inside this program only (albumFromJson's onlyKeys list).
- Alternatives: a second album event per track (two sources of truth; rejected); a new schema mg.album/2 (breaks every
  stored hash; rejected); keeping values only in the song (the song may change after add-track; the record should
  name what was read and when; rejected).

## R3. Old albums

- Decision: a track with a branch and no `song` field shows planned "unknown" and its stored key/tempo/energy as the
  song's values, song version "unknown". A track without a branch shows its planned values as they are.
- Rationale: before this change every filled slot had its plan overwritten, so the stored values are the song's.

## R4. Difference rule

- Decision: tempo named when the integers differ; key named when parseAlbumKey of both gives keys that are not the
  same (tonic and mode); energy never named.
- Rationale: the planted A2 case is 4 BPM; spelling of keys ("G major" vs "g major") is not a musical difference.

## R5. Planted faults in tests

- Decision: each test builds its real output, checks it with a small defects function, then mutates a copy into the
  faulty form (plan overwritten and no `song` field; help without the sentence; plan entry without the song version)
  and checks that the defects function rejects it. Same pattern as album_g147_check.cpp.
