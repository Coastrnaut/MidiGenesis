# Red-team follow-through: research verification

Research checks the evidence engineering cites for each red-team finding marked fixed, and rules on deferred majors.
Rule (owner 2026-12-05, coordinated by the PM): engineering writes one disposition per finding; research verifies every
fixed blocker and major against the cited commit; a feature is not recorded as passed while a blocker or major is
open. Findings files: research-paper `out/<feature>-redteam/findings.md` (gitignored). Engineering tables:
`specs/<feature>/redteam-dispositions.md` (MG-725: `docs/lab/engineering/rounds/round6/redteam/mg-725-dispositions.md`).

## MG-725 (2026-12-05)

Table: chore/mg725-redteam-dispositions @ 42b9833b. Evidence commit d319fe3c (freeze). Checked by research by reading the
frozen theory-definitions.md (TD) and theory-fixtures.md (TF) at d319fe3c and the dev fixtures on main c30e10b3. TD at
d319fe3c hashes to c89e75d8ad9bfc4b3fac3832c6d2a9055f0bce514c21495b20d8357051a6a9a8 (manifest value); TD and TF are
unchanged between d319fe3c and main c30e10b3.

| finding | sev | engineering | research | commit checked | why |
|---|---|---|---|---|---|
| 1 | blocker | fixed | verified | d319fe3c | TD 3 example 3b alternative is now A4->E5 / D4->A3: 69-62 = 7 -> 76-57 = 19, d_u +7, d_l -5, contrary; TD 13 and TF 7 carry `hn.fifth_to_twelfth_contrary`; dev fixtures present |
| 2 | blocker | fixed | verified | d319fe3c, c30e10b3 | TD 12 "Output and scoring" scores by `acceptable` (empty means only null), tied results by any tied key, `construction_key` not required, all voices at tick 0; TD 15 defers key scoring to TD 12. Dev labels match: K5 `construction_key` null with acceptable {C major, A minor}; K6 pentatonic 6 acceptable keys; K6 chromatic acceptable [] with reason flat_distribution |
| 3 | major | fixed | verified | d319fe3c | TD 2 "Input scope (convention)": input quantised and legato, performed MIDI needs a declared, versioned preprocessing step (the finding's second fix option). The step itself is carried into MG-742's spec (MG-874 item 8); research checks it there |
| 6 | major | fixed | verified | d319fe3c | TD 9 step 2 (a rest in [tc, tc+480] before a new pitch ends the line), TD 10 reuses it, example 9e, `hn.lt_line_ends` in TD 13, TF 7 and dev fixtures; no `lt.rest` case remains |
| 7 | major | fixed | verified | d319fe3c | TD 9 step 4 limits the exception to a new span I (i); Decisions state V -> vi needs 7 -> 8; example 9f; TF 7 positive `lt.inner_down_not_i` present in dev |
| 8 | major | fixed | verified | d319fe3c | TD 2 Chord map: out-of-vocabulary romans and gaps are `unknown`, touching boundaries `not_applicable` `unknown_chord`; TD 11 same for phrase ends |
| 9 | major | fixed | verified | d319fe3c | TD 3 octave-shift exception (both motions multiples of 12), example 3d (74->86 / 67->79 no finding), `hn.octave_shift_fifth` in TD 13, TF 7 and dev |
| 12 | major | fixed | verified | d319fe3c | TD 10 rising-seventh exception V4/3 -> I6 with the seventh rising by step to degree 5, example 10c, `hn.seventh_rising_43` in TD 13, TF 7 and dev |
| 14 | major | fixed | verified | d319fe3c | TF 5 `reading_dependent` adds `rest_bridged`, `hc_v7`, `dc_broad`; TD 13 tags the four named negatives; `hn.adjacent_unison` defined as held or re-struck |
| 15 | major | fixed | verified | d319fe3c | TD 11 row `none` with `none_reason` (v7_final, inverted_v_final, v_to_iv, other) and "every phrase end with known spans has exactly one `cad.type` finding"; example 11g; TD 15 match includes `none_reason` |
| 5 (fixed part) | major | partly fixed | verified (part) | d319fe3c | TD 9 steps 1-3 (n = last onset in the ending span, may be held; r = first different pitch within one beat), TD 10 same, example 9d. Remaining parts: see rulings |
| 11 (fixed part) | major | partly fixed | verified (part) | d319fe3c | TD 11 *Top* = last onset of the highest voice in the final span, else tf-1 from the penultimate span, else none; `no_top`; example 11f; `cd.pac_appoggiatura` in TF 7 and dev |
| 13 (fixed part) | major | partly fixed | verified (part) | d319fe3c | TF 6 plant location (every fitting grid position, first and last transitions); `pf.crossed` (TF 7, example 3c, in dev); examples 12c (first-place tie) and 12d (non-C tonic) |
| 17 | minor | rejected | rejection accepted | d319fe3c | The finding itself called D4 defensible; D4 is a documented reversible decision (TD 14) and every contrary case is tagged `consecutive`, so the stricter reading can be recomputed without a rule change |

### Rulings on the deferred and partly fixed majors (MG-874)

MG-725's acceptance is a frozen, internally consistent definitions text with fixtures whose labels follow it. None of
the five open majors makes the frozen text contradict itself or a label contradict the text; each is a reading the
text states (or a missing fixture) that limits what later results may claim. So each is (a), with the condition
listed, which binds the consumers rather than MG-725.

| finding | ruling | condition |
|---|---|---|
| 4 crossing persistence | (a) deferral acceptable | D1 is stated with its articulation dependence (TD 6, TD 14). Any E51 or paper statement about crossing names the D1 onset-count reading |
| 5 rest (non-step clause, appoggiatura at tc, 3 fixtures) | (a) deferral acceptable | The appoggiatura-at-tc false positive is a known false-positive class of the frozen rule. Until MG-874 lands, product use of `vl.unresolved_leading_tone` / `vl.unresolved_seventh` on generated songs (MG-742, MG-753) lists it in its known limitations, and no paper claim reports those rules' precision on non-constructed music |
| 10 pop scope and voice separation | (a) deferral acceptable | TD 7 and TD 16 say pop findings are a convention until a voice-separation step exists. MG-742/MG-753 must not apply spacing, crossing or leading-tone findings to polyphonic pad tracks as product verdicts before MG-874 item 2, and keep pop findings apart in reports |
| 11 rest (`cd.top_rest` fixture) | (a) deferral acceptable | The rule (`no_top`) is fixed; only the fixture is missing |
| 13 rest (fixture gaps) | (a) deferral acceptable | E51 runs on the frozen v1 fixtures; its result lists the uncovered cases (off-beat 2.5 plants, ornamented fifths, multi-finding passages, `pf.crossed` outside chorale, Albrecht-Shanahan example) as untested, and MG-874 fixtures are reported as a secondary set |

Also checked: MG-874 must be present in `.autonomy/ledger.json` after tonight's amendment window (research rechecks).
The MG-728 red team found three MG-725 fixture-label defects (MG-728 findings B4: cadence hard negatives list `cad.type`
in both `expected` and `expected_absent`; M1: `no_upper_pair` not-applicable reason absent from TD; M2: worked example
10c chord-map `bass_pc` contradicts the sounding bass). They are dispositioned in MG-728's table; each that changes a
label or definition needs an MG-874 (or MG-875) line.

Result: MG-725 has 0 open blockers, 0 unverified fixed majors, 5 majors deferred to MG-874 with acceptable rulings.
MG-725 can be recorded at the next gate from research's side.
