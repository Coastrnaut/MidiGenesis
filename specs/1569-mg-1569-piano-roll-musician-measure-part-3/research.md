# Research: MG-1569

- R1 A new record rather than extending MG-503 annotations: an annotation is one note per candidate with no pair and no bar range, and its tests fix its bytes. Alternative (add links to annotations) rejected: it would change MG-503 records and its contract.
- R2 Links stored on the request and preference, read back by the note: one place holds each fact, and an old request or preference keeps its bytes (key written only when set, as `revises` and `section` do). Alternative (link events on the note) rejected: two records could disagree.
- R3 The source revision is copied into the note at save time from `CandidateRecord::candidateRevision`, so a later head move cannot change what reopens.
