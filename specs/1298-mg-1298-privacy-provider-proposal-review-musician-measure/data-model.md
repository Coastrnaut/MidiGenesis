# Data model: MG-1298

No stored change. In memory:

| Entity | Fields | Rules |
|---|---|---|
| ErasePreviewEntry | seq, createdAt, source, branch, excerpt (first 80 characters of the description, cut between letters), duplicateOf (seq of the oldest identical entry, 0 when none) | readable, not erased, matching entries only |
| ErasePreview | query, entries (newest first), unreadable (seqs not searched), count, fingerprint (64 hex) | query 1..200 bytes, valid UTF-8, no control characters, at least one letter or digit |
| Search erase | preview fingerprint, actor (person), time, notice | all or nothing; refuses stale, empty, agent, read-only |

State of a history entry (unchanged from MG-450): live → erased (dated marker, text and fields cleared). No other
transition.
