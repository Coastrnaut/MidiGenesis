# Research: MG-3576

- Decision: compare revision tokens (`StudioDocument::revisionToken`). Rationale: it stores pending edits first and names exactly the shown version in both modes; approve rechecks it in the workspace. Alternative: compare event hashes (rejected: misses non-note edits such as a lock change).
- Decision: adopt notes of changed tracks only. Rationale: a variation regenerates one role; its metadata (lineage, a removed request) and a recorded engine name are not musical material the person chose. Alternative: refuse any variant with other differences (rejected: every variation carries a lineage note, so all would be refused).
- Decision: fresh ids for adopted new notes. Rationale: a candidate's ids were allocated on another copy; reallocating keeps ids unique in the song.
