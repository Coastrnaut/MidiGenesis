# Data model: MG-757

- `mg.studio.theory_check/1`: rules (string[] in registry order), families {voice?, metric?, cadence?} (product JSON or
  {error: {code, message}}), family_outcomes {voice: findings|clean|refused|not_applicable, metric: same,
  cadence: classified|not_applicable}, rule_outcomes {id: outcome}, outcome (findings | refused | classified | clean |
  not_applicable), input (song | notes), notes_sha256 (song) or note_list_sha256 (--notes), realisation {source:
  mgl_plan | recorded, seed, humanize: off | unknown, groove}.
- `mg.studio.theory_key/1`: options {mode, profile, bass_weight?}, key (module JSON, mg.key.* fields), outcome
  (defined | undefined).
- `mg.theory.notes/1` (theory-fixtures.md section 3) plus `not_carried` (string[] of fields and refusal reasons the
  list cannot hold), `reference` {outcome: runs | refused, refused_because: string[]}, `voice_order` ("median_pitch"),
  `product_voice_scope`, `notes_sha256`, `realisation`, `checker_version`; voices carry profile name, instrument range
  and track index.
