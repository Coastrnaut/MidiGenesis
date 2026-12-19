# Research: MG-2112

- Decision: check the writer's own rewrite report (SmfExportReport.rewrites carries track and note ids) against
  Track::locked and Note::locked. Rationale: the report lists exactly the changes the writer makes. Alternative:
  compare written events to the song (duplicates the writer's logic).
- Decision: refuse rather than write around the lock. Rationale: the writer cannot write two overlapping same-key notes
  on one channel without changing one; the lock forbids the change, so the person decides.
- Decision: centre the bend in the export-time copy before the writer runs. Rationale: song file, stems and clips are
  all built from that copy. Alternative: change the SMF writer for every export (would change many fixture hashes).
- Decision: AC-2 as a function in the MG-564 corruption test. Rationale: it already builds real stored songs with six
  versions and damages copies; reading a version by id is the store's existing path (`snapshotAt`).
