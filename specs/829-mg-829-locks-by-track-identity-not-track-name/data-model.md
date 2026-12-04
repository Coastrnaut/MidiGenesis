# Data model: Locks by track identity (MG-829)

- **Track identity key**: `trackid:<id>` (id non-zero and unique among the song's tracks) or `trackname:<name>#<k>`
  (k = 1-based occurrence of the name in stored order). Never stored; computed per version.
- **Track lock violation key**: `track:<name>` (name unique in the earlier version) or `track:<name>#<position>`
  (1-based position in stored order). Shown in refusals as `<key> (track <position> of <total>)`.
- **Lock key set** (workspace service, document bridge): summary keys (`track:`, `note:`, `chord:`, `section:`,
  `region:`) plus the identity keys of locked tracks. Lock change = the sets differ.
- **LockEdit** (composition state): target, name, trackId (0 = by name), noteId, chordIndex, locked.
- **Import repair**: `nextId` raised above every used track/note id, then each track with id 0 or an id repeated from
  an earlier track gets `allocateId()` in stored order. Lock flags are untouched.
