# Data Model: MG-187

- **Context arguments** (shared with MG-188/189): `key` {`tonic` 1..3 chars `^[A-G](#|b)?$`, `scale` 1..32}, `meter`
  {`numerator` 1..32, `denominator` enum 1,2,4,8,16,32}, `bpm` 20..400, `start_bar` 1..1000, `bars` 1..64, `chords` array
  <= 64 of strings 1..32, `low`/`high` 0..127, `role` enum of 13 role names, `seed` 0..9007199254740991.
- **Run arguments**: context + `strategy` (`^[a-z][a-z0-9_]{0,63}$`) + `params` array <= 32 of {`name` `^[a-z][a-z0-9_]{0,31}$`,
  `value` number}.
- **Note item**: `start`, `duration`, `end`, `bar` (1-based), `tick_in_bar`, `pitch`, `velocity`.
- **Provenance**: `tool`, `tool_version`, `strategy`, `version`, `category`, `seed`, `substream`, `params` (object name → value),
  `method_origin` (<= 512), `context` {`tonic`, `scale`, `meter`, `bpm`, `ppq`, `start_bar`, `bars`, `low`, `high`, `role`,
  `chords` (symbols used)}, `fingerprint` (64 hex).
- **Run result**: `notes` (<= 3000), `note_count`, `provenance`.
- **Describe result**: `id`, `name`, `version`, `category`, `roles`, `description`, `method_origin`, `params` [{`name`, `min`,
  `max`, `default`, `description`}], `enabled`.
- **Apply arguments**: `session_id`, `project_id`, `candidate_id`?, `base_revision` (`^r1-[0-9a-f]{64}$`), `track` (1..64),
  `strategy`, `seed`, `section` (1..64) xor (`from_bar`, `to_bar` 1..100000).
- **Apply result**: candidate (`candidate_id`, `project_id`, `base_revision`, `revision`), `notes_added|removed|modified`,
  `provenance` {`strategy`, `version`, `seed`, `track`, `section`, `from_bar`, `to_bar`, `transaction` (the JSON applied)}.
