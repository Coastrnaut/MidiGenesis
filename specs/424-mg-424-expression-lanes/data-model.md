# Data model: MG-424 Expression lanes

No song schema change (Track::controls and Note::articulation already exist); no persistence.

- **ExpressionLane**: `kind` (Sustain | Controller | PitchBend | ChannelPressure | Articulation), `controller` (Sustain = 64; Controller: 0..119 and not reserved).
- **Value ranges**: Sustain {0, 127}; Controller and ChannelPressure 0..127; PitchBend -8192..8191.
- **Lane event mapping**: Sustain/Controller = ControlChange(a = controller, b = value); PitchBend = PitchBend(a = 0, b = value); ChannelPressure = ChannelPressure(a = 0, b = value).
- **ExpressionEdit**: `trackId`, `lane`, `from` >= 0, `to` > `from`, `to` <= 2^40, `points` strictly increasing ticks within [from, to), values in range, `scopeToken`.
- **NoteEdit (ArticulationSet)**: `targets`, `articulation`.
- Canonical controller order: (tick, type) with ProgramChange < ControlChange < PitchBend < ChannelPressure < PolyPressure, stable.
