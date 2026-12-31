# Contract: unread versions (MG-4930)

- Field `unread_versions` (array of integers) beside `newer_notes`, in reports of promotions and merges, only when a version could not be read.
- Sentence, after the one on newer notes and part of `changed_since_draft`:
  "Version 3 of the song cannot be read, so this comparison is incomplete: newer notes that would go may not be named here."
  Several: "Versions 3, 5 of the song cannot be read, so ...". Number unknown: "An older version of the song cannot be read, so ...".
  Both: "Version 3 and an older version of the song cannot be read, so ...". The field holds the known numbers only.
