# Research: MG-4841

- **Cause.** The compile asked `mgl::compositionHasLocks` whether to keep the song under the plan; before MG-3933 (82d36e8375,
  2026-12-22) that function did not see region locks. R284 ran c3c9a59fe9, which does not contain it; this branch's base does.
- **Decision.** Prove it for every lock through the command, and plant the old behaviour: a compile without the song under it.
- **The missing name.** `lockChangeText` leaves identity keys (`trackid:`, `sectionat:`) out. If a lock moves between two parts
  of one name, only identity keys differ and the text is empty. Decision: then name them from those keys. Alternative: always print
  identity keys; that adds numbers a person rarely needs.
