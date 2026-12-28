# Data model

No stored form changes.

**Session proposal record** (stored with the song): `id`, `role`, `summary`, `status`, `offlineByLimit`, `candidateRevision`, `candidateHash`, `candidateBranch`,
`baseToken`. A draft that is stored after a run now carries the first five as well; before, only the last four were set in memory.

**Which draft stands for a change**

| Draft under the change's id | Song as at the start of the run | Song has moved on |
|---|---|---|
| same role and summary, same music, same locks | kept | kept |
| same role and summary, same music, other locks | stored again | kept |
| other music, role or summary | dropped, stored again | dropped, stored again on the run's version |
| no role in the record | its music and locks decide | its music decides |

**Revision metadata** (read only): `editedBeforeApproval`, and `editedKnown`, which is false when the hashes differ and one version can't be read.
