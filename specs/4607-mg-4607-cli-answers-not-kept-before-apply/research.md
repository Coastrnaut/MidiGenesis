# Research: MG-4607

- Decision: transcripts-on answers go to the MG-491 workspace store.
  Rationale: it is the only store with ciphertext and no plain path, as the summary promises.
  Alternatives: the MG-179 studio transcript store. Rejected: it writes JSON without a cipher (finding for the lead).
- Decision: no raw stream file in either case.
  Rationale: the stream repeats the answer text and adds more; the owner rule covers it.
- Decision: earlier files stay.
  Rationale: deleting a person's files is the owner's call (CLAUDE.md destructive-operation rule).
