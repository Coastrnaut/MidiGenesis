# Research: MG-2113

## R1 What AC-1 adds to MG-3786
- Decision: a second table for the export routes (generate, production, studio mid). MG-3786 already hashes MGL song SMF bytes.
- Alternatives: extending note_table_v1.tsv (forbidden in place by its own rule; would need v2 for unrelated rows).

## R2 Measure length in the structure check
- Decision: string-level walk in checkMusicXmlStructure, longest voice via backup/forward.
- Rationale: the check is already a string walk; the reader's overfull_bar finds only over-long voices on import.

## R3 Opt-in hold
- Decision: a song-level MGL statement; absent = today.
- Rationale: stored MGL documents must compile byte-identically.

## R4 Archive determinism
- Decision: reproducible flag used by the studio only; times from recorded history; ids from content.
- Rationale: the workspace command keeps its archive behaviour; the studio is the AC's subject.
- Risk: other random or time values inside the backup; the byte-identity test fails on any, and implement removes each.
- Risk: a record the first export writes into the workspace (journal, health) would make the second archive differ. Decision:
  the archive is built from the state before the export records anything about itself, and the test exports twice from two
  copies of the same workspace folder, so each run starts from equal input.

## R5 Bundle listing exclusions
- Decision: an explicit left-out list with reasons, empty today.
