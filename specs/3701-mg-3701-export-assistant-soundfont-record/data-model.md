# Data Model: MG-3701

## AssistantKind (extended)
SongMidi, TrackMidi, StemMetadata, AudioPreview, SectionClip, **SoundFontRecord** (new, last).

## AssistantFile for a record
- relative: `<preview relative path>.soundfont.json` (e.g. `audio/Song.wav.soundfont.json`)
- kind: SoundFontRecord
- exists / state: as for every planned file (MG-1529)
- Position: directly after its AudioPreview entry.
- Planned only when `choice.audioPreviews` and the plan's backend reports a SoundFont.

## Record content
MG-3522 contract (specs/3522-mg-3522-audio-export-soundfont-licence/contracts/soundfont-record.md): renderer is the
backend's name for that preview's render; sound_file.name is the preview's file name without folder.

## Lifecycle
planned -> (confirm if exists) -> preview placed -> record placed. A preview that fails to render stops the audio part;
no record for it or later previews.
