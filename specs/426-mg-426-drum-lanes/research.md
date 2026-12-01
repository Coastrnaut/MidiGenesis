# Research: MG-426 Drum lanes

- **Decision**: Name rows with the General MIDI Level 1 percussion key map, notes 35..81, verbatim spelling as listed
  in S661 (e.g. "Closed Hi Hat", "Pedal Hi-Hat"); other notes "Note N".
  **Rationale**: GM1 is the interoperable baseline every GM device and file honours (S660); the 47 entries are factual
  identifiers. **Alternatives**: GM2 (27..87 extra sounds; kit-dependent, deferred), vendor kits (non-goal), user maps (later).
- **Decision**: Percussion iff channel == 9 (GM channel 10). **Rationale**: GM1 reserves channel 10 for key-based
  percussion (S660, S661); the project constant `kPercussionChannel` already encodes it. Role/name are hints only and
  produce a notice when they disagree. **Alternatives**: role-based (wrong for imported files), name heuristics (fragile).
- **Decision**: Keep linear pitch rows; replace the strip's presentation only. **Rationale**: hit testing, snap,
  selection and creation (MG-413..420) all use `Viewport::yOfPitch`; a compact row map would touch every one of them.
  **Alternatives**: compact used-rows view (recorded as a later feature).
- **Decision**: Channel-aware audition through an optional interface checked at runtime. **Rationale**: existing
  `AuditionOutput` users stay source compatible.
- **Decision**: Toggle Ctrl+Shift+D. Checked: the roll handles B, Z, X, arrows, Page keys, Ctrl+arrows/Space/Enter,
  Ctrl(+Shift)+=/-, Escape, Delete; MG-527 action map has no Ctrl+Shift+D.
