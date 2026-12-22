# Data model

- **PlaceKind**: `locked`, `note`, `rest` (checked in this order).
- **Place**: kind, start and end tick (half open), track id, first sounding note id (0 for none).
- **Cue**: kind and a stereo buffer of at most 0.25 s; its first and last samples are 0.
- **Choice**: `ui/rollSoundCues`, true or false, per user; absent is false.
