# Data model

`NoteOrigin`: `note`, `start`, `bar`, `pitch`, `version`, `author`, `candidate`, `candidateHash`, `acceptedIn`, `changedSince`,
`unknown` (empty, or the version that cannot be read and why).

Rules: `candidate`, `candidateHash` and `acceptedIn` are all set or all empty. `changedSince` only with a candidate. With `unknown` the
other origin fields are empty.

`HeldNote`: `note`, `track`, `fromBar`, `toBar` (last bar in which it sounds), `taken`.

`DependencyKind::HeldNote` (`held_note`): identity `note:<taken>`, reason names the other note.
