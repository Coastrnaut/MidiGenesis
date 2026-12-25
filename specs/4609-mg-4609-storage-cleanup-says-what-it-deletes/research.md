# Research: MG-4609

- Decision: fix the text, keep the behaviour. Rationale: the ledger names behaviour as the owner's call; the cleanup is already
  explicit, previewed and person-only (MG-389). Alternative: make cleanup keep a tombstone so "nothing is ever deleted" holds
  (rejected here: a behaviour change for the owner).
- Decision: pin the text with a test that runs the real cleanup. Rationale: a text-only check would not catch a later behaviour
  change. Alternative: a governance docs check (rejected: phase 2 is removing those checks).
