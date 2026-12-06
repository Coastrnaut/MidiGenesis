# Data model: MG-757

- `mg.studio.theory_check/1`: rules (string[] in registry order), families {voice?, metric?, cadence?} (product JSON or
  {error: {code, message}}), outcome (findings | clean).
- `mg.studio.theory_key/1`: options {mode, profile, bass_weight?}, key (module JSON, mg.key.* fields), outcome
  (defined | undefined).
- `mg.theory.notes/1` (theory-fixtures.md section 3) plus `not_carried` (string[] of fields the song did not carry).
