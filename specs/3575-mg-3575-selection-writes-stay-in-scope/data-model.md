# Data model: MG-3575

**SelectionProposal** (core value, no workspace types)
- `proposal`: `edit::ScopedProposal` (base token, base, result, scope {one track, [selectionStart, selectionEnd)}, event hash)
- `readStartBar`, `readEndBar`: bars the engine read, from 0, [start, end); equal to the selection bars for an extension
- `added`, `removed`: notes added to and removed from the track
- `leftOutProtected`: new notes left out because they would sound in locked material

States in the window: none -> pending (made) -> accepted (one version) | discarded | stale (refused at accept).
