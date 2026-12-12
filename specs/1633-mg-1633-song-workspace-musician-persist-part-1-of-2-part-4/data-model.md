# Data model

`Reapplication` (in memory only): the new scoped proposal (its base is the current song plus the part's empty new tracks),
the numbers of its new tracks on the current song, notes added, notes removed.

States of the part in the window: pending -> out of date -> (prepare) pending on the current version -> accepted or rejected.
