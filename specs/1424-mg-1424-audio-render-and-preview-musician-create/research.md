# Research: tuning tables

- **Need**: a tuning differs per note, and pitch bend acts on a whole channel. Notes that sound together with different
  bends need different channels. This is the known practice of MIDI Polyphonic Expression (MIDI Association, MPE 1.0) and
  of tools that retune plain MIDI. **Decision**: per-note channels with ordinary messages (program, controllers, bend,
  registered parameter 0 for the range). **Alternatives**: MIDI Tuning Standard messages (many synthesizers and DAWs
  ignore them); the MPE zone message (would claim a zone that a multi-part file does not have).
- **Precision**: a range of 2 semitones has 8,192 steps per 200 cents, 0.024 cents each; rounding errs by half of it. A
  part that sets a range of up to 48 semitones itself still stays below 0.3 cents.
- **Decision**: one line for the whole song, name plus cents, no list of known names. **Rationale**: the acceptance asks for
  cents per degree; a name list would need sources and could disagree with the numbers.
- **Decision**: free word, not reserved, as `STYLE`, `SCALE` and `CHANNELS`.
- **Decision**: store 12 shifts in the metadata, not the plan's table. **Rationale**: the writer then needs neither the
  scale nor the plan, and any later change of key in the studio does not re-read the table.
- **Channel choice**: for each note in time order: a channel of the part that already has this bend; else one of its
  channels whose last note ended earlier, the one that has been silent longest; else a new channel; when the 15 are
  used up, a channel whose last note ends exactly when the new one starts. If none is left the song does not fit.
- **Finding**: the writer sorts events of one tick as controllers, bends, note ends, note starts. A bend at the tick at
  which an old note ends is therefore written before that end, with no time between them.
- **Finding**: `exportMidiPlanned` and the stem files build smaller songs and call the same writer, so they are tuned too.
  Production export adds keyswitch notes after the writer, on the part's own channel; a tuned part needs them on
  each of its channels.
- **Finding**: MG-2112 centres a bend at the end of a production part. A tuned part returns every channel to the centre at
  the end of the song, for every export.
- **Finding**: `theory::kLowTunedMetadata` (MG-3538) is about low guitar tunings; the new record has another key.
