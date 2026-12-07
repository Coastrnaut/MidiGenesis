# MG-725 red team: dispositions (one row per finding)

- Feature: MG-725 (R6-176), frozen theory definitions and constructed labelled fixtures. Merged to main at 3ddde9ea
  and gated by the lead's batch gate (the ledger record follows in its own commit; at c30e10b3 the ledger still shows
  MG-725 pending). The definitions were frozen at d319fe3c (sha256 c89e75d8, `tests/r6/theory/fixtures/manifest.json`).
- Findings: `.claude/worktrees/research-paper/out/mg725-redteam/findings.md` (research blind red team, 2026-12-05;
  2 blockers, 13 major, 10 minor). Numbers below are the finding numbers in that file.
- Follow-up id: **MG-874** "MG-725 red-team follow-up" (reserved by the lead; appended to the ledger in the amendment
  window). MG-725's gated spec and the frozen definitions are not edited: a changed rule is a new definitions file
  under MG-874 (definitions header and section 14).
- Rule (owner 2026-12-05): **fixed** cites file:section @ commit; **deferred** names the follow-up id and its deferred
  line; **rejected** gives a reason. "Partly fixed" rows cite what landed and defer the rest to MG-874; they are counted
  under deferred because the finding is not closed.

Abbreviations: TD = `docs/lab/engineering/rounds/round6/contracts/theory-definitions.md`, TF = `docs/lab/engineering/rounds/round6/contracts/theory-fixtures.md`,
SP = `specs/725-mg-725-frozen-theory-definitions-spec-and-constructed-l/spec.md`. Every TD/TF/SP citation is the
frozen text @ d319fe3c (all fold-in edits landed in that commit; checked against the draft 7f66a6ac). "TD 16" is the
deferred list in the frozen definitions; "SP fold-in" is SP "Red-team fold-in and follow-up (2026-12-05)".

| id | severity | disposition | evidence or reason |
|---|---|---|---|
| 1 | blocker | fixed | TD 3 worked example 3b (alternative is now U A4 -> E5, L D4 -> A3, 7 -> 19 contrary) and TD 13 table row `hn.fifth_to_twelfth_contrary`; TF 7 case list and TF 10 ("3b and its contrary alternative") @ d319fe3c |
| 2 | blocker | fixed | TD 12 "Output and scoring" (correct when the key is in `acceptable`; empty `acceptable` means only null is correct; tied results; `construction_key` not a required output; all voices, tick 0, bar 1 beat 1) and TD 15 match rule ("`key.estimate` results are scored by section 12"); TF 5 (`construction_key`, `expected`) and TF 8 K5/K6 (a key is expected; only chromatic expects null) @ d319fe3c |
| 3 | major | fixed | Fix option 2 of the finding adopted: TD 2 "Input scope (convention)" (input quantised and legato; performed MIDI needs a declared, versioned preprocessing step) @ d319fe3c. The preprocessing itself is named for MG-742 in TD 16; MG-742 has no spec yet, so carrying it into MG-742's scope is listed under MG-874 below |
| 4 | major | deferred (MG-874) | Not changed: D1 kept (TD 6 Decisions and TD 14 D1 now state the articulation dependence) @ d319fe3c. Deferred line: TD 16 item 1 and SP fold-in "M4". Missing: time-based persistence reading of crossing, and the fixture pair (crossed whole note vs re-struck crossed quarters, same label) |
| 5 | major | partly fixed; rest deferred (MG-874) | Fixed: TD 9 steps 1-3 (n = last onset in the ending span, may be held; resolution = first different pitch within one beat), TD 10 (same steps for sevenths), worked example 9d (retardation resolved) @ d319fe3c; this also removes the retardation and held-seventh false positives. Not fixed: (a) the "left by a non-step inside the ending span" clause, so the ornamented case (B4, A4 eighth, G4 at tc) is still unchecked (TD 16 item 4, SP fold-in "M5 clause"); (b) the appoggiatura case (B4 -> D5 eighth at tc -> C5) is still a finding, because r is the first different pitch (D5); the proposed text had the same gap and it is not listed in TD 16; (c) fixtures `hn.lt_retardation`, `hn.seventh_suspended` and positive `lt.passing_away` not added (TD 16 item 6 covers the retardation and suspended seventh; `lt.passing_away` is not listed) |
| 6 | major | fixed | TD 9 step 2 (a rest within [tc, tc + 480] before a new pitch ends the line: no finding), TD 10 (applies steps 2-3), worked example 9e, TD 13 `hn.lt_line_ends`; TF 7 (`lt.rest` removed, `hn.lt_line_ends` added) @ d319fe3c |
| 7 | major | fixed | TD 9 step 4 (exception only into I (i)) and Decisions ("a deceptive V -> vi needs 7 -> 8"), worked example 9f (V -> vi, finding); TF 7 positive `lt.inner_down_not_i` (planted into iii) and 9f as a development passage (TF 10) @ d319fe3c |
| 8 | major | fixed | TD 2 "Chord map" (out-of-vocabulary romans and chord-map gaps are `unknown`; touching boundaries reported `not_applicable`, reason `unknown_chord`); TD 11 (unknown spans give `unknown_chord`) @ d319fe3c |
| 9 | major | fixed | TD 3 and TD 4 definitions (octave-shift exception: both motions whole octaves), worked example 3d, TD 13 `hn.octave_shift_fifth`; TF 7 `hn.octave_shift_fifth` (two-voice) @ d319fe3c |
| 10 | major | deferred (MG-874) | Only documented: TD 7 Decisions (M-C1 spacing is a convention only; reports keep pop findings apart; a voice-separation step is required before product use) and TD 4 (pop bass doubling stays a finding, by decision) @ d319fe3c. Deferred line: TD 16 item 2 and SP fold-in "M10". Missing: restricting spacing, crossing and the leading-tone rule to C1..C3 in pop (or severity info), the declared, versioned voice-separation step for polyphonic pad tracks, and recording its version in each finding |
| 11 | major | partly fixed; rest deferred (MG-874) | Fixed: TD 11 *Top* (last onset of the highest voice in the final span, else its note at tf - 1 from the penultimate span, else none), `iac_reason` `no_top`, worked example 11f; TF 7 `cd.pac_appoggiatura` @ d319fe3c. Not fixed: fixture `cd.top_rest` (melody rest at a phrase end) is not in TF 7; deferred line TD 16 item 6 ("a melody rest at a phrase end") |
| 12 | major | fixed | TD 10 rising-seventh exception (V4/3 -> I6, seventh rises by step to degree 5) and Decisions, worked example 10c, TD 13 `hn.seventh_rising_43`; TF 7 `hn.seventh_rising_43` @ d319fe3c. `s7.up` plants in that configuration are rejected by the exhaustive detector (TF 1 principle 3) |
| 13 | major | partly fixed; rest deferred (MG-874) | Fixed: TF 6 "Plant location" (every grid position the case fits, first and last transitions included; two-voice any quarter), TF 7 `pf.crossed` with TD 3 worked example 3c, TD 12 worked examples 12c (first-place tie) and 12d (non-C tonic) with TF 10 @ d319fe3c. Not fixed: `pf.crossed` only in chorale; no off-beat plants at beat 2.5 and chorale/pop plants only at chord changes (beats 1 and 3); no ornamented fifths (`hn.fifths_ornamented`); no multi-finding passages; no Albrecht-Shanahan Euclidean example (waits for MG-736 value verification). Deferred lines: TD 16 item 6 and SP fold-in "M13 (rest)"; the beat-2.5 and off-chord-change plants are not listed there and are added to MG-874 here |
| 14 | major | fixed | TF 5 `reading_dependent` adds `rest_bridged`, `hc_v7`, `dc_broad`; TD 13 tags `hn.fifths_across_rest`, `hn.octaves_across_rest` (`rest_bridged`), `hn.cadence_v7_end` (`hc_v7`), `hn.cadence_v_departure` (`dc_broad`), and `hn.adjacent_unison` specified as held or re-struck, never moving; TD 11 Decisions (hc_v7, dc_broad) @ d319fe3c |
| 15 | major | fixed | TD 11 table row `none` with `none_reason` (`v7_final`, `inverted_v_final`, `v_to_iv`, `other`) and "every phrase end with known spans has exactly one `cad.type` finding", worked example 11g; TD 15 `subtype` and match rule include `none_reason`; TF 5 `expected` and TF 7 (cad.type hard negatives labelled `none`) @ d319fe3c |
| 16 | minor | fixed | D2 kept as the finding recommends; TD 5 Decisions ("result summaries report the number of `upper_step` cases") @ d319fe3c |
| 17 | minor | rejected (no change) | The finding agrees D4 is defensible and tagged. Reason: D4 is a documented reversible decision (TD 14 D4, TD 3 Decisions) and every contrary case carries `reading_dependent: consecutive` (TF 5, TD 13), so the stricter reading is recomputable without a rule change |
| 18 | minor | partly fixed; rest deferred (MG-874) | Fixed (the "state out of scope" option): TD 3 definition (6 -> 7 in similar motion is out of scope) @ d319fe3c. Deferred: the rule itself, TD 16 item 5 |
| 19 | minor | fixed | TD 12 Sources: "the KS procedure with the Temperley 1999 profile", not Temperley's own segment-wise 1999 model; the procedure is attributed to Krumhansl 1990 (named, not added to TD 1 because it was not read) @ d319fe3c |
| 20 | minor | fixed | TD 12.3 (tied when within 1e-9 absolute, not rounding), TD 14 D7, TD 12 "Output and scoring" (a tied result is correct when any tied key is in `acceptable`); TF 5 `expected` @ d319fe3c |
| 21 | minor | fixed | TD 5 worked example 5a ("S-T 9 -> 8") @ d319fe3c |
| 22 | minor | partly fixed; rest deferred (MG-874) | Fixed for crossing: TD 6 Decisions (a rest is not an element of E, so it does not end a run, unlike D5; a unison element ends the run) @ d319fe3c. Not fixed: TD 7 (spacing runs) does not state the rest behaviour explicitly; it follows from the same definition of E but the finding asked for both to be stated. SP fold-in records "part of 22 is now only stated" |
| 23 | minor | fixed | TD 15 `tracks` ("voice k is track k + 1 (track 0 holds tempo and meter)"); TF 3 same sentence @ d319fe3c |
| 24 | minor | fixed | TD 11 penultimate-bass condition (V over a tonic pedal gives `none`, `other`); TD 2 "Chord map" (same-roman spans merged before any check; cadential six-four labelled by its sounding chord, I with the fifth in the bass) @ d319fe3c. The six-four labelling differs from the finding's suggestion (V); it is a stated convention, which is what the finding asked for |
| 25 | minor | fixed | TD 2 "Time" (metric position from tick 0, not score bar numbers; pickups and other meters out of scope) and TD 2 "Chord map" (a gap is `unknown`) @ d319fe3c |

## Counts

| severity | fixed | deferred (incl. partly fixed) | rejected | total |
|---|---|---|---|---|
| blocker | 2 | 0 | 0 | 2 |
| major | 8 (3, 6, 7, 8, 9, 12, 14, 15) | 5 (4, 10 deferred; 5, 11, 13 partly fixed) | 0 | 13 |
| minor | 7 (16, 19, 20, 21, 23, 24, 25) | 2 (18, 22 partly fixed) | 1 (17) | 10 |

Majors not closed: 4 and 10 (not changed, documented only), 5 (appoggiatura still a false positive; non-step clause and
three fixtures missing), 11 (`cd.top_rest` fixture), 13 (several fixture gaps).

## MG-874 scope

MG-874 "MG-725 red-team follow-up". Every rule change is a new definitions file with a new version and fixture set
(TD header and section 14), never an edit of the frozen file.

1. Voice crossing (finding 4): a time-based persistence reading (inverted duration >= 1 beat, or every run reported
   with a persistence tag) beside D1, plus the fixture pair crossed whole note vs re-struck crossed quarters with the
   same label.
2. Pop texture (finding 10): a declared, versioned voice-separation step for polyphonic pad tracks; the pop scope of
   spacing, crossing and the leading-tone rule (C1..C3 only, or severity info on M-C1); the separation version
   recorded in each finding.
3. Leading tone and seventh (finding 5): a rule for a tendency tone left by a non-step inside the ending span
   (ornamented case); an appoggiatura at tc that then resolves within the window (B4 -> D5 eighth -> C5) must not be a
   finding; fixtures `hn.lt_retardation`, `hn.seventh_suspended` and positive `lt.passing_away`.
4. Cadence (finding 11): fixture `cd.top_rest` (melody rests at the phrase end; `no_top`).
5. Fixture coverage (finding 13): `pf.crossed` in more textures; plants off the chord change and at beat 2.5;
   `hn.fifths_ornamented`; multi-finding passages (S-B octaves plus A-T fifths at one tick); an Albrecht-Shanahan
   Euclidean key example once MG-736 has verified the values.
6. Diminished fifth to perfect fifth in similar motion (finding 18) as a new rule id.
7. Spacing runs (finding 22): state explicitly that a rest does not end a spacing run.
8. Performed MIDI (finding 3): carry the quantise and short-rest bridging preprocessing step into MG-742's spec as a
   requirement (TD 16 names MG-742; MG-742 has no spec yet).

## MG-874 version 2 dispositions

MG-874 carries every finding deferred to it into version 2 of the definitions, `docs/lab/engineering/rounds/round6/contracts/theory-definitions-v2.md` (a delta on the frozen version 1,
change log C1-C13), and the version 2 fixture set `tests/r6/theory/fixtures-v2/`. Version 1 files are unchanged.
CTest `governance.r6_theory_definitions_v2` checks that each finding below has a row citing the version 2 file.

| finding | deferred line | disposition |
|---|---|---|
| MG-725 #3 | MG-874 scope item 8 | carried into version 2: theory-definitions-v2.md V13 (`pre/1` preprocessing requirement for located checkers; implementation pending, new id for the checker work); checker implementation fixed by MG-877: src/theory/checkers_voice.cpp version 2 reading (with src/theory/preprocess_v2.cpp and, for V13, src/theory/checkers_cadence_v2.cpp), CTest `core.r6_theory_v2_checkers` |
| MG-725 #4 | item 1 | carried into version 2: theory-definitions-v2.md V6 (crossing persistence: two onsets or one beat; fixtures `vc.crossed_whole`, `vc.crossed_restruck`); checker implementation fixed by MG-877: src/theory/checkers_voice.cpp version 2 reading (with src/theory/preprocess_v2.cpp and, for V13, src/theory/checkers_cadence_v2.cpp), CTest `core.r6_theory_v2_checkers` |
| MG-725 #5 | item 3 | carried into version 2: theory-definitions-v2.md V5 and V8 (held, prepared and ornamented tendency tones; fixtures `hn.lt_retardation`, `hn.seventh_suspended`, `lt.passing_away`, `cd.pac_appoggiatura_nct`); checker implementation fixed by MG-877: src/theory/checkers_voice.cpp version 2 reading (with src/theory/preprocess_v2.cpp and, for V13, src/theory/checkers_cadence_v2.cpp), CTest `core.r6_theory_v2_checkers` |
| MG-725 #10 | item 2 | carried into version 2: theory-definitions-v2.md V7 (`sep/1` voice separation, pop scope with M-C1 at severity info; fixture `pf.crossed_pop`); checker implementation fixed by MG-877: src/theory/checkers_voice.cpp version 2 reading (with src/theory/preprocess_v2.cpp and, for V13, src/theory/checkers_cadence_v2.cpp), CTest `core.r6_theory_v2_checkers` |
| MG-725 #11 | item 4 | carried into version 2: theory-definitions-v2.md V9 (fixture `cd.top_rest`, IAC `no_top`) |
| MG-725 #13 | item 5 | carried into version 2: theory-definitions-v2.md V10 (fixtures `pf.crossed_pop`, `pf.beat_2_5`, `hn.fifths_ornamented`, `multi.octaves_and_fifths`); the Albrecht-Shanahan example stays deferred to MG-876 |
| MG-725 #18 | item 6 | carried into version 2: theory-definitions-v2.md V11 (new rule `vl.dim_to_perfect_fifth`; fixtures `dp.similar`, `hn.dp_contrary`); checker implementation fixed by MG-877: src/theory/checkers_voice.cpp version 2 reading (with src/theory/preprocess_v2.cpp and, for V13, src/theory/checkers_cadence_v2.cpp), CTest `core.r6_theory_v2_checkers` |
| MG-725 #22 | item 7 | carried into version 2: theory-definitions-v2.md V12 (a rest does not end a spacing run; fixture `sp.rest_in_run`) |
| MG-742 B1 | MG-742 red team | carried into version 2: theory-definitions-v2.md V2 (worked-example `expected_absent` = checker family minus expected rules) |
| MG-742 M4 | MG-742 red team | carried into version 2: theory-definitions-v2.md V5 (the note sounding at tc - 1 is checked, whatever its onset); checker implementation fixed by MG-877: src/theory/checkers_voice.cpp version 2 reading (with src/theory/preprocess_v2.cpp and, for V13, src/theory/checkers_cadence_v2.cpp), CTest `core.r6_theory_v2_checkers` |
| MG-742 P-RD1 | MG-742 reading | carried into version 2: theory-definitions-v2.md V5 (the literal version 1 reading is replaced in version 2); checker implementation fixed by MG-877: src/theory/checkers_voice.cpp version 2 reading (with src/theory/preprocess_v2.cpp and, for V13, src/theory/checkers_cadence_v2.cpp), CTest `core.r6_theory_v2_checkers` |
| MG-753 M5 | MG-753 red team | carried into version 2: theory-definitions-v2.md V2 (`hn.cadence_*` labels no longer list `cad.type` in both lists) |
| MG-753 m1 | MG-753 red team | carried into version 2: theory-definitions-v2.md V4 (`case_v2: cd.pac_chord_tone_top`; new passage `cd.pac_appoggiatura_nct`) |
| MG-753 m3a | MG-753 red team | carried into version 2: theory-definitions-v2.md V3 (`we-10c` `bass_pc` 2 and 4) |
| MG-728 B4 | MG-728 red team | carried into version 2: theory-definitions-v2.md V2 (label content of worked examples and hard negatives) |
| MG-728 M2 | MG-728 red team | carried into version 2: theory-definitions-v2.md V3 (`we-10c` chord-map bass) |
