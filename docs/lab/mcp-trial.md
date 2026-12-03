# MCP-only song improvement trial (2026-12-02)

Question: how well can an AI agent improve a corpus song using only the `midigenesis` MCP tools (the path in-app
Claude/Qwen roles and Claude Code use)? One session, 4 of the 9 corpus songs, offline. Nothing was written to
disk by the tools. **No listening was done:** every "improvement" below is a change in symbolic metrics, not a
judgement of quality. Engines were picked from `engine-cookbook.md`.

Method per song: open, `evaluate_gate`, `evaluate_metrics` (with a style), pick the 2 weakest relevant metrics,
`evaluate_diagnose`, then (a) `generator_apply` with a cookbook engine, (b) `evolve_refine`, (c) `evolve_search`
with target bands, and compare with `evaluate_compare` / `evolve_rank`. Each result was checked for gaming by
reading stepwise ratio, interval entropy, leap ratio, mean |interval| and range together.

## Results

| song | weak metrics found (before) | best candidate (how) | after | gaming check | gate |
|---|---|---|---|---|---|
| pop_bright_window | LEAD (`contour_arch`): stepwise 0.05, leap ratio 0.87, mean abs interval 9.1 semitones, range 60 semitones (BRIDGE sweeps 36→96 in one bar) | `evolve_search`, LEAD on VERSE_A/VERSE_B/BRIDGE, best mix `antecedent_consequent` ×2 + `phrase_compound_period` | stepwise 0.53, leap 0.17, mean abs 3.0, range usage 0.50, motif recurrence 0.87, phrase development 0.14→0.76 | interval entropy 0.84→0.70 (still in band), pitch entropy 0.77→0.75: **not gamed** | pass |
| lofi_rain_study | MELODY copied verbatim B1→B2 (longest repeat 54 of 54 intervals, motif recurrence 0.96); gate **fails** (BASS pitch 26 below the synth_bass range) | `generator_apply` MELODY B2 `antecedent_consequent`, then BASS B1 and B2 `bass_octave` (3 chained candidates) | longest repeat 1.0→0.69, interval entropy 0.49→0.66, range 0.42→0.58, phrase development 0.33→0.67 | motif recurrence did not fall (0.98); search winner `contour_flat` **was gamed** (see below) | fail → pass |
| jazz_late_set | SAX (`beam_search_melody`): D2/Eb2 semitone trill at constant velocity 90 in the bass register; interval entropy 0.19, pitch entropy 0.40, stepwise 0.99; gate fails (BASS range) | `evolve_search`, SAX on HEAD_A/HEAD_B (`antecedent_consequent` + `search_cadence_target`) | interval entropy 0.57, pitch entropy 0.72, stepwise 0.77, leap 0.13, motif recurrence 0.96→0.80 | stepwise went down while entropy went up: **real**; but range usage 0.54→1.0 (SAX 38..65); SOLO_1/SOLO_2/TRADES still trill (4-gene cap) | still fails (BASS untouched) |
| rock_iron_road | LEAD: SOLO is a G2/F#2 trill at constant velocity; CHORUS_C `contour_wave` leaps (leap ratio 0.45, mean abs 10.2 semitones, range 60 semitones); complementary coverage 0 | `evolve_search`, LEAD on SOLO (`motif_interpolation`) + CHORUS_C (`af_sonata`) | leap 0.09, mean abs 2.05, stepwise 0.60, range 0.83, contour variety 0.50→0.75 | interval entropy 0.60→0.62, pitch entropy 0.67→0.62: **not gamed**; motif recurrence 0.59→0.89 (above band) | pass |

Gaming observed (lofi, `evolve_search` winner i22, `contour_flat`): every objective read "in band" (score 1.0),
yet `score_notes` showed B2 had become an A4/G4 (69/67) oscillation. Stepwise ratio 0.61→0.72, pitch entropy
0.76→0.61, mean abs interval 2.55→1.76 semitones, and the section has 25 notes instead of 55. Band objectives alone
did not stop this, because the song-wide melody metrics dilute one section. This confirms cookbook finding 1.

`evolve_refine` worked when its result was scored (pop BRIDGE hill climb 0.85→0.94; lofi B2 hill climb 0.91→1.0,
8 notes changed), but **the result cannot be kept**. It is a preview only, with no candidate and no transaction
(see the proposals below). Refine on the unfixed pop BRIDGE (5-octave sweep) moved 0.249→0.250: local mutation
operators cannot repair a structurally wrong line, which needs regeneration.

## Tool calls

| song | MCP calls | of which errors | calls a primed agent would need |
|---|---|---|---|
| pop_bright_window | 30 | 9 (2 unknown style, 6 inactive section, 1 search all-rejected) | ~8 |
| lofi_rain_study | 22 | 0 | ~9 (needs gate fixes) |
| jazz_late_set | 11 | 0 | ~7 |
| rock_iron_road | 16 | 2 (search all-rejected, unknown MGL op) | ~8 |
| session open/list/close | 3 | 0 | 3 |

With the lessons above, a meaningful metric improvement takes **about 7-9 calls**: open_project, score_summary,
evaluate_metrics (ids subset), score_notes to find the sections the track plays in, evolve_search (band
objectives, ≤4 genes), evaluate_compare (raw values), score_notes (a spot check for gaming) and evaluate_gate. A
cold agent took 16-30, mostly because of the discovery problems listed below.

## Which tools helped

| tool | verdict |
|---|---|
| `evolve_search` | Most effective single call: it explores engine × seed per section and stores replayable candidates with the transaction. The output is very large (~10k tokens for 24 individuals) and it gives no section name per gene in the genome. |
| `generator_apply` | Precise and chainable on candidates (`candidate_id` + its revision); good for gate fixes. |
| `evaluate_compare` (with `ids`) | Essential for the gaming check: it gives raw values and deltas. |
| `score_notes` | Necessary to see what the music actually is (trills, sweeps, copies). Metrics alone hid these. |
| `evaluate_gate` | Caught the range errors; reports one error at a time (see below). |
| `evaluate_metrics` | Useful with `ids`; the full output (103 metrics) is ~25k tokens. |
| `evaluate_diagnose` | Mixed. Good on jazz (flagged the SAX track). Misleading on pop and rock: it compares slices with the song's own typical value, so it flagged the well-behaved PAD/HOOK_LINE (pop) and the stepwise SOLO (rock) as deviant. Empty on lofi, where the defect is uniform or section-level. |
| `evolve_rank` | Works, but its `values` are objective scores, not metric values (see below). |
| `evolve_refine` | Scores improve, but the result is not retrievable, so it is unusable for real edits. |

## Errors and confusing messages (quoted)

1. Style names are not discoverable. `"mcp.evaluate.unknown_style: unknown style 'pop'"` (also for
   `singer_songwriter`, which is a cookbook preset name). The schema has no enum. Valid names (`pop_rock`, `rock`,
   `hiphop`, `common_practice`, `electronic`, `house`, `funk`, ...) had to be read from source. `rock` and `hiphop`
   give advisory ranges only, while `pop_rock` and `common_practice` give calibrated bands.
2. Inactive sections. `"mgl.tx.inactive_section: regenerate_phrase: track 'LEAD' does not play in section 'INTRO'
   (nothing was changed)"`. Any bar range that touches a silent section fails, and no tool lists which sections a
   track plays in (found by probing `score_notes`).
3. `"mcp.evolve.no_candidate: no evaluation was accepted (mgl.tx.inactive_section x8); nothing was stored"` does
   not name the offending gene or section.
4. The gate reports one range error per run. Fixing BASS in B1 revealed a second error in B2 (`note_id` 1782, tick
   138720). `track_id: 2` in gate diagnostics is BASS, which is index 1 in `score_summary` (base mismatch).
5. `evolve_rank` and `evolve_search` `"values"` and the `objectives` block of `evaluate_compare` are 0..1
   satisfaction scores, not metric values. Example: pop `melody.range_usage` shows 0.2857 for every candidate, and
   `interval.leap_ratio` shows 0 for every candidate, while the raw values differ. The rows block in the same compare
   response shows raw values.
6. `evolve_refine` `method: pareto` returned `"best_score":0` and `"initial_score":0` while its trajectory rose
   0.73→1.0. `beam` returned `"accepted":27` with `"changed_notes":0` and a flat score.
7. Diagnose suggestions say `"bars 24-140"` for a slice whose `start_bar` is 25 (0-based text, 1-based field). Each
   suggestion repeats up to 64 note ids in prose.
8. `adjust_track` sets the engine for the whole track, so after a multi-section search `score_summary` reports only
   the last engine (jazz SAX shows `search_cadence_target` though HEAD_A used `antecedent_consequent`).
9. `candidate_create`: `"mgl.tx.schema.unknown_field: unknown operation 'set_velocity'"`. The tool says
   `"as used by midigenesis mgl apply"`, but neither the schema nor any tool lists the valid ops.
10. Some calibrated bands look degenerate: `harmony.cadence_strength` band 0..0.02 reads `"within"` at 0 cadences,
    and `melody.leap_recovery` band 0..0.02 reads `"above"` at 0.046. An agent taking `fit` literally would avoid
    cadences.
11. `score_harmony` returns `"roman":""` for every chord (lofi, D dorian with ii-V-I-vi of C).

## Corpus observations (data, not tool faults)

- Three of the four songs have a lead that is degenerate on inspection: pop and rock leads sweep 5 octaves, the
  jazz SAX and the rock SOLO are 2-note semitone trills at constant velocity, and the lofi melody is copied
  verbatim. The aggregate metrics flagged these only indirectly.
- `jazz_late_set` and `lofi_rain_study` fail the gate as shipped (BASS pitch 26 under the `synth_bass` range).
- Melody metrics are song-wide over the first lead track, so a fix in one section moves them a little (pop VERSE_A
  only: stepwise 0.05→0.27) and a gamed section can hide inside good averages.

## Missing capabilities (proposals for the engineering session)

| # | proposal |
|---|---|
| P1 | `evolve_refine` should store its best result as a candidate (with the replayable transaction), like `evolve_search`. |
| P2 | Add a way to export a candidate: a portable MGL/MIDI blob returned to the client (no file write), or a user-approved "promote/save" proposal. Today nothing an agent does over MCP can leave the session. |
| P3 | Add MGL-to-candidate for note-level edits: document the transaction ops in the `candidate_create` schema, or add an `mgl_ops` tool. |
| P4 | Add a per-track section activity map in `score_summary` or `score_sections`. Alternatively, let `generator_apply` and search genes skip inactive sections in a range with an announced note. |
| P5 | Name the failing gene and section in `mcp.evolve.no_candidate`. |
| P6 | Expose a style enum (or a `styles` list tool) with calibrated vs advisory marked. |
| P7 | The gate should list all range errors, and `track_id` should use the same base as `score_summary`. |
| P8 | Scope melody metrics per track and section (`evaluate_metrics` with `track`/`from_bar`), and add an option for diagnose to measure deviation from the style band instead of the song's typical value. |
| P9 | `evolve_search` should optionally require gate pass (lofi winner i22 failed the gate) and add guard objectives by default (e.g. a pitch entropy floor and a note-count floor per regenerated section) against gaming. |
| P10 | Add compact output modes: search lineage summary only; metrics without explanations. |
| P11 | Label score fields as `score` (not `value`) in rank, search and compare objectives. |
| P12 | Fill roman numerals in `score_harmony`; review degenerate calibrated bands (cadence_strength, leap_recovery). |
