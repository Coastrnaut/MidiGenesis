# Reference theory checkers: clean-room protocol and frozen hashes (MG-728, R6-178)

Status: **frozen** when MG-728 closes. The files under `scripts/experiments/theory_reference/` are pinned by the sha256 list at
the end of this file; CTest `governance.r6_theory_reference_frozen` fails when any of them changes, is added or is
removed. A different reference is a new MG id, never an edit of this one (spec FR-011, section 9 below).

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

## 9. After the freeze

A change to a frozen file is a new MG id and a new protocol entry (FR-011). It needs a quoted definitions sentence
showing the reference was wrong, and is made without reading the C++ checkers. The frozen files of this protocol are
kept; E51 reports agreement with them as the pre-registered result and agreement with any later version as secondary
(red-team M10).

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

## Frozen hashes

`<sha256>  <path>` per file, then `set` = sha256 of the sorted `<path> <sha256>\n` lines.

```text
d71300a4607fda2a6fcd9b49e34319ed64a70263ee49c973dbcee1e77a2e6642  scripts/experiments/theory_reference/test_theory_reference.py
cba404951f08493326e0f3cafb94e685eff1d0fad0c6ef65f4c48dffc7422d02  scripts/experiments/theory_reference/theory_reference.py
set a317540b2e5f237cb521b49ad644ac4ca7cd8eaf6181f5d163743c4345172bf7
```
