# Data model: MG-883

- **Pinned run ordinal** (unsigned): stored events with `createdAt` equal to the pinned clock (ms). 0 for a project no
  pinned run at that clock has written to.
- **Identifier stream seed** (u64): `pinnedRunSeed(seed, ordinal)`; equals `seed` when ordinal is 0.
No stored schema changes.
