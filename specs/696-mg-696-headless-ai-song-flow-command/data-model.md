# Data model: MG-696

- **Brief file** (input): JSON `{title?, prose, tempo, metre, key, bars|length, sections[{name, bars}]}` (R6-004 sidecar
  fields); tempo 20..400, metre n/d, sections sum to the length; else exit 5.
- **Song flow result** (`result` of `song create`): `step` (brief|plan|review|generate|approve), `outcome`
  (reached|awaiting_approval|approved), `draft` (branch name), `brief_sha256`, `plan {attempt, source
  (model|offline_fallback|offline), text_sha256, divergences[]}`, `generation_plan_sha256`, `revision {branch, id,
  content_hash}`, `provider {class, name, is_mock}` (absent offline), `fallback {used, reason}`, `calls`, `seed`,
  `abandoned[]` (attempt ids), `genre {requested, used, fallback_announced, default, available[]}` (the brief's genre preset id, the preset
  the realisation used, whether a different preset was announced, the build's default preset and every preset id;
  requested "" when the brief names none; read by E65/MG-819).
- **Status result** (`song status`): `step`, `draft`, `brief_saved`, `plan.text_sha256`, `revision`, `note`.
- State transitions: brief -> plan -> review -> generate -> approve; resume derives the step from the stored records.
