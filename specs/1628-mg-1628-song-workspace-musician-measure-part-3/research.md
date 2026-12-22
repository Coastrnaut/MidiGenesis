# Research: MG-1628

- Decision: derive the roles from the steps already in the record. Rationale: MG-3048 already reads author and role per
  version; storing a second copy could drift. Alternative: a stored "source roles" field per phrase (rejected: new stored
  data, no gain).
- Decision: check it in `verifyPhraseLineage` (code lineage.roles). Rationale: a planted false role must be refused like
  the other planted records.
- Decision: reuse song_lineage_check with new modes. Rationale: it already builds multi-author histories through the
  studio commands.
