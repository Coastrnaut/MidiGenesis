# Data Model: MG-2474

No product data changes. Test-only records:
- `songs[i]`, `versions[i]` - the song after i gestures, held in memory before it is stored, and the version that stored it.
- `difference(a, b)` - the first thing in which two songs would play, export or be locked differently: tempo, metre, key, tracks,
  instrument, channel, mute, solo, controls, track lock, notes (every field), exported file; empty when nothing does.
- `Window` - service, bridge and autosave on one store; a new one on the same store is a restart, or a second window.
