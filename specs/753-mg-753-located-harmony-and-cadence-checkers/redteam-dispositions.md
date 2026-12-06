# MG-753 red-team dispositions

The research blind red team reviewed specs/753-* at dba93694. The findings (1 blocker, 6 majors, 9 minors) are in
research/paper out/mg753-redteam/findings.md and were read only. Owner rule 2026-12-05: every finding gets a written
disposition before merge. Lead decisions (2026-12-05) are reversible and are recorded as such in spec.md and plan.md
Assumptions. All spec changes landed in commit d007db89 unless stated otherwise. Independence rule B5 still applies:
only MG-728's contracts/reference-cli.md was read (its "Shared exact-multiset scoring rule" section at 481d4333).

| id | severity | finding (short) | disposition |
|---|---|---|---|
| B1 | blocker | Realised spans were cut at bass-note onsets, not at chord changes; a driving bass and a held-bass six-four break them | fixed: spec.md FR-006 (spans cut at harmonic change over beat windows, never at bass onsets; MG-753 scope, no pass without it), FR-010 (phrase end = onset of the harmonic span), FR-024 and US1 scenario 12 (fixtures: driving eighth bass, held-bass six-four, onsets shifted +-5/+-15/+-30 ticks, humanised next-section attack), FR-023 (consumer rule for MG-756 and E17/MG-785: song-level realised results are diagnostic only until MG-753 passes with these fixtures); plan.md Realised mode, A2; tasks.md T005b, T009 (o), T012 @ d007db89. Lead decision, reversible |
| M1 | major | The Edge Cases bass rule contradicted §2 (bass at span onset) | fixed: spec.md Edge Cases (lowest voice rests at a span's onset, frozen §2 quote, R2) @ d007db89 |
| M2 | major | No quoted reading-decision table; points (a)-(g) left undecided | fixed: spec.md Reading decisions R1-R15 (5fcad194) plus R16 (a), R17 (b), R18 (c, see R3), R19 (d), R20 (e), R21 (f), R22 (g), each with a frozen quote or a red-team basis, MG-728 RD match and an honest `rd-exposed` mark; FR-010, FR-011, FR-018 updated @ d007db89 |
| M3 | major | Maximum coverage picked seventh supersets from passing tones (I + A -> Am7, IV + D -> ii7, V + F -> V7) | fixed: spec.md FR-007 seventh-superset rule (the added pitch class must sound for more than half the span, or at the onset for at least one beat; a passing tone never makes a seventh chord), FR-008 and US3 scenario 6 (I + passing A, IV + passing D, V + passing F controls), Limitations (beat-long non-chord tone at onset); plan.md Labeller, A10; tasks.md T005, T007 @ d007db89. Lead decision, reversible |
| M4 | major | Tests could not tell a correct classifier from a wrong one (rows and reasons missing from dev) | fixed: spec.md FR-021 and US1 scenario 11 (constructed classifier table, one passage per §11 row and reason, combinations, viio7/viih7/V7 -> I, I6, bass none, minor v -> i, merged penultimate, voice crossing); tasks.md T005a, T009 (n) @ d007db89 |
| M5 | major | `expected_absent` scoring for the 12 cadence hard negatives was not addressed | fixed: spec.md FR-020 and US1 scenario 13, SC-001 (scoring by MG-728 contracts/reference-cli.md "Shared exact-multiset scoring rule" @ 481d4333 on feat/mg-728-theory-checkers; a rule in both lists is scored by `expected` only); contract updated; tasks.md T009 (a) @ d007db89. The label content (cad.type in both lists, empty `expected_absent` on worked examples) goes to MG-874, spec line FR-020 |
| M6 | major | Humanised timing was not detected, and no consumer rule existed for diagnostic scopes | fixed: spec.md FR-018 (`diagnostic_unquantised` for any onset or end off the PPQ/4 and PPQ/6 grids, `off_grid_notes`, `scope_flags`, precedence over polyphonic), FR-023 (binding consumer rule: diagnostic boundaries are excluded from primaries or reported separately with counts), US1 scenario 10, Limitations; plan.md A11 @ d007db89 |
| m1 | minor | The `cd.pac_appoggiatura` top notes are chord tones; only we-11f plants a real non-chord tone | fixed: spec.md US3 scenario 5 (we-11f), FR-019 wording; tasks.md T006 @ d007db89. The fixture-name issue goes to MG-874 (spec line FR-020) |
| m2 | minor | The one-bar cap on the realised final span diverged from the frozen top reading | fixed: spec.md FR-006 (no fixed cap; the final span runs to the next label change, phrase end, section end or last note end; the top follows §11 last onset with the tf - 1 fallback) @ d007db89 |
| m3a | minor | we-10c chord-map `bass_pc` differs from the sounding bass | deferred: MG-874 (label content), spec line FR-020 "the we-10c chord-map bass goes to MG-874"; spec R1 states that the chord map's bass field is never read |
| m3b | minor | contra-* `bass_pc` = sounding bass + 7 | rejected: by design. The contradiction passages put the chord map in another key (lead spot-check: contra-fifth-b4-k01min-v0, Abm over C#), and R1 never reads `bass_pc` |
| m4 | minor | viih7 and iih7 fail parseRoman (no `h` suffix) | fixed: contracts/cadence-checker-api.md family table row (classifyCadence family `none` for `h` romans; the subtype follows the frozen table, viih7 -> I is none `other`, R19) @ d007db89 |
| m5 | minor | A tied `notes_only` key was used to classify | fixed: spec.md FR-011a and Edge Cases (`no_key` with detail `tied`; never classify with a tied key), R25; tasks.md T009 (p) @ d007db89 |
| m6 | minor | Section-end phrase ends could be deduplicated away | fixed: spec.md FR-010 (entries keyed by section end; a repeated tick gives `unknown_phrase_end` detail `shared_phrase_end`), R26; plan.md Phrase ends @ d007db89 |
| m7 | minor | FR-019 overstated the appoggiatura effect in chord-map mode | fixed: spec.md FR-019 (chord-map top already resolves an appoggiatura inside the final span, we-11f; only an unresolved last onset changes it) @ d007db89 |
| m8 | minor | On fixtures the realised mode gets chord-map-derived phrase ends (soft leak) | fixed: spec.md SC-001 evidence note (leak named; the section-derived path is tested by the FR-024 fixtures) @ d007db89 |
| m9 | minor | The spec did not say that the leading-tone and seventh rules belong to MG-742 | fixed: spec.md FR-022 @ d007db89 |

Counts: fixed 15, deferred 1, rejected 1 (17 rows: B1, M1-M6, m1, m2, m3a, m3b, m4-m9; m3 is split per the lead's
ruling). No blocker or major is open.

Implement status (2026-12-05, branch feat/mg-736-874-theory-impl): B1 is fixed in code (harmonic spans in
src/theory/checkers_harmony.cpp) and proven by tests/r6/theory/cadence/realised-spans.json (3 fixtures, 15 variants
with the shifts) in core.r6_theory_cadence_checker; M4 by classifier-table.json (29 rows, both modes); M3 by the
passing-tone controls in ambiguous-spans.json (core.r6_theory_chord_labeller). The parts deferred to MG-874 (M5
label content: the hn.cadence double listing; m1 fixture naming; m3a we-10c chord-map bass) are carried in MG-874's scope (theory-definitions-v2.md V2, V4, V3).
