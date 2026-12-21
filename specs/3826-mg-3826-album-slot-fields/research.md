# Research: album slot fields

The need comes from docs/lab/production-strategy.md section 4.2 ("the opener has the most energy and brightness"; each track gets a spec
from the album plan and its place). No outside source was needed; no measure here claims a perceptual result.

- **Decision**: optional fields in `mg.album/1`, written only when stated. **Rationale**: the way of `order_profile`, `relations` and
  `lane_layout`; stored albums keep their bytes. **Alternative**: a new schema version; rejected, every stored album would change.
- **Decision**: brightness is the length-weighted mean pitch of all pitched notes, limits 52 (E3) and 62 (D4). **Rationale**: MIDI has no
  sound colour; the mean pitch is easy to explain and to move. **Limit**: the limits are a first default, not measured on songs.
  **Alternative**: compare songs of one album with each other; rejected, a result would change when another song changes.
- **Decision**: form template by the section types in order. **Rationale**: templates name types; labels and bars vary per song.
- **Decision**: motif and transform from the existing motif search (MG-630). **Rationale**: one meaning of "found" in the program.
- **Decision**: `scaled` comes from the search's rhythm label. **Rationale**: this is how the search reports a stretched motif.
- **Decision**: the report is part of `studio album check` only when a field is stated. **Rationale**: FR-005.
