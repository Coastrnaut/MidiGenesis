# Data model: MG-923

- **Attribute row** (input): `id` string; `tempo`, `metre`, `key_tonic`, `mode`: null or {`value`, `source` text|hint};
  `key_tonic` also `pc` 0..11. Sidecar: {`prompts`: [row...]}. Brief-targets: {`schema`
  midigenesis.r6.brief_targets.v1, `brief_id`?, `tempo_bpm`?, `metre`?, `key`?: {`value`, `stated_in_text`}}.
- **Adherence document** (internal, `studio adherence`): `realised_key.key`, `declared_key`, `score_vs_plan.tempo.actual`
  (string), `score_vs_plan.metre.actual`, `plan_vs_brief.{tempo,metre}.{actual,pass}` (with a brief).
- **Result** `mg.lab_attributes/1`: `rule`; `attributes` [{`name`, `stated`, `realised`, `met` bool|null}] in rule order
  (e56: tempo, metre, key; e57: tempo, metre, key; e63: key_tonic, mode, tempo, metre); `key_met`, `tempo_pass`,
  `metre_pass` bool|null; `share` number|null; `all_met` bool; `realised` {key, tempo, metre}; e56 only `declared`,
  `declared_key_met`; `prompt_id`; `inputs` {brief {file, sha256}, plan {file, sha256}|"neutral", score file name}.
- **Realised value per verdict**: e56 tempo and metre report the plan-vs-brief field's `actual` (the plan value the
  check compared), the key the notes-only realised key; e57/e63 report the score's realised key, tempo (number) and metre.
