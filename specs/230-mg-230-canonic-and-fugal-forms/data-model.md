# Data model: MG-230

- **VoiceNote**: `start`, `duration` (ticks, > 0), `pitch` (MIDI, diatonic, inside the voice range).
- **CanonicScore**: `voices` - 2 (canons) or 3 (stretto, exposition) monophonic voices in time order, voice 1 first;
  a voice may begin after the span start (rests before its entry); the union of the voices is the strategy output.
- **Event** (internal): voice, start, duration, kind free/copy, source event and step offset for copies.
- **Errors**: `canon.infeasible` (register < 24, bars < 4, search bound), `canon.unknown_strategy`.
- **Rendering**: velocity 84 / 74 / 66 for voices 1 / 2 / 3.
