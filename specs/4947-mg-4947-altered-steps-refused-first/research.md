# Research: MG-4947

## R1. Where the comparison stands
- **Decision**: in the open of the song file, after the format was read and before the safety copy.
- **Rationale**: every way that opens a song for writing passes there; nothing was written into the song yet.
- **Alternatives considered**: inside the upgrade's own transaction. That would be undone as well, but the safety copy would already
  lie in the folder.

## R2. The comparison after the upgrade
- **Decision**: it stays. It also covers a song of the current format, which is never upgraded.
- **Alternatives considered**: only the new one; an altered record of a current song would then pass.

## R3. The studio's check
- **Decision**: the whole check of an older song from MG-4909, off the window's thread as today.
- **Rationale**: until now a broken date was found only after the upgrade, when the song was already changed.
- **Alternatives considered**: only the comparison of the steps on top of the old check.
