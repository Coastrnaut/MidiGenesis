# Data Model: MG-2990

- **FixStatus**: kind (present | partly_removed | removed | cannot_tell); removed (note ids, empty unless partly_removed/removed); removedAt (revision id or empty); beyondCap (bool: removal happened beyond the 500-revision walk, worded "removed by or before"); reason (cannot_tell only: "no cited notes", "recorded revision not available", "recorded revision not on this branch").
- **Anchor text**: "TRACK, bar N" or "TRACK, bars N-M", then " (recorded at revision R8)"; "whole song" unchanged.
