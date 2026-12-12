# Contract: studio theory commands (MG-757, R6-218)

The headless reach of the theory checkers and the key module through the one studio command table (R6-061,
`mg.studio.cli/1`). Handler `src/cli/studio/studio_theory.cpp` (mg_studio_cli, Qt-free). Feature spec:
`specs/757-mg-757-studio-theory-cli/`. Experiments E51 and E52 run these commands only through the studio CLI; the
legacy `midigenesis` program has no theory command.

All three commands read the song given by `--input FILE` (.mgl, .mid, .mgproj; MGL compiled with `--seed`, default 1)
or `--project DIR` (`--branch`), write nothing to the workspace (side effect `read`, no base revision), make no
outbound connection and spend nothing. Exit codes are the R6-061 table only; verdicts are `result.outcome`, never an
exit code.

## `studio theory check [--rules all|<id>[,<id>...]]`

Rule ids: the eight definitions-reading ids (`vl.*`, `theory::voiceRuleIds()`), the six metric-reading ids
(`metric.voice.*`, `theory::metricVoiceRuleIds()`) and `cad.type` (the cadence checker). Default `all`.

Result `mg.studio.theory_check/1`:

| field | meaning |
|---|---|
| `rules` | the selected ids in canonical order (definitions, metric, cadence), no duplicates |
| `families.voice` | `mg.theory.voice_report/1` of `checkVoiceLeading` over `voicedPassageFromComposition` (product role order), restricted to the selected `vl.*` ids; or `{error: {code, message}}` when the passage or the checker refuses (for example `theory.voice_not_monophonic` on polyphonic tracks) |
| `families.metric` | `mg.theory.metric_report/1` of `checkVoiceLeadingMetric`, findings restricted to the selected `metric.voice.*` ids; observation counts unchanged |
| `families.cadence` | `mg.theory.cadence_result/1` of `checkCadences` (both modes) when `cad.type` is selected; or `{error: {code, message}}` |
| `outcome` | `findings` when any family report holds a finding (voice, metric, either cadence mode), else `clean` |

A family with no selected rule is omitted. Each family is byte for byte the product's canonical JSON. Errors:
`studio.usage.rules` (exit 2, unknown id; nothing computed); input errors keep their R6-061 classes (3, 4, 5).

## `studio theory key [--mode shipped|notes_only] [--profile kk|temperley] [--bass-weight W]`

The options go unchanged to `analysis::keyOptionsFromJson` and `estimateKeyWith` (MG-736). Result
`mg.studio.theory_key/1`: `options` (as given), `key` (the module's canonical JSON), `outcome` `defined` | `undefined`
(the module's `defined`). Errors keep the module's codes and map to exit 2: `key.unknown_option` (unknown mode or
profile; `as` stays refused until MG-876 passes) and `key.invalid_option` (bass weight not a finite number > 0).

## `studio theory export-notes [--passage-id ID] [--out FILE [--overwrite]]`

Result `{notes, output?}`. `notes` is the plain note list `mg.theory.notes/1` that the reference checkers read:

| field | rule |
|---|---|
| `passage_id` | `--passage-id`, else the song title |
| `ppq`, `meter` | the time map's resolution and the meter of bar 1 |
| `bars` | last note end divided by the length of bar 1, rounded up |
| `voices` | pitched tracks with notes that are not percussion (channel 10, Drums or Percussion role), in track order: `name` (track name), `rank` (order), `profile` `song.track`, `range` [0, 127], `notes` `{tick, dur, pitch}` sorted by tick then pitch |
| `chords` | the chord map: `{tick, dur, roman, symbol, root_pc, pcs, bass_pc (root when the chord has no bass), seventh_pc (4th pitch class or null)}` |
| `key` | `{tonic_pc, mode}` when the song declares its key, else null |
| `phrase_ends` | empty |
| `not_carried` | the fields the song does not carry: `chords` (no chord map), `key` (undeclared), and always `phrase_ends`, `profile`, `range` |

A standard MIDI file carries no chord map, key signature (the fixtures write none), phrase ends or range profiles; the
export states this in `not_carried` instead of inventing values. With `--out` the canonical bytes (sorted keys,
compact, final LF) are written through the shared output rules (`studio.output.exists`, `studio.output.inside_project`:
exit 7; missing folder: exit 3); `output` is `{format, bytes, sha256, written}` and never carries the path.

## Independence and tests

Product code and these tests never read the Python reference checkers or their outputs (rule B5). CTest
`cli.r6_theory_check`, `cli.r6_theory_key` (the 24 R6-004 songs equal an mg_core oracle reading the same file; three
songs also equal committed goldens under `tests/r6/theory/cli/goldens/`) and `cli.r6_theory_export_notes` (fixture SMF
and MGL passages equal their note-list files on every carried field).
