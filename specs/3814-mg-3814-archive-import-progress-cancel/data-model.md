# Data model: MG-3814

Nothing new is stored.

| Value | Fields | Rule |
|---|---|---|
| ImportStep | check, unpack, verify, read_versions, create, finish, done | reported in this order; every step is reported at least once in a completed import |
| ImportProgress | step, within (0..1) | `importFraction` maps to 0..1; never decreases; done = 1 |
| ImportObserver | function(ImportProgress) -> bool | false = stop; honoured in every step; ignored for `done` |
