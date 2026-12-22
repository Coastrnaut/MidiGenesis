# Data model: MG-1405

- TempoWordRoute: `PresetBand` (MG-2603, earlier) | `Ranges` (MG-1405).
- TempoResolution (existing) gains `rangeLow`, `rangeHigh` (0 when the word has no range: moderate words or the earlier
  route). `wordKind` gains the value `upbeat` on the Ranges route.
- ArmRequest (lab) gains `tempoWords` (optional string): missing = Ranges (as generate), "earlier" = PresetBand, anything else is the
  usage error `lab.usage.tempo_words`.
- Ranges: slow 60-80, fast 130-160, upbeat 110-130 BPM; value = clamp(preset tempoMin / tempoMax / tempoDefault).
