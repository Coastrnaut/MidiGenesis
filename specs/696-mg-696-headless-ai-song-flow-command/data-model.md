# Data model: MG-696

- **Brief file** (input): an `mg.composer.brief/1` object (prompt, genre, mood, tempo, meter, ...) or an R6-004 sidecar
  `midigenesis.r6.brief_targets.v1` (tempo_bpm, metre, key, length_bars, sections[{name, bars}], hints.genre); tempo
  20..300, metre n/d, sections sum to the length; else exit 5 (4 when not JSON or not one of the two schemas).
- **Flow record**: checkpoint draft key `studio.song` of the draft branch, schema `mg.studio.song/1`: `reached`,
  `attempt`, `source`, `fallback`, `generation_plan_sha256`, `revision`, `session`, `approved`, `abandoned[]`.
- **Song flow result** (`result` of `song create`): `step` (brief|plan|review|generate|approve), `outcome`
  (reached|awaiting_approval|approved|would_send), `draft` (branch name), `brief_sha256`, `plan {attempt, source
  (model|offline_fallback|offline), text_sha256, divergences[]}`, `generation_plan_sha256`, `revision {branch, id,
  content_hash}`, `provider {class, name, is_mock}` (absent offline), `fallback {used, reason}`, `calls`, `seed`,
  `abandoned[]` (attempt ids), `resumed`, `review {restored[], not_restored[{field, reason}]}`, `output`/`plan_output`
  (`writeOutput` records), `genre {requested, used, fallback_announced, default, available[]}` (the brief's genre preset id, the preset
  the realisation used, whether a different preset was announced, the build's default preset and every preset id;
  requested "" when the brief names none; read by E65/MG-819).
- **Status result** (`song status`): `step` (last reached, "" when none), `flow_step` (flowSnapshot), `draft` ("" when
  none), `brief_saved`, `approved`, `plan`, `revision`, `note`.
- State transitions: brief -> plan -> review -> generate -> approve; resume derives the step from the stored records.
