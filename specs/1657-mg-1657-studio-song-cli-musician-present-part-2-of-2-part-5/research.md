# Research: the title of an opened MIDI file

- Decision: the rule is in `openSong`, not in `smfToComposition`. Rationale: the plain reader has no file name and its results are measured.
- Who hashes the title: `readLegacy` hashes the whole song as JSON (`scoreHash`), and the workspace stores and hashes the same content. The
  re-import (MG-1392) clears the title before it compares and then keeps the song's own. `canonicalEventHash` does not contain the title.
- Decision: invalid UTF-8 is read as Latin-1. Rationale: the standard names no encoding; older programs write one byte per letter; and the
  project reader refuses invalid UTF-8, so such a name would make the saved song unreadable. Alternative: replace by "?"; rejected, it loses letters.
