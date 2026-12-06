# Reference theory checkers: clean-room protocol and frozen hashes (MG-728, R6-178)

Status: **frozen** when MG-728 closes. The files under `scripts/experiments/theory_reference/` are pinned by the sha256 list at
the end of this file; CTest `governance.r6_theory_reference_frozen` fails when any of them changes, is added or is
removed. A different reference is a new MG id, never an edit of this one (spec FR-011, section 9 below).
Reference version 2 (MG-875, section 12) adds definitions version 2 behind `--definitions 2`; version 1 stays the
default with byte-identical output, and its set hash `a317540b...` stays recorded in sections 11 and 12.

Product checker features (MG-736, MG-742, MG-753) and their agents do not read sections 5-8 of this file or any file
under `scripts/experiments/theory_reference/` (the reference's directory since the move of section 11; before it,
tests/r6/theory/reference/); they call the `check` command of the contract only (spec FR-005, red-team B5).

## 1. Purpose

A second implementation of the nine rules and the key-finding procedure of the frozen definitions
([theory-definitions.md](theory-definitions.md), sha256 `c89e75d8ad9bfc4b3fac3832c6d2a9055f0bce514c21495b20d8357051a6a9a8`),
fixed before any product checker exists, so that experiment E51 compares two implementations written apart. Both are
written by agents from the same definitions; independence is procedural (frozen definitions, build order, no code
access, separate tests), not a different human author. Agreement between this reference and a product checker is
reported as inter-implementation agreement, never as accuracy; accuracy is measured only against the construction
labels of R6-176. The development labels are themselves the output of the MG-725 detector applied to the same text
(theory-fixtures.md section 1.3), so agreement with them is not independent evidence; the blind counts of section 6
are. Wording rule (research verification 2026-12-05): "0 mismatches on dev" anywhere in this file or the spec is an
agreement check between two agent implementations (this reference and the MG-725 detector that wrote the labels),
never an accuracy result and never an E51 number.

## 2. Record

| item | value |
|---|---|
| author | the MG-728 feature agent (engineering session, slot 3, branch `feat/mg-728-theory-checkers`); it writes none of MG-736, MG-742, MG-753 |
| date | 2026-12-05 |
| language | Python 3 standard library only, run as `python -I`; no third-party package, no network |
| input | `mg.theory.notes/1` note lists ([theory-fixtures.md](theory-fixtures.md) section 3) |
| output | `mg.theory.finding/1` findings (definitions section 15) in an `mg.theory.reference_result/1` object |
| contract | specs/728-mg-728-reference-theory-checkers-built-from-the-frozen/contracts/reference-cli.md |
| red team | research blind red team 2026-12-05 (5 blockers, 10 majors, 8 minors), all folded in (spec "Red-team fold-in") |

## 3. Sources read and opened-file list

Sources for the rules: the frozen definitions (in full) and the fixture contract theory-fixtures.md (in full). The cited
works (Huron 2001; Krumhansl and Kessler 1982; Temperley 1999; Albrecht and Shanahan 2013; Open Music Theory;
Hutchinson) were used only through the definitions text: its quotes, rule statements and profile tables. No cited work
and no open implementation was opened; the profile values are copied from definitions 12.1.

Files the authoring session opened (self-reported; the lead checks it against the session's tool log, red-team M7):

- CLAUDE.md; docs/lab/engineering/rounds/round6/round6-plan.md (the MG-728 entry and the MG-651/MG-652 headings);
  docs/lab/round6/prompts.md (section r6-178); .specify templates and constitution headings.
- docs/lab/engineering/rounds/round6/contracts/theory-definitions.md and theory-fixtures.md.
- specs/725-*/spec.md (first 80 lines), plan.md (technical context), a one-line grep of data-model.md.
- tests/r6/theory/fixtures/manifest.json (field names, the definitions and generator entries), the development note
  lists and labels (see section 4 for which labels were seen before v1).
- A repository-wide grep for the word `expected_absent` in Markdown files, which printed two lines of
  docs/lab/eng-support/theory-definitions/fixture-cases.md (label field examples; the file was not opened further).
- Tooling to register and freeze the files (no theory code): tests/governance/CMakeLists.txt,
  tools/repo_check/checks/no_python_tooling.cpp, tests/fixtures/pins-manifest.json, cmake/goldens_update.cmake (header),
  CMakePresets.json (preset names), .gitattributes, tests/repo_check/batches/r6-293.cmake (one grep).
- After v1 and the first dev run: the research red-team findings (out/mg728-redteam/findings.md, research worktree).
- During the move to scripts/experiments/theory_reference/ (section 11, after the dev runs): the directory listing of
  scripts/experiments/, its README.md, and the output of a grep for `rglob\|glob(` over scripts/experiments/*.py,
  which printed path-globbing lines of citations.py, corpus.py and run_experiment.py and two lines of validity.py
  (`sorted(d.glob(pattern))[0]` and a `*.label.json` loop; no rule code). Nothing else under scripts/experiments/ was
  opened.

## 4. Files not read, and label exposure before v1

Never opened, searched or grepped: `src/theory/**`, `src/analysis/metric_voice.cpp`, `src/analysis/analysis.cpp`,
`tests/oracles/**`, `scripts/experiments/**` other than the move reads listed in section 3 (including the MG-725 generator `validity.py`, whose detector implements
the same rules, and `stats.py`), the rest of `docs/lab/eng-support/theory-definitions/` and `out/mg725-redteam/`. The
clean-room scan of the frozen check refuses these names, `sys.path` and network imports in the reference files.

Honest record of label exposure before v1 (red-team B2): while learning the file formats the author read five labels in
full (cd.dc-chorale-k03min-0199, contra-fifth-b4-k01min-v0, key-k1-b4-k00maj-v0, we-10a, we-12c) and ran a survey that printed
the label field names, the count of each `kind`, the first `expected[0].evidence` object of each rule and one
`rules_not_applicable` value (`{"cad.type": "no_phrase_end"}`). This informed the scoring code of the dev mode and
the `run` evidence field name (which the definitions also state). What it showed of outcomes: one cadence outcome
(the cd.dc label), three worked-example outcomes that the definitions text itself states (we-10a and we-12c among
them), and one evidence shape per rule. After v1 was written and before the first dev run the author also printed the
we-3a label; v1 did not change (its sha256 in section 6 is the one written before that print). No rule function was written
or changed from a label, so no rule had to be rebuilt; v1 (section 6) is the version written from the text and the
selftest alone.

## 5. Reading decisions

The decisions RD1-RD15 are pinned in the spec (section "Reading decisions"). In short: pair transitions over E(i, j)
broken by any rest (D5); |h| everywhere except crossing (h < 0); a step is |d| <= 2; crossing runs of at least 2
elements, spacing runs of at least 1, a unison ends a crossing run; equal touching spans merged before any check, a gap
is an unknown span, a roman outside the mode's vocabulary is unknown (so minor v is unknown); the bass is the sounding
lowest voice, never `bass_pc`; the leading-tone or seventh note n is the last onset in the ending span; the window
[tc, tc + 480] is closed; inner-voice exception only into I or i; the rising seventh needs V7 with degree 2 in the bass
into I or i with degree 3 in the bass and a step up to degree 5; `cad.type` needs a span starting at the phrase end;
`iac_reason` lists every unmet PAC condition, sorted; the key vector is integer ticks; D7 ranking puts keys within 1e-9
of the best first by (tonic, major first) and the runner-up is the second key of that ranking; key null gives
`no_key`; `no_upper_pair` for spacing below three voices.

## 6. Blind version v1 and its dev counts

v1 is `theory_reference.py` as written from the definitions text and checked by the selftest, before the first dev run.
It was not committed on its own (the first commit already held one post-dev change, row A1 below), so its exact bytes
are archived as `specs/728-mg-728-reference-theory-checkers-built-from-the-frozen/blind-v1/theory_reference.py.txt`:
the first committed file (7473a31e) minus the two lines of row A1.

v1 sha256: `5c445ddc7d2fe65ab2708bae3bb47a12659beecab995d47783a8d1db2e79c4a2`

Blind per-rule counts of the first dev run (v1; checks are passage x rule pairs; reproduced by running the dev mode of
7473a31e against the archived v1):

| rule | checks | mismatches |
|---|---|---|
| vl.parallel_fifths | 219 | 0 |
| vl.parallel_octaves_unisons | 218 | 0 |
| vl.hidden_outer | 217 | 0 |
| vl.voice_crossing | 217 | 0 |
| vl.spacing_upper | 169 | 0 |
| vl.range | 217 | 0 |
| vl.unresolved_leading_tone | 170 | 0 |
| vl.unresolved_seventh | 169 | 0 |
| cad.type | 31 | 0 |
| rule-level not-applicable dicts (216 rule passages) | 216 | 48 |
| key passages correct by section 12 (kk; then a pass condition, now reported) | 168 | 3 |

## 7. Adjudication rows

Every dev mismatch of v1 and every later change:

| row | passages | rule | reference | label | deciding text | verdict | change |
|---|---|---|---|---|---|---|---|
| A1 | the 48 two-voice rule passages | rule-level not-applicable | no entry for `vl.spacing_upper` | `vl.spacing_upper: no_upper_pair` | section 7: the pairs are "S-A, A-T; M-C1, C1-C2, C2-C3; none in two-voice passages" | text ambiguity: the text says no pair exists but names no not-applicable reason | made after the first dev run, then ratified by the lead through red-team M1 (MG-725 fixture convention, spec RD15); not settled by the label alone. Definitions-version request for the MG-725 follow-up: name the not-applicable reason of a rule with no eligible pair |
| A2 | key-k2-b4-k02maj-v0, key-k2-b4-k08maj-v0, key-k5-b4-k05maj-v0 | key.estimate (kk) | G major, G minor, Bb major | not in `acceptable` | 12.1: "No MG-725 fixture label depends on any profile value" | not a defect: profile accuracy, E52's measure | key passages reported, not a pass condition (red-team B1); no code change |
| F1 | all | key.estimate | vector in beats (floats) | - | 12: "the total duration in beats of each pitch class" | fold-in M4: integer ticks are the same vector up to scale (both matchings are scale-free) and keep exact ties and flat detection | integer ticks; dev counts unchanged |
| F2 | all | input | silent acceptance of out-of-scope input | - | section 2, "Input scope" and "Time" | fold-in M6 | validation list with exit 5; exit 1 for an internal error |
| F3 | all | key.estimate | ranking inline | - | 12.3 (D7) | fold-in M9 (testability) | `rank` function, same ordering |

Dev counts after the fold-in (an agreement check between two agent implementations, not accuracy and not an E51
number): 0 mismatches on every rule and on all 216 not-applicable dicts; key passages kk 165/168,
temperley 166/168 (reported per class by the dev mode). No row is decided by "matches the label" alone.

## 8. Known label defects and fixture notes

Excluded from scoring by passage id (pass = 0 mismatches outside this list): none.

Recorded for the MG-725 follow-up id, still scored, frozen MG-725 files not edited:

- we-10c: the chord map's `bass_pc` (7 for V7, 0 for I) contradicts the sounding bass D3 (50) and E3 (52) of
  definitions example 10c (V4/3 -> I6). The reference reads the sounding lowest voice (section 2), so the score is
  unaffected (red-team M2).
- The 12 cadence hard negatives list cad.type in both `expected` and `expected_absent`: hn.cadence_midphrase-chorale-
  k01min-0207, -chorale-k05min-0215, -pop-k03min-0211; hn.cadence_v7_end-chorale-k00maj-0204, -chorale-k04maj-0212,
  -pop-k02maj-0208; hn.cadence_v_departure-chorale-k01maj-0206, -chorale-k05maj-0214, -pop-k03maj-0210;
  hn.cadence_v_inverted_end-chorale-k00min-0205, -chorale-k04min-0213, -pop-k02min-0209. Scored by `expected` only
  (contract reading, red-team B4).

Version 2 fixtures (MG-875): MG-874 fixed both notes above in definitions version 2 (C3, C2), so the version 2 fixture
notes are empty; the two notes stay for the frozen version 1 files, marked "fixed in version 2". Version 2 label
defects are listed in section 12.4.

## 9. After the freeze

A change to a frozen file is a new MG id and a new protocol entry (FR-011). It needs a quoted definitions sentence
showing the reference was wrong, and is made without reading the C++ checkers. The frozen files of this protocol are
kept; E51 reports agreement with them as the pre-registered result and agreement with any later version as secondary
(red-team M10).

Entries:

- **MG-887 (2026-12-06), reference version 3.** Deciding text, TD 9 step 4: "*Inner-voice exception*: no finding
  when the voice is neither the highest nor the lowest in role order, the span starting at tc is I (i), and r.pitch =
  n.pitch - 4 (scale degree 5)." With V8 item 3 ("step 4 (inner-voice exception) [is] unchanged"), step 4 tests r in
  its TD 9 step 3 meaning (amendment A2, theory-definitions-v2-amendment-2.md, from the research recheck ea165f0f7).
  Reference version 2 tested degree 5 only as a V8 item 1 target, which needs at most one non-chord tone between n and
  the target, so it reported a finding on `hn.seventh_held_chord_tone-chorale-k00maj-0180` and `-k01min-0183` (an inner
  voice leaves the leading tone for degree 5 inside V7 and strikes degree 5 again at tc over I (i)): wrong by the
  quoted sentence. Change: `check_tendency_tones_v2` skips the finding when that r is n - 4 in an inner voice over I
  (i); three selftest cases; the two labels relabelled with it (dev split only). Made without reading the C++ checkers
  (the files opened are those of section 12.5 plus the amendment files and scripts/experiments/validity.py). Version
  1 unchanged; reference version 2's frozen hashes stay in the history of this file (set f3856f79...).

## 10. Evidence at the freeze

- `selftest`: the 31 rule worked-example passages (3a-11g, including the 3b contrary alternative), typed from the
  definitions text and cross-checked with the we-* note lists (bass_pc excluded); the key examples 12a-12d within 5e-5
  (the 12b second-place tie, the 12c first-place tie); D7 null results; unknown chords, gaps, minor v and key null;
  synthetic cases (crossing over E(i, j), D7 order and the 1e-9 tolerance, Euclidean normalisation, the leading-tone
  note and the closed window, held across V -> V7, the inner-voice exception in minor and never in the bass); 17 planted
  input defects; CLI exit codes 0/2/3/5 and a byte-identical repeat.
- `dev` (agreement between two agent implementations, not accuracy, not an E51 number): 415 development passages;
  0 mismatches on the 247 rule and worked-example passages and the 216 not-applicable
  dicts; key passages reported per class and profile.
- Mutation sanity checks during authoring (not part of the tests): removing the octave-shift exception, the step
  exemption, the D1 run length, the inner-voice exception or its inner-only condition, the leading-tone pitch class,
  the spacing bound or the closed window end, taking n as the note sounding at tc - 1, widening the tie tolerance, or
  reversing the profile rotation, each makes `selftest` fail.

## 11. Location (moved before merge)

Lead decision 2026-12-05 (reversible), before MG-728 merged: the two files moved from tests/r6/theory/reference/ to
scripts/experiments/theory_reference/, because the only Python the repository allows is the experiment and
paper-evidence pipeline in scripts/experiments/ (CLAUDE.md, owner 2026-12-05) and the reference feeds E51. The
no-python-tooling allowlist entry for the old folder was removed; scripts/experiments/ is already allowed. The rules
are unchanged: `theory_reference.py` is byte-identical (same sha256 cba40495...); `test_theory_reference.py` changed
only in its repository root depth (`HERE.parents[2]`) and in deriving the frozen-file prefix from its own folder
(`PREFIX`), and in its scan list: the generic `scripts/experiments` fragment, which would bar the reference's own
directory, became a pattern for any other path under scripts/experiments/, and `stats.py` plus the `from validity` /
`from stats` import forms were added. Everything else holds: `python -I`, standard library only, no import of product
or other experiment code (the scan rejects `validity.py`, `stats.py`, both import forms of each, other
scripts/experiments/ paths, `sys.path` and network imports in the frozen folder), and the frozen check covers every
file in the new folder.

Pre-freeze change log (the feature had not merged, so this is not a post-freeze change of section 9):

| file | before the move (tests/r6/theory/reference/) | after the move (scripts/experiments/theory_reference/) |
|---|---|---|
| theory_reference.py | cba404951f08493326e0f3cafb94e685eff1d0fad0c6ef65f4c48dffc7422d02 | cba404951f08493326e0f3cafb94e685eff1d0fad0c6ef65f4c48dffc7422d02 (byte-identical) |
| test_theory_reference.py | 331ab55ba9cf87912e87f4baef3a4e6c5d2db481ac9e51a97c19ba07bbc2953a | d71300a4607fda2a6fcd9b49e34319ed64a70263ee49c973dbcee1e77a2e6642 |
| set | 5d2810d859d7aab8ba270a54e496a9e0a2abb06b22ad01d3c41d7b608a3e14e8 | a317540b2e5f237cb521b49ad644ac4ca7cd8eaf6181f5d163743c4345172bf7 |

The blind v1 archive (specs/728-.../blind-v1/theory_reference.py.txt, sha256 5c445ddc...) is unchanged.
The R6 plan, prompts and id map still name the old folder; the path change goes to the daily amendment window.

## 12. Reference version 2 (MG-875)

Under the reference maintenance rule of the contract (specs/728-.../contracts/reference-cli.md) and FR-011 above.
Feature MG-875 (spec specs/875-mg-875-reference-theory-checkers-follow-up-mg-728-red/, contract additions in its
contracts/reference-cli-v2.md). Written by the MG-875 feature agent (2026-12-06, worktree agent-mg875, branch
`feat/mg-875-reference-v2`), which writes none of MG-736, MG-742, MG-753 or their version 2 successors.

### 12.1 Versions

| reference version | definitions | definitions sha256 | set hash | how to run |
|---|---|---|---|---|
| 1 (MG-728) | theory-definitions.md | c89e75d8...a9a8 | a317540b2e5f237cb521b49ad644ac4ca7cd8eaf6181f5d163743c4345172bf7 | `check NOTES.json` (default) or `--definitions 1` |
| 2 (MG-875) | theory-definitions-v2.md | 202eeebd...4760 | f3856f7994dd4bb383f5b8e620c68c24beac9097d8eedf37e3177cf3c76ce6ce | `check NOTES.json --definitions 2 [--performed]` (until MG-887) |
| 3 (MG-887) | theory-definitions-v2.md with amendments A1 and A2 | 202eeebd...4760 | the Frozen hashes block below | `check NOTES.json --definitions 2 [--performed]` |

The version 2 files also run version 1: on all 415 version 1 development note lists the `check` output (no options) is
byte-identical before and after MG-875 (sha256 over the 415 output hashes 38d60bee...2975 both times). E51 names the
version it used; the version 1 agreement stays the pre-registered result (FR-011, M10).

### 12.2 Change log (reference version 2)

| row | definitions sentence | rule | files | reason |
|---|---|---|---|---|
| R2-1 | V5: "the note checked at a boundary tc is the voice's note *sounding at tc - 1*, whatever its onset" | vl.unresolved_leading_tone, vl.unresolved_seventh | theory_reference.py `tendency_note`, `check_tendency_tones_v2` | version 2 |
| R2-2 | V8 item 1: "with at most one other note between n and that onset, and that note is a non-chord tone"; item 2: "that last tendency-tone note is n" | same | `resolution_v2`, `chord_tone`, `tendency_note` | version 2 |
| R2-3 | V6: "a finding when it has at least two inverted onsets (D1) *or* the pair stays inverted for at least one beat"; "Evidence adds `persistence_ticks`" | vl.voice_crossing | `persistence`, `check_crossing` | version 2 |
| R2-4 | V7: "a polyphonic pad track ... is split before any rule runs"; "reported with severity `info`" | all (sep/1); spacing, crossing, leading tone (severity) | `separate`, `load_passage`, `version_2_result` | version 2 |
| R2-5 | V11: "a finding at each pair transition t1 -> t2 whose motion is similar ... with interval class 6 at t1 and 7 at t2" | vl.dim_to_perfect_fifth (new) | `check_dim_to_perfect_fifth` | version 2 |
| R2-6 | V13: "a located checker applies the declared preprocessing step `pre/1` and records `preprocessing: "pre/1"`" | all (input) | `snap`, `on_grid`, `pre1`, `version_2_result`, `--performed` | version 2 |
| R2-7 | V1, V9, V12 state version 1 behaviour ("the order the version 1 labels already follow"; "No rule text changes"; "States what TD 7 implies") | not applicable, cad.type, vl.spacing_upper | none (version 1 code already does it) | holds |
| R2-8 | V2-V4, V10: label and fixture changes | dev scoring | test_theory_reference.py `dev`, `dev_passage`, `FAMILY` | version 2 fixtures scored by family, `scored_rules`, expected/expected_absent |
| R2-9 | (contract M7, B5) the scan refuses other experiments paths | clean-room scan | test_theory_reference.py `ESCAPE`, `scan_problems`, `frozen` | a `..` segment after the own folder escaped the allowance (lead brief 2026-12-06) |
| R2-10 | fixture notes (section 8) | dev | `KNOWN_FIXTURE_NOTES` per version | MG-874 fixed the two version 1 notes in version 2 |
| R2-11 | amendment A1 (theory-definitions-v2-amendment-1.md, MG-882): V6 reading and the V8 relabels of rows B1 and B2 | vl.voice_crossing, vl.unresolved_leading_tone, vl.unresolved_seventh (labels only) | test_theory_reference.py `KNOWN_LABEL_DEFECTS[2]` emptied | MG-882 relabelled the 21 pairs; reference version and theory_reference.py unchanged |
| R3-1 | TD 9 step 4 "the span starting at tc is I (i), and r.pitch = n.pitch - 4" with V8 item 3; amendment A2 (theory-definitions-v2-amendment-2.md, MG-887) | vl.unresolved_leading_tone | theory_reference.py `check_tendency_tones_v2`; test_theory_reference.py three A2 cases | reference version 3 (section 9 entry MG-887); the two A2 labels relabelled with it |

No version 1 rule was changed: every version 2 change is behind `version == 2`.

### 12.3 Reading decisions (version 2)

RD-V2-1 to RD-V2-8 are pinned in the MG-875 spec. In short: n is the note sounding at tc - 1 when it has the tendency
pitch class, else the last such onset in [ta, tc) (another note follows it); a voice resting at tc - 1 is not checked;
walking after n, re-strikes are skipped, a target pitch with onset in [tc, tc + 480] resolves through at most one note
that must be a non-chord tone (pitch class not in the span sounding at its onset; an unknown span has none); crossing
persistence runs to the first onset or note end at which the pair is not inverted or a voice is silent, threshold
>= 480; a pop passage is one whose first voice is `M`, sep/1 lines are `<voice>.<k>` with the source track index and
`separation: "sep/1"`, pop severity info on (M, C1) spacing and crossing and on the M leading tone; pre/1 only under
`--performed` (exit 2 with version 1), 120-grid wins ties, rests under 120 bridged, findings located on an off-grid
onset move to `diagnostics`; `vl.dim_to_perfect_fifth` uses the pair transitions of TD 2 on every pair.

### 12.4 Version 2 dev counts and adjudication rows

Agreement between two agent implementations (this reference and the MG-874 labels), not accuracy and not an E51
number. 158 version 2 development passages: 0 mismatches outside the known-label-defects list on every rule
(cad.type 23 checks, vl.dim_to_perfect_fifth 2, vl.hidden_outer 134, vl.parallel_fifths 138,
vl.parallel_octaves_unisons 135, vl.range 134, vl.spacing_upper 108, vl.unresolved_leading_tone 99,
vl.unresolved_seventh 109, vl.voice_crossing 131) and on all 158 not-applicable dicts; 21 (passage, rule) pairs
excluded as known label defects (rows B1 and B2). After MG-882 (amendment A1 relabelled those 21 pairs): 0 excluded and
0 mismatches on every rule (vl.unresolved_leading_tone 113 checks, vl.unresolved_seventh 110, vl.voice_crossing 137,
the others as above). After MG-887 (amendment A2, reference version 3): 0 excluded and 0 mismatches on every rule;
the two A2 passages now agree with no leading-tone finding. The 415 version 1 passages keep the section 7 counts (0
mismatches).
`dev` fails when an excluded pair agrees with its label again (stale entry).

| row | passages | rule | reference (version 2) | label (MG-874) | deciding text | verdict |
|---|---|---|---|---|---|---|
| B1 | we-3c, we-6b, hn.crossing_one_onset-chorale-k01min-0087, -chorale-k04min-0093, -two_voice-k00maj-0084, -two_voice-k03maj-0090 | vl.voice_crossing | one finding: a single inverted onset lasting 480 (we-6b) or 960 ticks | none (version 1 verdict kept by the C2 relabel) | V6 "or the pair stays inverted for at least one beat" | label defect; V6 also says "`hn.crossing_one_onset` of version 1 (one inverted quarter) stays a negative", which contradicts its own rule for a quarter and does not describe these fixtures (half notes). Text-internal conflict for the definitions follow-up of MG-874. Fixed by MG-882: amendment A1.1 reads the sentence as the version 1 label; the six labels carry the finding |
| B2 | 14 passages for the leading tone (cd.pac_appoggiatura-pop-k04min-0201, hn.cadence_v_departure-pop-k03maj-0210, hn.contrary_octaves-pop-k03min-0043, hn.hidden_inner-pop-k05min-0071, hn.hidden_upper_step-pop-k03maj-0066, hn.lt_line_ends-pop-k02maj-0160, hn.lt_non_dominant-pop-k07maj-0163, hn.range_on_bound-chorale-k03min-0139, hn.seventh_held_chord_tone-chorale-k00maj-0180, -k01min-0183, -k03maj-0186, hn.spacing_bass_pair-pop-k05min-0119, hn.spacing_exact_octave-pop-k03maj-0114, -k05maj-0118) and hn.seventh_held_chord_tone-chorale-k04min-0189 for the seventh | vl.unresolved_leading_tone, vl.unresolved_seventh | a finding at the tendency tone's onset: the voice leaves it inside the ending span for a chord tone and does not reach the resolution within the beat (18 findings; 13 of them on a pop melody, severity info) | none (version 1 verdict kept by the C2 relabel) | V8 item 2 "that last tendency-tone note is n and item 1 applies from it"; "A leading tone that steps away and does not come back within the window is a finding at n's onset" | label defect: the C2 relabel did not re-derive the verdicts of V8 on relabelled passages; for the definitions/fixtures follow-up of MG-874. Fixed by MG-882: amendment A1.2 relabels the 15 passages (inner-voice question of k00maj-0180 and k01min-0183 sent to the research recheck, A1.3) |

No row is decided by "matches the label"; no fixture file is edited.

### 12.5 Sources read and files opened (MG-875)

CLAUDE.md; the MG-875 entry of docs/lab/engineering/autocreator.md; theory-definitions.md (sections 2, 6-11, 15, 16)
and theory-definitions-v2.md (all); this protocol; specs/728-.../contracts/reference-cli.md and redteam-dispositions.md;
specs/874-.../spec.md (requirements and assumptions); tests/r6/theory/fixtures-v2/manifest.json and v2 labels and note
lists (every one through `dev`, about ten printed in full while adjudicating rows B1 and B2, after the rule code was
written from the text); the two reference files; tests/governance/CMakeLists.txt (the three test entries and
governance.r6_spec_frozen_at_gate), tests/r6/process/spec_frozen.cmake (header); one grep of `theory_reference` over
CMake files (it printed the MG-742 oracle argument line of tests/core/CMakeLists.txt, which passes this file's path);
.specify templates and the constitution headings. Never opened: src/**, include/**, tests/r6/theory/*.cpp, any
product checker, scripts/experiments/ other than this folder, out/. The clean-room scan of section 11 (now also
refusing `..` escapes) passes on the version 2 files.

## Frozen hashes

Reference version 3 (MG-887, row R3-1; version 2 was set f3856f79..., version 1 set a317540b..., section 12.1). `<sha256>  <path>` per file, then `set` =
sha256 of the sorted `<path> <sha256>\n` lines.

```text
3c61e2b20ab803fe9a527a204e380b45888cde61d0d9e79e8a68d57a8d77f234  scripts/experiments/theory_reference/test_theory_reference.py
283b40eea2a546328f1d2bdc806b319cd85a57ef238462bee3d2791f28462568  scripts/experiments/theory_reference/theory_reference.py
set 689cf745cecdc83a12497f002e48b7eff3363566022a788d03c4638e23cc1d97
```
