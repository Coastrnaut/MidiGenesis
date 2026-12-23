# Research: MG-4135

- Decision: the one list is the genre profiles' ids in their order. Rationale: `findPreset` already plays every non-historical profile and
  the ten historical ones are the presets, so the profiles are exactly what can be played; the song flow already reports them.
  Alternative: the ten presets plus the profiles found by `findPreset`; the same set, two loops.
- Decision: letter case is ignored, as today; display names are not matched. Rationale: the stored value is the id; matching names would
  be a new reading of stored text.
- Decision: the refusal lists every id. Rationale: clarification 2.
