# MG-632 Owner preference loop: evidence

Branch `feat/mg-632-preference-loop` (warm slot 1), from main 450e5a69. Predecessor MG-631 is merged in main but
not yet recorded in the ledger (divergence noted in the spec; disjoint files).

**All ratings in this evidence are synthetic.** The committed fixture sheet has provenance `synthetic-test` and was
written by hand to give a known oracle. Generated sheets come from `syntheticSheetCsv`. The owner-run import test
builds an in-memory sheet only to exercise that code path; it is never written to disk and is not listening. The
fixture clips are placeholder bytes, not audio. No one listened, no audio was rendered and no provider was
contacted.

| Log | What it shows |
|---|---|
| red-phase.log | Tests written first against stubs: 5 of 10 failed (`pref.loop.not_implemented`). The 5 that passed are refusal or usage cases whose stubs also fail, plus the scratch-cleanup step. |
| configure.log | `cmake --preset windows-msvc` after the CMake edits |
| build-release.log, build-core-release.log | Full Release build and Qt-free core Release build: no errors or warnings (/W4 /WX) |
| ctest-release-targeted.log | `core.preference_loop` and 9 `cli.listening_loop_*` tests: 10/10 |
| ctest-core-release.log | Core-only preset: preference loop, MG-283/504 preference, MG-506 variant ranking and MG-631 judge: 13/13 |
| ctest-release-regression.log | preference, variant ranking, candidate, judge, `cli.*`, album, workspace, listening, blind: 253/253 |
| ctest-governance-docs.log | `^(governance\|docs)\.` and research checks: 113/113 |
| cli-demo.log | Acceptance demonstration (below) |

## Acceptance

- **Ratings entered in a listening sheet update the ranking.** With the blank sheet, every weight is `unknown` and
  the label is "no data". With the filled synthetic sheet the order becomes v1 > v3 > v2 > v4, with weights that
  sum to 1 and match an independent Bradley-Terry fit (`core.preference_loop` oracle). In a workspace, an owner-run
  sheet (code path only) becomes MG-504 choices, and MG-506 "your choices" moves the preferred candidate to first
  place; a second import adds nothing.
- **The consistency rate is shown.** Every output carries `consistency: 0.500 (1 of 2 repeated pairs)`, or
  `unknown (0 of 0 ...)` when no repeat is rated.
- **The answer key stays outside the listening folder.** `--key` inside the folder (same folder, nested,
  mixed-case spelling) is refused with `pref.loop.key_inside` and nothing is written. A written folder holds only
  `trialNNN_A/B` clips and `sheet.csv`.
- **Fixture ratings are synthetic, labelled synthetic and never counted as owner listening.** The output says
  `owner_listening=no`, the data label says "synthetic fixture only (not a human preference)" and the synthetic
  note is printed. The workspace import refuses synthetic sheets (`orch.listening.synthetic`).

## Limitations

- No owner listening has been performed. Filling an `owner-run` sheet is a human-only step.
- The consistency rate for one listener with a few repeats is a rough signal, not a reliability coefficient.
- With the MG-283 default of 20 comparisons, small packages are reported as "insufficient".
- Timing is printed by the check for information only, measured on a host shared with other agents' builds.

## Converge

One partial finding (FR-008): no test asserted the positive owner-run case. Task T018 adds an assertion that the
in-memory code-path sheet ranks with `owner_listening=yes`, the "local user comparisons" label and no synthetic note.
Reruns: ctest-release-converge.log (10/10) and ctest-core-release-converge.log. Not testable without fault
injection: the copy-size-mismatch branch of FR-012 (limitation).
