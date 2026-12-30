# Data model: MG-5362

No stored record changes. In memory:

| Place | Member | Meaning |
|---|---|---|
| `BatchReport` | `baseMoved` (exists) | the draft got a newer version meanwhile; no joined draft was made |
| `JobReport` | `candidateRecordHash` (exists) | now also filled in for a `merged` job when `baseMoved` is set and `storeJobCandidates` is off |
| `FullSongReport` | `draftMoved` (new, false) | the compose ended because its draft moved; not written to the JSON report by itself |
| `missing::` | `kDraftMoved` = `draft_moved` (new) | reason of a missing part that was finished |

## What each way out leaves

| Way out | Joined draft | Candidates | Answer of the batch |
|---|---|---|---|
| all well, option off | stored | held-back parts only | report, as today |
| all well, option on | stored | every finished part | report, as today |
| draft moved | none | every finished part | report with `baseMoved` |
| draft moved, a candidate fails | none | the others | the first error, W1 |
| head can't be read, version can't be made, save fails | none | every finished part that can be stored | that error, W1 |
| a held-back part can't be stored | none | every finished part that can be stored | that error, W1 |

W1 counts all finished parts of the group, also those that had a candidate before.
