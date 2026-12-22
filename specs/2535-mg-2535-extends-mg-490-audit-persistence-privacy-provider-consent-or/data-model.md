# Data model: MG-2535 part 1

## TranscriptPolicy (input)
- `excluded`: the archive or backup scrubbed the transcript tables (manifest `excluded` names them).
- `carried`: transcripts were kept (protected ciphertext).

## ArchiveOpenReport (output, read only)
| Field | Type | Rule |
|-------|------|------|
| exchanges | count | all audit rows |
| musicLost | list of seq | rows with resultHash whose blob is not stored |
| transcriptsExcluded | list of seq | policy excluded and no transcript row |
| transcriptsProtected | list of seq | transcript row present but cannot be opened here |
| transcriptsNeverRecorded | list of seq | policy carried and no transcript row |
| noCandidateOrApproval | list of seq | no candidate and no revision linked |
| candidateNoApproval | count | candidate linked, no revision |
| policy | string | `excluded` or `carried` |

Each seq belongs to at most one transcript list. No text, hash, key or path is held.

## Text lines (in this order)
1. `music lost: none` | `music lost: N exchange(s) (sequence numbers a, b[, and K more])`
2. `transcripts unavailable: none` | `transcripts unavailable: N (excluded by the archive: a, protected, cannot be opened
   here: b, never recorded: c)` — only non-zero reasons listed
3. `no candidate or approval followed: none` | `no candidate or approval followed: N exchange(s) (sequence numbers ...)`

At most 20 sequence numbers per line, then `and K more`.
