# Research: MG-2013
- Decision: relatedness = `conflictsBetween` finds no reason. Rationale: the existing MG-365 rule is per (track, bar) cell, stable id and read set; an unrelated bar on the same track is already non-conflicting. Alternative: track-level relatedness (would refuse the AC case).
- Decision: one shared re-check helper with MG-1454/MG-2010. Rationale: one rule. Alternative: a third rebase loop.
- Decision: CLI selection uses orch::previewSelection/acceptSelection directly from ws_cli. Rationale: `runMergeAction` lives in ws and cannot call orch; the studio panel calls these same two functions. Alternative: move selection into runMergeAction (layering break).
- Decision: compare content hash and decision kind + rationale for parity. Rationale: ids and times always differ.
