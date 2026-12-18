# Data model: mg.factory.parity/1

- `schema`, `rules` (judge-400), `constants_sha256` per profile, `version`
- `inputs[]`: {profile, catalogue_sha256 (sorted file list hash), status_sha256, overrides_sha256|null}
- `rows[]`: {profile, number, recorded {state, rules[]}, rejudged {state, rules[]}, outcome agree|differ|override|
  import|missing, notes[] (reasons_differ, midi_mismatch, cause), midi_equal true|false|null, override {rule, author,
  reason_sha256}|null}. Rows ordered by profile, then number.
- `totals[profile]`: {songs, agree, differ, override, import, missing, midi_equal, midi_differ}
- `fake_run`: {cells, sent, delivered, held, refused, stopped, rerun, joins {seam kinds}, attempts, differences[]}|null
- `backend`: "fake" | "none", `real_calls`: 0
- `sha256`: digest of the body without itself
