# Data model: E17 migration (MG-932)

## Realisation record (step `record`, `mg.entry.e17.record/1`)
unit (`<plan_set>/<song>/s<seed>/<mode>`), smf_sha256, assert_ok, notes_sha256, smf_notes_match, identity_same,
overlap_rewrites, identity_check (`holds by construction` | `computed`), scope, default_scope, sep1, boundaries[],
metrics{}, transition_counts (object or null, never {}), track_notes{}, transition_fallback, density_problems[],
mg766_differs (true|false|null), mg766_reason (string|null). A unit with a crashed or timed-out call has no record
(excluded, listed by the runner).

## Boundary row
index, section_after, subtype, hit (1 only for PAC|IAC|HC), defined (subtype not null), pitch_jump_semitones,
harmonic_continuity, density_step_signed, density_step_abs (null when the SMF density differs from the reported value by
more than 1e-9).

## Song table
song -> mode -> {rate, undefined, secondary means} as seed means (seed_values/song_table).

## steps.json additions
calls with steps `help`, `snapshot`, `analyze_scored`, `analyze_default`, `snapshot_off`, `record`; units with plan set
(`original`|`variant`), song, seed, mode; step files: SMF copies and record answers.

## Run files
realised/<plan_set>/<song>_<mode>_s<seed>.mid (stored songs), the C13 raw table, result.json.
