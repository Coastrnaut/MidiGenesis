# Data model: MG-1110

## Rules (`mg.audit.rules/1`, JSON)

| Field | Type | Rule |
|---|---|---|
| `schema` | string | `mg.audit.rules/1` |
| `rules_version` | string | e.g. `rev 2026-12-09b (dev fixture)` |
| `rules_doc_sha256` | hex64 | sha256 of the research rules document it encodes |
| `text.line` | [p, q] | flag when q x i >= p x u (rev b [1, 2]) for T1, T2, T3 |
| `text.t5_line` | [p, q] | T5 review line |
| `text.t3_hard_min_words` | int >= 0 | 20 in rev b; 0 = always hard |
| `text.t5_enabled` | bool | false in the 88ef63c85 fixture |
| `text.mask_steps` | list of names | subset of key_of, key_quality, note_octave, digits, number_words, collapse, in that order |
| `melody.window_notes` | int | 6 (exemption window) |
| `melody.m2a_hard_notes` | int | 8 |
| `melody.m2a_review_notes` | int | 7 |
| `melody.m2b_review_notes` | int | 10 |
| `melody.m2b_chain_min`, `m2b_chain_max` | int | 6, 9 |
| `melody.m2c_window_notes` | int | 12 |
| `melody.e3_chords` | list of pitch-class interval sets | the closed list of RULES 3 |
| `corpus.run_notes` | int | 16 |
| `corpus.rest_bridge_ticks` | int | 960 |

Unknown fields are refused (`evidence.validation.rules`), so a typo cannot silently disable a measure.

## Brief set (`mg.audit.briefs/1`, JSON)

- `items`: list of item objects: `id` (string, unique), `class` (`brief`, `pilot`, `rc1_tuning`, `rc1_holdout`,
  `rc1_paper`, `rc1_experiment`, `prompt_kit`), `slot` (int, unique, briefs only), `a1`, `a10` (strings, optional for
  sources), `metre` ("4/4" etc., default 4/4), `themes` (list of lists of events: `{"p": 76, "d": 480}` or `{"r":
  240}`; ticks at 480 PPQ).
- Validation: unique ids and slots; pitch 0..127; durations > 0; valid UTF-8.

## Note list (internal canonical form)

Notes (pitch, onset, duration) at 480 PPQ in onset order plus `bridge` ticks. Chains are maximal runs where each gap
(next onset - previous end) <= bridge. From the note list only: tokens, windows, canonical strings.

## Pair result (`audit measure`, `mg.audit.measure/1`)

`text`: per field (`a1`, `a10`, `a1a10`): `t1`, `t2`, `t3_t1`, `t3_t2`, `t5` as `"i/u"` or `"n/a"`; `words` [a, b];
`t4` bool; `flags` list of `{code, tier}`. `melody`: `m2a_8`, `m2a_7`, `m2b_10`, `m2c_12` counts; `read_list` [a,
b]; `flags`. No text.

## Report (`mg.audit.report/1`)

`tool_version`, `rules_sha256`, `rules_doc_sha256`, `rules_version`, `briefs_audited`, `pairs` (per source class),
`flags` (per code and tier: count), `maxima` (per measure and source class: fraction or count), `read_list` (count),
`corpora` (per id: items, `m2a_sha256` of its file), `note` ("counts only; the screen is not a proof of
originality").

## Flag log line (custodian-only, JSON lines, compact sorted keys)

`flag_id`, `rules_sha256`, `tool_version`, `code`, `value`, `slot`, `brief_sha256_before` (sha256 of the item's
canonical compact JSON), `match_class`, `match_hmac`, `fingerprint_hmac` (M2 only, list), and empty `disposition`,
`reason`, `brief_sha256_after`, `date` for the custodian.

## Fingerprint folder

`m2a.txt` (sorted unique HMAC hex of every live `corpus.run_notes` window, LF), `map.tsv` (`fingerprint_hmac`,
`source_file_sha256`, `item_hmac`; header line; sorted), `manifest.json` (`schema` `mg.audit.fingerprints/1`, `corpus`
id, `inputs`, `melodies`, `melodies_under_6`, `windows`, `exempt_windows`, `run_notes`, `rest_bridge_ticks`,
`m2a_sha256`, `map_sha256`, `rules_sha256`, `tool_version`).
