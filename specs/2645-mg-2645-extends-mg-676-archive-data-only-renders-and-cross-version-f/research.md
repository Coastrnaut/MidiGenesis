# Research

## Where the new data live

- Decision: optional keys `writtenBy` and `takes` in `mgarchive.json`.
- Rationale: the reader before this feature ignores unknown keys there, but refuses any unknown file in the archive
  (`ws.archive.entries`), and `core.r6_archive_cross_version` compares the bytes of the files of MG-676.
- Alternatives: a new file per take (older programs refuse the archive); keys in `renders/index.json` (its bytes change).

## Counting events twice

- Decision: one function counts the events of a score and of the file bytes. The writer stores the result; the check runs it
  on the archived bytes and the archived score and compares. The test counts a third time with its own MIDI reader.
- Rationale: a stored count without a second count would only repeat what the writer believed.
- Alternatives: derive the list from the writer's report only (says nothing about the file).

## "Another system"

- Decision: compare operating system and processor kind. The full build data are shown but do not decide.
- Rationale: two builds on one computer are not another environment; a computer name would be personal data.
- Alternatives: a random computer number (it would link archives of one person).

## A plan that makes other music

- Decision: reported beside the outcome, not as a failure.
- Rationale: the archive is complete when all kept music is there; later programs may change a generator on purpose.
- Alternatives: fail (then every old archive would fail one day although nothing is lost).

## Versions that are too new

- Decision: code `ws.archive.version` for the archive and its take files; the song data keep `ws.restore.schema`, now with
  both numbers.
- Rationale: existing readers of the second code stay as they are.
