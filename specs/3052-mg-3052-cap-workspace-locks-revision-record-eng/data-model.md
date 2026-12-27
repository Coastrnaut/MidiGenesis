# Data Model: MG-3052 (computed, never stored)

| Field | Rule |
|---|---|
| music_identity | 64 lowercase hex; sha256 of "mg.music_identity/1\n" + the score JSON with title, track names, track groups, section labels, all `locked` flags and metadata "locks.regions" removed |
| cosmetic_only | false without a parent; else envelopeHash != parent's AND music_identity, lockHash, constraintHash, planHash == parent's (first parent) |
