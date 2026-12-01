# Research: MG-515

Sources (notes in docs/round3/research/mg-515-instrument-browser.md):

- S484 MIDI Association, General MIDI Level 1 page: sounds are chosen by program number, GM1 gives each number a specific instrument name, and the spec does not define how each named sound should sound.
- S151 Summary of MIDI 1.0 Messages (existing): program change carries the program number. Channel-mode All Sound Off and All Notes Off exist to silence voices.
- S482 FluidSynth MIDI Channel Messages: all-notes-off and all-sounds-off per channel.

## Decision 1: Names, not sounds

- **Decision**: Show the GM1 name, number and family only. Make no claim about timbre (S484: the sounds are not defined), and the actual sound depends on the instrument source (MG-514).

## Decision 2: Offline one-note audition instead of live note-on/off

- **Rationale**: A finite render contains its own note-off and release, so nothing can be left hanging when the UI is interrupted. In a live synth that would need All Notes Off handling (S151, S482). With the shared transport, preemption and stop already silence the output (MG-512).
- **Alternatives**: Live MIDI note-on with a timer note-off (rejected: stuck-note risk on interruption, and no device output in this phase).

## Decision 3: Refuse melodic programs on channel 10

- **Rationale**: In GM1, channel 10 is percussion, where program numbers do not select melodic instruments. Applying one would be silently meaningless.
