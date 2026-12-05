# Reference theory checkers: clean-room protocol and frozen hashes (MG-728, R6-178)

Status: **frozen** when MG-728 closes. The files under `tests/r6/theory/reference/` are pinned by the sha256 list at
the end of this file; CTest `governance.r6_theory_reference_frozen` fails when any of them changes, is added or is
removed. A different reference is a new directory and a new MG id, never an edit of this one (spec FR-011).

## 1. Purpose

A second implementation of the nine rules and the key-finding procedure of the frozen definitions
([theory-definitions.md](theory-definitions.md), sha256 `c89e75d8ad9bfc4b3fac3832c6d2a9055f0bce514c21495b20d8357051a6a9a8`),
fixed before any product checker exists (MG-736 key module, MG-742 voice-leading checkers, MG-753 cadence checkers),
so that experiment E51 compares two implementations written apart. Both are written by agents from the same
definitions; independence is procedural (frozen definitions, build order, no code access, separate tests), not a
different human author. Agreement between this reference and a product checker is reported as inter-implementation
agreement, never as accuracy; accuracy is measured only against the construction labels of R6-176.

## 2. Record

| item | value |
|---|---|
| author | the MG-728 feature agent (engineering session, slot 3, branch `feat/mg-728-theory-checkers`) |
| date | 2026-12-05 |
| language | Python 3 standard library only, run as `python -I`; no third-party package, no network |
| input | `mg.theory.notes/1` note lists ([theory-fixtures.md](theory-fixtures.md) section 3) |
| output | `mg.theory.finding/1` findings (definitions section 15) in an `mg.theory.reference_result/1` object |
| contract | specs/728-mg-728-reference-theory-checkers-built-from-the-frozen/contracts/reference-cli.md |

## 3. Sources read

- The frozen definitions, docs/lab/engineering/rounds/round6/contracts/theory-definitions.md (in full).
- The fixture contract, docs/lab/engineering/rounds/round6/contracts/theory-fixtures.md (in full).
- The fixture data under tests/r6/theory/fixtures/: manifest.json, the development note lists and labels.
- The Round 6 plan entry `#### MG-728`, the R6-178 Spec Kit prompts (docs/lab/round6/prompts.md#r6-178) and the
  MG-725 spec and data model (specs/725-*/spec.md, data-model.md).
- The cited works (Huron 2001; Krumhansl and Kessler 1982; Temperley 1999; Albrecht and Shanahan 2013; Open Music
  Theory; Hutchinson) only through the definitions text: its quotes, rule statements and profile tables. No cited work
  and no open implementation was opened for this feature; the profile values are copied from definitions 12.1.
- Repository tooling needed to register and freeze the files (not theory code): tests/governance/CMakeLists.txt,
  tools/repo_check/checks/no_python_tooling.cpp (allowlist), tests/fixtures/pins-manifest.json, .gitattributes.

## 4. Files not read

Not opened, searched or grepped at any time while writing the reference: `src/theory/**`,
`src/analysis/metric_voice.cpp`, `src/analysis/analysis.cpp`, `tests/oracles/metric_family_oracle.py`, and the MG-725
generator `scripts/experiments/validity.py`, whose exhaustive detector implements the same rules (reading it would let
the two implementations share mistakes). The clean-room scan of the frozen check refuses these path names and any
network import in the reference files.

## 5. Reading decisions

Places where the definitions leave the reading open, decided by the author (reversible only through a new reference):

| id | decision |
|---|---|
| R1 | Pair transitions use the elements of E(i, j); a rest of either voice anywhere in [t1, t2) breaks the transition (D5). Intervals use \|h\| for every rule except crossing, which tests h < 0. |
| R2 | Hidden outer: "moves by step" is \|d\| <= 2; in similar motion d is never 0. Spacing: one finding per maximal run, a run of one element counts. Crossing: runs of at least 2 elements (D1); a unison element ends a run. |
| R3 | Chord map: neighbours with the same roman and the same pitch-class set that touch are merged; a gap between spans becomes an unknown span; a roman outside the mode's vocabulary is unknown. A boundary or phrase end touching an unknown span gives a located not-applicable entry (`unknown_chord`) for each affected rule. |
| R4 | Resolution window (sections 9, 10): r is the first note with onset in the closed window [tc, tc + 480] whose pitch differs from n; the line ends when the voice rests anywhere in [tc, r.onset) or, with no r, in [tc, tc + 480]. |
| R5 | The bass of a span is the lowest voice's pitch at the span's onset, as section 2 says; the chord map's own `bass_pc` field is not used. |
| R6 | Leading-tone inner-voice exception: starting roman I or i. Rising seventh: ending roman exactly V7, bass degree 2; starting roman I or i, bass degree 3 of the mode; r rises 1 or 2 semitones to degree 5. |
| R7 | `cad.type`: the final span must start exactly at the phrase end and the penultimate span end there, else `unknown_chord`. `iac_reason` is sorted; non-IAC findings carry `iac_reason: []`; `none_reason` is null unless the subtype is `none`. |
| R8 | Rule-level not applicable (`tick: null`): `no_chord_map` or `no_key` for the leading-tone, seventh and cadence rules; `no_phrase_end` for `cad.type`; `no_upper_pair` for `vl.spacing_upper` with fewer than three voices (section 7 says no pair exists; the reason name is the fixture labels'). |
| R9 | `key.estimate`: all voices, duration in beats; runner-up is the second key of the ranking (keys tied for best first, lowest tonic then major), so a first-place tie has margin 0; scores rounded to 12 decimals in the output; severity `warning` as in the labels; `as` values are marked `profile_status: unverified` (definitions 12.1 GAP). |
| R10 | Development key passages are counted per profile and reported, not a pass condition (no label depends on a profile value; key accuracy is E52's measure). At the freeze: `kk` 165/168, `temperley` 166/168 correct by section 12. |

## 6. Evidence at the freeze

- `selftest`: the 31 rule worked examples (3a-11g, including the 3b contrary alternative), typed from the definitions
  text, and the key examples 12a-12d (scores to 4 decimals, the 12b second-place tie, the 12c first-place tie), D7 null
  results, not-applicable entries, planted input defects, CLI exit codes 0/2/3/5 and a byte-identical repeat.
- `dev`: 415 development passages; 0 mismatches on every rule and on the not-applicable sets of the 216 rule passages.
- Mutation sanity check during authoring (not part of the tests): removing the octave-shift exception, the step
  exemption, the D1 run length, the inner-voice exception, the leading-tone pitch class or the spacing bound, or
  reversing the profile rotation, each makes `selftest` fail.

## Frozen hashes

`<sha256>  <path>` per file, then `set` = sha256 of the sorted `<path> <sha256>\n` lines.

```text
1cf32eeaf5acfcb0716cdbd19ac5421f6bd162088889f6be0566e225e2245ad5  tests/r6/theory/reference/test_theory_reference.py
17ff140708251f084bfbf83d7fb5d83b0d8fea8126db329f230ab4f53bcd5d84  tests/r6/theory/reference/theory_reference.py
set 7fc51f673abab89997c9cc3589c2b4994e2bd5558662a4467d27e0f138fa159a
```
