# Data Model: MG-1347

## Remembered fingerprint (in memory, per process)

| Field | Meaning |
|-------|---------|
| path | absolute file path (key) |
| size | bytes at the time of the read |
| modified | modification time (ms since epoch) |
| created | creation (birth) time, or invalid where the file system has none |
| metadataChanged | metadata-change time, or invalid |
| takenAt | wall-clock time the fingerprint was taken |
| info | the SoundFont fingerprint (SHA-256, bytes) |

Validation: reused only when every stat field matches and `takenAt >= modified + 2000 ms`. A mismatch or a racy entry
leads to a fresh read that replaces the entry. Entries are never persisted.

## SoundFont approval (unchanged, MG-294)

Fingerprint, licence, approver, date in the user-local manifest. This feature never writes it.
