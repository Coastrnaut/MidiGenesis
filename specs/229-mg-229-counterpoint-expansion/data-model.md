# Data model: MG-229

- **VoiceNote**: `start`, `duration` (ticks, > 0), `pitch` (MIDI, diatonic, inside the voice range).
- **TwoVoices**: `lower` and `upper`, each monophonic and in time order; their union is the strategy output.
- **Upper event** (internal): start, duration, consonance required (downbeat / half-bar in imitation), structural (parallel checks), tie (fourth species).
- **Errors**: `counterpoint.infeasible`, `counterpoint.unknown_strategy`.
