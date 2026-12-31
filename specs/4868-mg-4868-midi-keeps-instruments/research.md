# Research: MG-4868

- **Decision**: the sounds of the file travel in the import report and are given to the parts by `completeOpenedSong`.
  **Rationale**: the song that `smfToComposition` returns stays today's in both settings, so roles and the bass by register can't change, and
  the readings that MG-4724 pins are untouched.
  **Alternatives**: setting `Track::program` in `smfToComposition` (changes the role reading); a new role reading (MG-4724's subject).
- **Decision**: a part with a late program is marked as preview sound.
  **Rationale**: the mark exists, is stored with the song, and goes away when the person sets an instrument (MG-3552).
  **Alternatives**: program -1 in the song (every reader of `Track::program` would have to know it).
- **Decision**: the order is repaired in `sortEvents`, only where the bank select comes first.
  **Rationale**: stored songs were sorted "program first", so the condition is never true for them. Checked on 25 December 2026: no tracked
  MIDI file (588) and no stored song has a bank select and a program in one tick after 0.
  **Alternatives**: a position number for each control event (changes the stored form); a repair in the exporter (it can't know the order
  any more).
- **Decision**: the channel plan only for songs with parts from more than one port.
  **Rationale**: the lead's ruling; the plan could move parts of other songs, and their bytes must stay.
  **Alternatives**: the plan for every song, as `midigenesis export` does.
- **Decision**: a re-import reads the song's own export with `readLegacyMidiBytes`.
  **Rationale**: the returned file goes through `completeOpenedSong`; the own export did not, so a song with a tuning or a preview sound was
  never seen as unchanged.
