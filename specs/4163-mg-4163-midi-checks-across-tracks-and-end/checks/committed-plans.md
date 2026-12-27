# Committed plans before and after the new checks (MG-4163, SC-004)

**State on 2026-12-23**: both lists are measured. Section 3 was written as a prediction before any build held this change;
section 4 is the run of the combined build, and it matches the prediction.

## 1. What was read

- Plans: the 278 files that `git ls-files 'tests/fixtures/*.mgl'` lists on fix/small-ends-before-gate (0c5d36bd82). Two of
  them, `lanes/pressure-kick.mgl` and `lanes/pressure-kick-quiet.mgl`, are newer than fb5dd0b012; the others are unchanged
  since then.
- For each plan: `midigenesis mgl compile PLAN --out x.mid`, then `midigenesis validate x.mid`. Offline, default seed.
- Program "before": the finished copy of fb5dd0b012, C:/GIT/MidiGenesis-tmp/studio-fb5dd0b012/bin/midigenesis.exe, sha256
  `5ccb79a6cc3afc23e083a45ceec8953c4cc1041c6ee193b2bb70df1923708c2d`, as in that folder's SHA256SUMS.
- Second run with a later finished copy that also lacks this change, studio-5a4c65af3e (sha256
  `210ecea6957e54d25457de5829f9d6f7155c27f8b53141453ba30be340c4d600`): all 251 MIDI files byte for byte the same and all
  lines the same. So up to 5a4c65af3e nothing else on main changes this list.
- Raw lists, one line per printed line (plan, exit of compile, exit of validate, text), in
  C:/GIT/MidiGenesis-tmp/committed-plans-4163/: `before-fb5dd0b012.tsv` (293 lines, 278 plans, sha256
  `5806c81ac87d642e5cc37e2f11f8beccfd143f22eb4be07f36493220fe5c119a`), `later-5a4c65af3e.tsv` (the same bytes).

## 2. Before

| Plans | What `validate` printed |
|---|---|
| 27 | nothing: the plan does not compile, so there is no MIDI file (named below) |
| 237 | only the closing line `tracks=N ppq=P` |
| 14 | the closing line and the 15 warnings of the next table |

251 + 27 = 278. Every `validate` ended with exit 0. No line of the three new kinds exists before.

| Plan under tests/fixtures | Warning before |
|---|---|
| lanes/pressure-kick.mgl | `import.bass_from_register` (GTR) |
| lanes/pressure-kick-quiet.mgl | `import.bass_from_register` (GTR) |
| mgl/lint/songs2/cinematic_first_light_E.mgl | `import.bass_from_register` (LOW) |
| mgl/lint/songs2/cinematic_first_light_H.mgl | `import.bass_from_register` (LOW) |
| r6/main/songs/main-22.mgl, main-23.mgl, main-24.mgl | `import.bass_from_register` (CELLO), one each |
| r6/album-reuse/songs/main-22.reuse-1.mgl, main-22.reuse-2.mgl, main-23.reuse-1.mgl, main-24.reuse-1.mgl, main-24.reuse-2.mgl | `import.bass_from_register` (CELLO), one each |
| screen_modes/long_ref.mgl | `import.key_untrusted` (63%) |
| screen_modes/quote_song.mgl | `import.key_untrusted` (53%) and `import.bass_from_register` (LEAD) |

Plans without a MIDI file (they test refusals, or are not whole songs):
mgl/cli/fix_preview, parse_error, refused_compile, semantic_error; mgl/format/extended.canonical, extended.loose;
mgl/lex/comment_only, comments_lines, empty, numbers_fractions, punctuation_ranges, strings_escapes, symbols_chords;
mgl/lint/p1a/duplicate_names, too_many_tracks; mgl/lint/rules/channels_budget_pos, names_duplicate_pos;
mgl/mg1959/style_dup, style_long; mgl/patch/patches; mgl/register_planner/broken; r7/plan/p1_zero_bars, p2_bad_energy,
s1_themes, s2_crlf, s3_nosection, s4_rounding.

## 3. Expected after (prediction, not measured)

A small reader written apart from the product (`predict.py` in the folder above) applied the rules of FR-001, FR-004 and
FR-005 to the 251 MIDI files of section 2. It finds 4 new lines in 3 plans and nothing in the other 248:

| Plan under tests/fixtures | New line expected | Why, in the file |
|---|---|---|
| mgl/decompile/rich_composition.expected.mgl | one `warning [score.overlap_across_tracks]`: key F5, channel 1, tracks 'LEAD' and 'LEAD_overlap', tick 1000 | LEAD holds F5 from tick 960 to 1920, LEAD_overlap plays F5 from 1000 to 1100 on the same channel. The plan says this on purpose (its track is named so). |
| mgl/mg1424/edo19.mgl | two `note [import.track_split_by_channel]`: 'MELODY' on channels 1, 6 and 'CHORDS' on channels 2, 4, 5 | The tuned song spreads a part over free channels for its pitch bends; it opens as 7 parts, before and after. |
| mgl/text/time_and_groups.mgl | one `note [import.tempo_inside_bar]`: bar 10, beat 2, tick 24720 | `TEMPO 96.5 BPM AT BAR 9 BEAT 5/2`. The file stores whole microseconds, so the note will read 96.4999 BPM. |

Not expected to change: the 15 warnings of section 2 (none of their codes is touched, and only the two new codes print as
notes), every `tracks=N ppq=P` line, every exit code and the 27 plans without a MIDI file. In the 251 files only
rich_composition has two tracks with notes on one melodic channel, so no other plan can get the overlap warning.

This branch changes nothing under src/mgl against fb5dd0b012, and its changes to the MIDI writer (MG-4193, MG-4123) act
only on values out of range and on songs with fitted words, so the MIDI files should be the same bytes. A combined build
may hold further changes; that is what the run shows.

## 4. After

Run on 2026-12-23 with `midigenesis.exe` of the combined build of integ/round3-small, twice: at 04e0c32c4d and at
fd41692173 (both in .claude/worktrees/integ-q-merge, build/windows-msvc-ninja/Release; the program's sha256 was not
written down at the time). Both runs gave the same `lists.tsv` (297 lines, 251 MIDI files, sha256
`be3b0830f65eda0635dce7f6922437d40a3bcf475726da232bc5122d4c5e6d03`). Folders:
C:/GIT/MidiGenesis-tmp/batch-p-logs/mg4163-committed-plans-04e0c32c4d/ and .../mg4163-committed-plans-fd41692173/ (lists.tsv,
compare-before.txt).

`run.sh --compare before-fb5dd0b012.tsv lists.tsv` shows only added lines, no removed one:

| Plan under tests/fixtures | Added line |
|---|---|
| mgl/decompile/rich_composition.expected.mgl | `warning [score.overlap_across_tracks] same key F5 on channel 1 sounds in tracks 'LEAD' and 'LEAD_overlap' at once; the first note-off ends both (track 11) @tick 1000` |
| mgl/mg1424/edo19.mgl | `note [import.track_split_by_channel] file track 2 'MELODY' plays on channels 1, 6; it became the parts 'MELODY ch1', 'MELODY ch6'` |
| mgl/mg1424/edo19.mgl | `note [import.track_split_by_channel] file track 3 'CHORDS' plays on channels 2, 4, 5; it became the parts 'CHORDS ch2', 'CHORDS ch4', 'CHORDS ch5'` |
| mgl/text/time_and_groups.mgl | `note [import.tempo_inside_bar] tempo change to 96.4999 BPM at bar 10 beat 2 (tick 24720) is inside a bar; it is kept at its tick` |

These are exactly the 4 lines in 3 plans of section 3, each of one of the three kinds, so SC-004 is met and the prediction
holds. No other line, exit code or plan changed.
