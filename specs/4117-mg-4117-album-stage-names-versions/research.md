# Research: MG-4117

## R1. Re-read on fb5dd0b012

- G1: src/composer/album_stage.cpp:203 `const std::string bible = bibleSha256(a.bible);` and :205 put it in every
  receipt. The store keeps no bible per song.
- G2: src/workspace/album_store.cpp:252 `svc_->snapshot(*t.branch)` (newest version) for every album revision;
  :290 `in.revision` is returned by exportInputs but src/cli/studio/studio_album_stage.cpp never writes it.
- G3: readStageRecord is called from tests only (grep: tests/cli/studio/reports/album_stage_command_check.cpp).

## R2. Which bible a song was made under

- Decision: the album history (oldest first) is searched for the first revision whose track holds `song.revision` equal
  to the measured version (MG-4154 stores it with the add-track revision); its bible's sha256 is the receipt's bible.
  No match (a later edit, or a song added before MG-4154) gives "unknown".
- Alternatives: time stamps of versions and album revisions (the two are written in one transaction, often in the same
  instant; ordering would be a guess; rejected); storing the bible sha in the song values (duplicates the history;
  rejected).

## R3. Record version

- Decision: version 3 only for new records; v1/v2 writers stay callable and unchanged (tests use them for AC-4).
  The reader's other_bible rule applies to v1/v2; for v3 a receipt bible is the record's, an earlier one (64 hex) or
  "unknown".

## R4. --check on the command line

- Decision: `--check FILE` on the same command; refusal codes are the reader's (`album_stage.truncated`,
  `album_stage.digest_mismatch`, ...), mapped to exit 5; file read failures `studio.io.read` exit 3.
