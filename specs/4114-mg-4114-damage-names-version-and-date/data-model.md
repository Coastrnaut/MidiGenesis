# Data Model: damage context (in memory only, never stored)

| Field | Meaning |
|---|---|
| hash | the damaged object's 64-hex content hash |
| part | `whole version record`, `music`, `plan`, `intent constraints`, `locks` (shown after "its "), or empty when no version uses it |
| versions | number of versions using the object (0..n) |
| newest | the newest using version: sequence number, id, commit date (UTC), names (in order given) |
| listed | false when the versions could not be listed |

Words (appended after the existing message, separated by `; `):
- versions >= 1: `version #<seq> (<rev id>) of <YYYY-MM-DD HH:MM:SS> UTC[, named '<a>'[, '<b>']], its <part>` and, when
  versions > 1, `; <n> versions use it (newest named)`.
- versions == 0: `no version uses it`.
- listed == false: `the versions using it could not be listed`.
Part order when one version uses the object twice: the version record first, then music, plan, constraints, locks.
