# Data model: MG-1405

- TempoWordRoute: `PresetBand` (MG-2603, earlier) | `Ranges` (MG-1405).
- TempoResolution (existing) gains `rangeLow`, `rangeHigh` (0 when the word has no range: moderate words or the earlier
  route). `wordKind` gains the value `upbeat` on the Ranges route.
- ArmRequest (lab) gains `tempoWords` (optional string, default `"ranges"` for a newly created request): missing =
  PresetBand (MG-2603), "ranges" = Ranges, anything else is the usage error `lab.usage.tempo_words`.
- Arm manifest (P-text, P-hint): `tempo_words` written only when the request has it.
- armRequestFromManifest(manifest) -> ArmRequest: arm, prompt, prompt_id, seed, tempo_hint, genre_hint,
  critique_budget, tempo_words (missing stays missing); error `lab.request` for a manifest without arm, prompt or seed.
- Project metadata (generate --prompt --project): `tempoWords` = "ranges".
- Ranges: slow 60-80, fast 130-160, upbeat 110-130 BPM; value = clamp(preset tempoMin / tempoMax / tempoDefault).
