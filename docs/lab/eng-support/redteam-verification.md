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

## MG-736 (2026-12-05)

Table: specs/736-*/redteam-dispositions.md @ 2a19c109 (worktree agent-abcbf18bbc75a82b9, feat/mg-736-key-estimate).
Cited commits 8c0359b1 (spec), d495888c (plan, research, data model, contract), 7d974140 (tasks), all ancestors of
2a19c109. MG-736 is in its spec phase: research verified the spec text; the implementation is checked when it lands
(the cited tests T006, T008, T009, T013, T015, T018, T019 must exist and pass at the merge commit).

| finding | sev | engineering | research | commit checked | why |
|---|---|---|---|---|---|
| 2 | major | fixed | verified (spec) | 8c0359b1 | FR-002/003/009/016: `key` is the D7 key, `legacy_key`/`legacy_score` keep the argmax and are what the existing callers read; US1-3 is the augmented triad (key C major, tied [C, E, Ab major], legacy Ab major) |
| 3 | major | fixed | verified (spec) | 8c0359b1 | FR-009/010: `key` null, score/runner_up/margin null on empty or flat input, not an error; FR-019: structure adherence `section.key_estimate` fails on a null key ("flat pitch-class distribution"), defined input unchanged |
| 4 | major | fixed | verified (spec) | 8c0359b1 | FR-007 states the Bass-role rule, the no-op on the MG-725 .mid files, the null E52 ablation on .mid, and reference comparison at 1.0 with the input format; FR-018 repeats 1.0 for the oracle |
| 1 | blocker | deferred (MG-876) | deferral accepted | 8c0359b1 | Lead decision B1: `as` not offered (FR-004), refused as an option (FR-010), FR-015 states the AS 2013 caveat for MG-876. E52 pre-run note research/paper ca53426c |
| 5 | major | deferred (MG-876) | ruling (a) | 8c0359b1 | The hand values are Euclidean `as` only; with `as` out of scope there is nothing to test here. Pearson rotation is guarded by 12d, normalisation is not used by Pearson. MG-876 must add the 12a/12b/12d Euclidean values verbatim |

Note on #6 (minor, fixed): the runner-up rule cites MG-728 RD8. The same rule and the 12b answer are in the research
red-team finding 6 text, so the decision has a source other than RD8; see the exposure ruling below.

## Exposure of MG-728's reading decisions (B5), ruling 2026-12-05

Facts: MG-728 keeps its reading-decision table RD1-RD15 inside its spec.md (section "Reading decisions"). MG-753's spec
agent saw the rows (disclosed, spec.md line 31). MG-736's spec agent read MG-728's spec.md at 695fa545 and cites RD8.
MG-742's plan excludes the RD table explicitly and discloses no exposure.

Ruling: the exposure matters for one measure only, and is handled by reporting, not by redoing the specs.
- E51's falsifier and primary (precision and recall against construction labels) do not involve the reference, so
  they are unaffected. Product-vs-reference kappa (E51) and estimator agreement with the reference (E52) are
  descriptive; on points an RD settles, agreement is no longer independent evidence.
- Required of MG-753 (and MG-736 for RD8, RD9, RD14): a decision table in the spec, one row per reading decision the
  feature makes, with the frozen-text sentence (or red-team finding) it rests on and the matching RD number where one
  exists. A decision with no frozen sentence and a matching RD is marked `rd-exposed`.
- E51 and E52 report agreement with the reference split into candidate locations whose outcome depends on an
  `rd-exposed` decision and the rest; any statement about independent agreement uses the rest only (pre-run note in
  the paper v2 deviation log).
- Prevention: later product-checker briefs read only MG-728's contracts/reference-cli.md and the FR text, never its
  spec.md headings or full file.

## MG-753 (2026-12-05)

Table: specs/753-mg-753-located-harmony-and-cadence-checkers/redteam-dispositions.md @ 3b954a2a (feat/mg-753-cadence);
spec changes d007db89 (ancestor of 3b954a2a). Spec phase: research verified the spec, plan and tasks text; at merge the
fixture files tests/r6/theory/cadence/realised-spans.json (T005b) and classifier-table.json (T005a) and test T009 must
exist and pass, and research rechecks B1 there.

| finding | sev | engineering | research | commit checked | why |
|---|---|---|---|---|---|
| B1 | blocker | fixed | verified (spec) | 3b954a2a | FR-006 cuts realised spans at harmonic change over beat windows, never at bass onsets; a held bass under a label change and an eighth-note re-struck bass must not split or merge spans; +-5..30 tick offsets must not add spans; no one-bar cap; "MG-753 scope: the feature does not pass without it". FR-010 phrase end = onset of the harmonic span containing E-1. FR-024 lists the fixtures (driving bass V -> I PAC, I64 -> V -> I over held G PAC, +-5/15/30 shifts same spans with `diagnostic_unquantised`, humanised next-section attack); T005b writes them. FR-023 binds MG-756 and E17/MG-785 |
| M1 | major | fixed | verified | d007db89 | Edge Cases now "rests at a span's onset", quoting §2 |
| M2 | major | fixed | verified | 3b954a2a | Reading decisions R1-R26 with frozen quotes or red-team basis and MG-728 RD column; points (a)-(g) are R16-R22, each decided |
| M3 | major | fixed | verified (spec) | d007db89 | FR-007 seventh-superset rule: the added pitch class must sound more than half the span or at the onset for at least one beat; US3-6 controls for the three counterexamples |
| M4 | major | fixed | verified (spec) | d007db89 | FR-021 covers every §11 row and reason, a multi-reason IAC, no_top both ways, viio/viio7/V7 -> I, DC both forms, PC major and minor, every none_reason incl. tonic pedal and viih7, final I6, bass none, minor v -> i, merged penultimate with bass change, voice crossing; T005a |
| M5 | major | fixed | verified | 481d4333, d007db89 | FR-020 cites MG-728 contracts/reference-cli.md "Shared exact-multiset scoring rule" (present at 481d4333); a rule in both lists is scored by `expected`; label content to MG-874 |
| M6 | major | fixed | verified (spec) | 3b954a2a | FR-018 `diagnostic_unquantised` for any onset or end off the PPQ/4 and PPQ/6 grids, with `off_grid_notes`, precedence over polyphonic; FR-023 consumer rule (exclude from primaries or report separately with counts) |
| m3a | minor | deferred (MG-874) | deferral accepted | d007db89 | The stand-alone part of m3 (we-10c chord-map bass_pc 7/0 vs sounding D/E); R1 never reads bass_pc, so MG-753 does not depend on it |
| m3b | minor | rejected | rejection accepted | - | The contra-* part of m3 was the red team's error: contradiction passages put the chord map in another key by design (contra-fifth-b4-k01min-v0: Abm over C#) |

rd-exposed rows: R3/R18 (minor v -> i as `unknown_chord`) and R10 (integer-tick labeller weights). Both accepted.
R3: §2's vocabulary rule ("outside this vocabulary ... is `unknown`", boundaries "not checked") already gives the
not_applicable reading, and §11's "no cadence" is consistent with it, so the RD2 choice is the better-supported reading;
it stays marked, and E51 agreement on minor v -> i phrase ends is counted in the rd-exposed set. R10: integer ticks vs
beats changes no label except at exact coverage ties; it stays marked for the same split.

Result: MG-753 has 0 open blockers or majors; spec-level verification complete. Merge allowed from research's side;
pass needs the T005a/T005b/T009 evidence at the merge commit (research rechecks B1 on the fixtures).

## MG-742 (2026-12-05)

Table: specs/742-mg-742-located-voice-leading-checkers/redteam-dispositions.md @ d22acea6 (feat/mg-742-voice-leading);
spec 3efee748, plan/tasks/contract ce154df2, both ancestors of d22acea6. Spec phase: research verified spec and plan
text; at merge the micro-cases (FR-017, T009), the consistency test (T016), `oracle-changes.md` and the SC-006 evidence
with `oracle=ran` must exist. Rule applied: a fixed row with a deferred part counts as fixed only if the part kept in
MG-742 closes the finding on its own.

| finding | sev | engineering | research | commit checked | why |
|---|---|---|---|---|---|
| B1 | blocker | fixed (+label content to MG-874) | verified (spec) | 3efee748 | FR-015/SC-002: a worked example passes only when the vl.* findings multiset equals `expected` exactly (cites MG-728 shared rule @ 481d4333); a checker flagging we-3d now fails. The scoring closes the blocker without the label change; label content is a clean-up |
| B2 | blocker | fixed | verified (spec) | 3efee748 | FR-014: every finding records `scope` sourced/convention/metric and `kind` verdict/observation; pop spacing, crossing and LT findings on any pair or voice are convention observations; metric findings scope metric; consumers drop or segregate (C2) |
| M1 | major | fixed | verified (spec) | 3efee748 | FR-017 (a) role order by median pitch unless an explicit (subset) order; (b) roman from symbol root and pcs by a declared quality table, else unknown; (c) key per tick, `key_change`, `no_key` when the key is only the default |
| M2 | major | fixed | verified (spec) | 3efee748 | FR-006/007: `metric.voice.*` ids, schema `mg.theory.metric_finding/1`, never vl.*, never mixed; the rate is "a descriptive share ..., not evidence of construct validity" |
| M3 | major | fixed | verified (spec) | 3efee748 | SC-003: witness check on 100% of metric findings, one-tick shift detected, at least one finding per metric and one seventh-branch hit |
| M4 | major | fixed (+ambiguity to MG-874) | verified (spec) | ce154df2 | plan P-RD1 records the literal §9 step 1 reading with its sentence; FR-017 micro-cases pin it; oracle disagreement on such cases triaged as reading-dependent. Recording the reading closes the finding; the text fix is MG-874's |
| M5 | major | fixed | verified (spec) | 3efee748 | FR-017 lists every micro-case of the finding (closed window, bass at onset with V7 -> V4/3 merge, V|V|I merge, chord gap, E(i,j) runs, no bass exception, octave shift chorale and +12/+24, NA precedence, P-RD1); SC-002 requires 100% |
| M6 | major | fixed | verified (spec) | 3efee748 | FR-016: rule-level `input_out_of_scope` (meter, ppq, off_grid on the 40-tick grid, short_gap < 120 ticks) for every vl.* rule but range, instead of findings |
| M7 | major | fixed (+(b) to MG-728, test-split counting to MG-808) | verified (spec) | 3efee748 | FR-011 oracle-change log with deciding sentence, scan stated as a proxy; SC-005 dev agreement is "a development check, never an E51 result", `oracle=ran` required, skipped fails. The kept parts close the product side; (b) is reference-side and belongs to MG-728 (research checks it in MG-728's table); test-split counting is already fixed in the E51 pre-run note (research/paper 300ebfcb) |

B5 disclosure (RD15 seen in a keyword search): no effect. RD15 states the not-applicable shape `{rule: reason}` with
`no_upper_pair`, which MG-728's contract and the MG-725 labels (48 two-voice labels) state too; it is a format, not a
reading of an ambiguous sentence, so no MG-742 decision is `rd-exposed` and E51 needs no split for MG-742. MG-742's
own reading decision P-RD1 was not seen in any RD row.

Result: MG-742 has 0 open blockers or majors; spec-level verification complete; merge allowed from research's side.

E51 consumer ruling (asked by the PM): yes. FR-016 makes humanised or swung songs `input_out_of_scope` for every timing
rule, and engine output is humanised and grooved by default, so E51's song disagreement set would be nearly empty. The
MG-808 brief measures the song disagreement set on the unhumanised realisation (same plan and seed, humanize false,
groove amount 0) with the E17 note-identity check, and reports `input_out_of_scope` counts by cause per song on both
realisations (short_gap may still fire on unhumanised output if the engines leave articulation gaps under 120 ticks).
E51's primary (precision and recall on the test split) is unaffected.

## MG-728 (2026-12-05)

Dispositions: specs/728-mg-728-reference-theory-checkers-built-from-the-frozen/redteam-dispositions.md at 109bd6b1 /
ef04e6f0 (23 rows plus MG-742 M7(b)); fold-in 695fa545, contract 481d4333 and 3e8d0fcf, branch tip d590b92d. Checked
on the tip: the frozen hashes in the protocol match the two reference files (cba40495..., 331ab55b...), `selftest`
prints OK (31 worked examples cross-checked, 6 key examples, 17 input defects) and `dev` prints OK (0 mismatches on
every rule and the 216 not-applicable dicts; key passages kk 165/168, temperley 166/168, reported per class).

Clean-room check against the authoring agent's own tool log (red-team M7; engineering session 36cdff1d, MG-728
subagent transcript, 171 tool calls):

- v1 is genuine. The reference was written in one Write call at 23:43:14 UTC whose content hashes to `5c445ddc...`, the
  archived blind v1. The first dev run followed at 23:45:24 with no edit in between. Research re-ran the dev mode of
  7473a31e on the archived v1 and got the protocol's blind table exactly: 0 mismatches on all nine rules (1,627 passage x
  rule checks), 48 not-applicable dicts (the `no_upper_pair` convention, row A1), kk 165/168.
- No forbidden path was opened before the freeze: no read, grep or cat of src/theory, metric_voice, analysis.cpp,
  tests/oracles, scripts/experiments, eng-support/theory-definitions or out/mg725-redteam. The red-team findings
  (research out/mg728-redteam) were read at 23:48, after v1 and the first dev run, as the protocol says.
- The label-exposure record is incomplete (correction needed, see conditions). Before v1 the agent read five full
  labels, not four: cd.dc-chorale-k03min-0199, contra-fifth-b4-k01min-v0, key-k1-b4-k00maj-v0, we-10a and we-12c (the
  protocol omits we-12c). After v1 was written and before the first dev run it also printed the we-3a label (v1 was not
  changed). "It gave no rule outcome" is too strong: the cd.dc label holds one cad.type finding, and we-10a, we-12c and
  we-3a hold worked-example outcomes (results the definitions text states). The survey printed one evidence object per
  rule without tick or voices, which matches the protocol. Effect: small. Three of the labels restate the text, and one
  cadence passage outcome and nine evidence shapes cannot steer 1,627 checks. The blind v1 counts stand as the
  independence measure.
- After the hand-back, while moving the reference, the agent listed scripts/experiments, printed its README (which
  describes validity.py) and grepped `glob(` lines in its Python files (two lines of validity.py, file-globbing only, no
  rule code). This came after v1 and the dev runs, so it does not touch v1. It still has to go in the protocol, because
  FR-005 bars that directory.

| finding | sev | engineering | research | commit checked | why |
|---|---|---|---|---|---|
| B1 | blocker | fixed | verified | 695fa545, d590b92d | SC-002 and US2-AS5: 247/247 rule and worked-example passages are gated; key and contradiction correctness is reported per class and profile; key.estimate is gated by 12a-12d and the property tests; the dev output on the tip shows this |
| B2 | blocker | fixed (record needs correction) | verified | 695fa545, transcript | FR-008a and SC-006; the v1 archive hash equals the pre-dev Write; the blind counts were reproduced by research; rows A1, A2, F1-F3, none decided by "matches the label". Label list correction is a condition below |
| B3 | blocker | fixed | verified | 695fa545 | FR-008: pass = 0 unadjudicated mismatches; `KNOWN_LABEL_DEFECTS` excluded by id, count printed (0 at the freeze); protocol section 8 |
| B4 | blocker | fixed (label content to MG-874) | verified | 481d4333 | contract "Shared exact-multiset scoring rule" item 4 and "Matching and scoring"; test dev() scores a rule in `expected` by `expected` only; the 12 ids listed in protocol section 8 |
| B5 | blocker | fixed | verified | 695fa545 | FR-005 both directions and the contract header. The frozen scan only covers the reference files; the product direction is a written rule recorded in the product specs. That is what the finding asked for, since a scan cannot show reads. Product agents' tool logs: see the line below the table |
| M1 | major | fixed | verified | 695fa545 | FR-003 and RD15 name `no_upper_pair`; reference line 514; the not-applicable value is a dict in the contract and dev() |
| M2 | major | fixed | verified | d590b92d | `bass_pc()` reads `voices[-1].pitch_at(span.tick)`, never the chord map; RD13; we-10c recorded as a fixture defect for the MG-725 follow-up |
| M3 | major | fixed | verified | 695fa545 | RD1-RD12 cover the twelve points of the finding; RD13-RD15 added; FR-012 |
| M4 | major | fixed | verified | d590b92d | `pitch_class_vector()` sums integer ticks; RD14 flat = all equal integers; row F1 |
| M5 | major | fixed | verified | 695fa545 | `unknown_chord_cases()`: V/V, bVII at a phrase end, a gap, minor v -> i, key null with a chord map |
| M6 | major | fixed | verified | d590b92d | the contract lists every exit-5 condition of the finding; `main()` returns 5 on InputError, 1 on an internal error; 17 planted defects pass |
| M7 | major | fixed | verified (with corrections) | 695fa545, transcript | the FORBIDDEN list was widened and importlib replaces sys.path. Research checked the opened-file list against the tool log (above): no forbidden open before the freeze; the label list and the post-freeze move need corrections |
| M8 | major | fixed | verified | d590b92d | selftest prints 31 worked examples cross-checked with the we-* note lists (bass_pc excluded); the check caught the 11a/11c-11g final-chord typing |
| M9 | major | fixed | verified | 695fa545 | `synthetic_cases()` (a)-(h); `rank()` split out; mutation checks listed in protocol section 10 |
| M10 | major | fixed | verified | 695fa545 | FR-011 and protocol section 9: quoted sentence, no C++ read, frozen files kept, v1 pre-registered |
| m1-m8 | minor | fixed | accepted | 695fa545 | not individually re-verified (minor) |
| MG-742 M7(b) | major | fixed | verified | 3e8d0fcf | contract "Reference maintenance rule": reference maintainers never edit src/theory/checkers_voice.cpp or other product checkers, and the reverse; every fix gets a new MG id, version bump, set hash and change log; v1 stays pre-registered. This closes MG-742's M7 |

Product agents' tool logs (B5, checked by research): the spec-phase agents of MG-736 (abcbf18b), MG-742 (a7ac7fa8)
and MG-753 (aeedb674) never read, grepped or printed a file under tests/r6/theory/reference/ or sections 5-8 of the
protocol; their only mentions of the path are in text they wrote (their specs' independence lines). MG-736's earlier read
of MG-728's spec.md (RD table) stays covered by the `rd-exposed` ruling above.

"0 mismatches on the dev split" (asked by the PM) is a check, not an accuracy result. The dev labels are the MG-725
detector's output from the same text (theory-fixtures 1.3), so it shows that two agent-written implementations agree
on the dev split. The meaningful number is the blind one: v1, written before any dev run, agreed with the detector on
all 1,627 rule checks; the only differences were the 48 not-applicable dicts, a naming convention. The paper may report
that sentence descriptively. It is not an E51 number: no dev passage enters E51 (deviation log, E51 note).

Conditions before merge (documentation only; the protocol is not in the frozen hash list):

1. Protocol sections 3 and 4: list the five labels read before v1 (add we-12c) and the we-3a label printed after v1 was
   written and before the first dev run; replace "it gave no rule outcome" with what was seen (one cadence passage
   outcome, three worked-example outcomes stated by the text, one evidence shape per rule).
2. Protocol section 3: add the post-freeze opens during the move (scripts/experiments listing, README, `glob(` lines of
   its Python files incl. two of validity.py; no rule code), so the opened-file list matches the tool log.

After the move to scripts/experiments/theory_reference/ research rechecks:

- theory_reference.py is byte-identical (cba40495...).
- The blind-v1 archive is unchanged (5c445ddc...).
- The diff of test_theory_reference.py touches only path strings and the scan list. Its hash will change because it
  hard-codes the old path (line 513) and forbids the string `scripts/experiments`, its new home.
- The scan still bars validity.py, stats.py, `import validity`, `import stats` and every other scripts/experiments
  path.
- FR-005, the contract header and the protocol bar product agents from the new directory.
- The protocol logs the move as a pre-freeze change with old and new hashes.

Result: MG-728 has 0 open blockers or majors. Merge is allowed from research's side once conditions 1 and 2 are in and
the post-move recheck passes.

## Follow-up ids in the ledger (amendment window, main 232ce6f9, checked 2026-12-05)

MG-871..876 are in `.autonomy/ledger.json`, all `pending`. MG-753's predecessors are MG-736, MG-651, MG-652 and
MG-725; MG-742 was dropped, which is fine because MG-753's B1 fix (harmonic-change spans) does not use MG-742.

| id | carries | research check |
|---|---|---|
| MG-874 | MG-725 majors 4, 5, 10, 11, 13 (item 3); minors 3, 18, 22; label content (expected_absent, not-applicable) for MG-742 and MG-753 M5; MG-728 B4 (hn.cadence_* double listing) and M2 (we-10c bass_pc), MG-753 m3a and m1; MG-742 M4 held/prepared tendency tones (item 2) | complete except one item: the definitions-version request of MG-728 row A1 / finding M1 (name the not-applicable reason `no_upper_pair` for a rule with no eligible pair in the definitions text) is not named. It is minor; add it to item 1 or record it in MG-874's spec. Note: the MG-725 ruling's "MG-874 item 2" for pop voice separation is item 3 in the ledger text; the condition is unchanged |
| MG-875 | reference checkers move to MG-874's definitions version with a version bump and change log; known-fixture notes cleared; any later MG-728 deferral | complete; matches the contract's reference maintenance rule |
| MG-876 | `as` profile verified against the 2013 source, 12a/12b/12d Euclidean values, verification fixture, first/last-eight-measures caveat, `as` absent or refused everywhere until it passes | complete; matches the MG-736 deferral conditions and the E52 pre-run note (the `as` arm runs only with the MG-876 verification commit) |

## MG-728 post-move recheck (d041e75a, 2026-12-05)

- theory_reference.py at scripts/experiments/theory_reference/ hashes to cba40495... (byte-identical); the blind-v1
  archive is unchanged (5c445ddc...); tests/r6/theory/reference/ is gone. The protocol table and the frozen list give the
  new test hash d71300a4... and set a317540b..., which match the files.
- The diff of test_theory_reference.py (git mv, 96% similarity): ROOT is now parents[2]; the frozen prefix is derived from
  the file's folder; FORBIDDEN adds stats.py and the `from` import forms; a regex refuses every scripts/experiments path
  except theory_reference/; two new self-tests. No rule or scoring code changed.
- On an archive of d041e75a, selftest, dev and frozen all print OK.
- The protocol corrections are in (02919384): five labels before v1 (we-12c added), the we-3a print, the outcomes seen,
  the move-time openings of scripts/experiments (section 3), section 11 with old and new hashes, and the dev count worded
  as an agreement check. FR-005 and the contract header bar product agents from the new folder.
- PM question (does the own-folder allowance let the reference read more?): no. The reference imports only argparse,
  json, math and sys, and opens one file, the notes path given on the command line. The frozen check refuses any added
  file in its folder, so the folder can hold only the two frozen files; under `python -I` the script folder is not on
  the import path. One gap in the guard, for future edits only (any edit is a new MG id under the maintenance rule): a
  string like `scripts/experiments/theory_reference/../corpus.py` would pass the regex. Validity.py and stats.py are
  still caught by name. Recorded for MG-875: refuse `..` in the scan.

Result: MG-728 is verified after the move. Merge allowed from research's side.

## MG-713 source check: Bhagat and Hovy 2013 paraphrase classes (2026-12-05, PM request)

Source read: Bhagat, R. and Hovy, E. (2013). What Is a Paraphrase? Computational Linguistics 39(3), 463-472 (squib),
doi:10.1162/COLI_a_00166. Read in full from the ACL Anthology open-access PDF (https://aclanthology.org/J13-3001.pdf,
fetched 2026-12-05; the MIT Press page refused the automated fetch). The classes are defined in section 2,
"Paraphrasing Phenomena Classified", pp. 464-469 (numbered 1-25, pp. 465-469). Table 1 on p. 470, "Distribution and
Precision of paraphrases", repeats the same 25 in the same order and adds row 26, Unknown.

Class names in the paper's order: 1 Synonym substitution; 2 Antonym substitution; 3 Converse substitution; 4 Change of
voice; 5 Change of person; 6 Pronoun/Co-referent substitution; 7 Repetition/Ellipsis; 8 Function word variations;
9 Actor/Action substitution; 10 Verb/"Semantic-role noun" substitution; 11 Manipulator/Device substitution;
12 General/Specific substitution; 13 Metaphor substitution; 14 Part/Whole substitution; 15 Verb/Noun conversion;
16 Verb/Adjective conversion; 17 Verb/Adverb conversion; 18 Noun/Adjective conversion; 19 Verb-preposition/Noun
substitution; 20 Change of tense; 21 Change of aspect; 22 Change of modality; 23 Semantic implication; 24 Approximate
numerical equivalences; 25 External knowledge.

Names and order in the code and README: `BH_CLASSES` in scripts/experiments/validity.py (5d11ef85) and the README class
lists in tests/r6/metamorphic/briefs/ match all 25 in the paper's order, in snake case. The paper has no reorder class,
so the README is right that clause reorder has no class. The paper says changes "may be accompanied by" function-word
changes and restructuring, and its footnote 2 allows permuted words in the human-judgment test. That supports reorder
only as a side effect, not as a class.

Template tags against the paper's definitions:

| template | tag | verdict | why (paper definition) |
|---|---|---|---|
| `fw_filler` ("Here is my brief." prefix) | function_word_variation | mismatch | class 8 changes function words (light verbs, prepositions, determiners, adding or removing a preposition or determiner) without affecting semantics. A whole added sentence with content words is not class 8; the paper never pairs filler with it. Move to the untyped scope forms beside clause reorder, or drop it |
| `fw_tempo_of` (124 BPM -> a tempo of 124 BPM) | function_word_variation | mismatch | adds the content noun "tempo", not only function words. Phrase-level class 1 (a word or phrase replaced by a synonymous phrase) fits; retag `synonym_substitution` |
| `fw_key_of` (in C major -> in the key of C major) | function_word_variation | mismatch | same: adds the content noun "key"; retag `synonym_substitution` |
| `vn_length` (should last / run N bars -> a length of N bars) | verb_noun_conversion | weak | class 15 replaces a verb by its own nominalised form (interrogated -> interrogation). "length" is not the nominalisation of "last" or "run". Either retag `synonym_substitution` or rewrite to a true nominalisation |
| `voice_passive` | change_of_voice | match, note | the imperative -> "is to be written" is class 4. "Keep it" -> "It should be kept" also adds a modal (class 22, excluded); "should" keeps the requirement, so the targets hold; state it in the README |
| `syn_*` (lexicon, numerals in words, BPM spelled out, metre and key spellings) | synonym_substitution | match | class 1 covers word or phrase synonyms, near-synonymy included; the README already states the numeral and notation extension |

Effect: the texts and targets are unaffected (the audit checks targets, not tags). Only the claim "every template
carries exactly one Bhagat-Hovy class" is wrong for 3 templates (4 with `vn_length`). The fix changes the tags in
validity.py, the README and the regenerated set files, which carry the classes in their records, so the manifest hash
changes. It must land before MG-716 runs the parser and E42 freezes the set hash.

Proposed source register entry (engineering assigns the id; nothing copied beyond class names):
category paper; title "What Is a Paraphrase?"; authors Rahul Bhagat, Eduard Hovy; year 2013; venue Computational
Linguistics 39(3):463-472; doi 10.1162/COLI_a_00166; url https://aclanthology.org/J13-3001.pdf; verification_level
"full text read"; locator "section 2 pp. 464-469 (classes 1-25); Table 1 p. 470"; claim "25 lexical operations that
generate quasi-paraphrases, with distribution in MTC and MSR samples and human-judged precision per class (kappa 0.66)";
limitations "lexical perspective only; precision from 10 sentences per class and two annotators; distribution from 210
and 145 phrase pairs"; informs MG-713, E42.

## Method reviews: MG-779 (E15) and MG-777 (E14), main ea91807e (2026-12-05, PM request)

### MG-779, E15 canary egress

Frozen E15 text (docs/lab/round6/experiments-r6.md, entry E15): the runner polls `Get-NetTCPConnection -OwningProcess`
and `Get-NetUDPEndpoint -OwningProcess` every 100 ms; "Polling can miss connections shorter than the interval (stated
as a limit)"; an OS packet capture is an optional extension, not part of pass; the paper may cite "out-of-process
endpoint polling at 100 ms plus in-process counters; no OS-level capture in the pass". Support predicate:
endpoints_owned == 0 and canary_egress == 0.

(a) Short connections. The preregistration claims only what 100 ms polling can see, and it states the miss as a limit.
So no narrowing is needed and no new source is required for pass. Neither ETW Microsoft-Windows-Kernel-Network nor the
WFP audit events 5156/5157 are needed, and both need administrator rights or an audit-policy change (an owner setting),
so neither belongs in the pass. One cheap source that does not sample is recommended as a reported secondary check (not
in the predicate): the import table of the studio CLI binary and its loaded DLLs, scanned for ws2_32, winhttp, wininet,
dnsapi and Qt Network. The entry already says the CLI is Qt- and network-free; showing it has no socket or resolver
import covers short connections and resolver use better than any polling rate. It must be reported as a secondary
diagnostic, never as the measure of the primary. Every paper sentence keeps the frozen wording: polling at 100 ms, short
connections may be missed.

(b) UDP send-to and DNS. A UDP send-to binds an implicit endpoint that stays in the UDP table while the socket is open,
so it is seen unless the socket lives under one interval, which is case (a). A name lookup through the system resolver
is sent by the DNS Client service (svchost), not by the product's pid, so the frozen measure cannot attribute it. It is
outside the frozen primary and must be stated as a limit in the E15 result and in any C10 sentence (offline means no
endpoint owned by a CLI process; resolver traffic is not attributed). The import-table check above is the evidence that
the CLI makes no lookup. Canaries are in briefs and notes, not host names, so the canary measure is not affected.

(c) IP Helper tables instead of the cmdlets. Yes, this is a preregistration deviation: the frozen text names the two
cmdlets. It must be recorded before the run in the paper v2 deviation log (pre-run notes) and in every run's
deviations.md, which MG-779 already writes. Two reasons make it acceptable. First, the cmdlets measured 400-940 ms per
call, so keeping them would break the frozen 100 ms interval, which is the substantive parameter. Second, the cmdlets
read the same kernel owner-pid tables, and the self-test shows both sources agree on a planted loopback process. It
narrows the measure in one place: TCP sockets that are only bound (no connect, no listen) appear as Bound in
Get-NetTCPConnection but not in the IP Helper TCP tables. A bound-only socket cannot send, but the frozen primary counts
"endpoints of any kind". Condition: either add a slower cmdlet sweep for TCP state Bound (for example once a second and
once at unit end, recorded with its interval), or state in the deviation note that bound-only TCP sockets are not
counted. Research recommends the sweep, because it keeps the frozen count whole. Research records the pre-run note in
the deviation log once engineering confirms which option it took.

Verdict: method accepted with the conditions in (c) and the limit statements in (a) and (b). The import-table secondary
is recommended, not required.

### MG-777, E14 mocked provider fault grid

Contract specs/777-mg-777-e14-mocked-provider-fault-grid/contracts/e14-grid.md checked against the owner rule in
include/midigenesis/ai/resilience.h. Only a rate limit (429, documented as refused before processing) is resent;
500/502/503, 529, timeouts and dropped connections may already have been processed and are never resent. decideRetry
checks isAutoResendable before the policy and the retryable flag.

- `ok, 2` for 429 under rate_limit_only and resilient agrees with the rule: a 429 is a definite rejection. Under none it
  is `failed:rate_limited, 1`. Correct.
- timeout, server_error (503) and uncertain_delivery end failed with 1 call under every policy. Correct, including
  under resilient, whose retry list holds only RateLimited (validateRetryPolicy refuses any other kind;
  tests/unit/test_resilience.cpp:238 proves that refusal independently of the mock).
- Reset after send: the uncertain_delivery row is that case (mock.uncertain_delivery, "the request may have been
  delivered"), with 1 call in all three policies. Only the two retrying policies prove no resend, since none never
  retries; that is enough. Note that the mock also sets retryable=false on this failure, so the cell is passed by two
  guards. The kind rule alone is proven by the unit test above, which is enough.
- Finding (major, fix before the run): plan.md defines an automatic resend as "an uncertain_delivery cell with more
  than 1 provider call". By the owner rule, timeout and server_error are uncertain too. truncated_stream is also a
  request the provider processed and charged, so a resend would charge twice. A second call in those cells would fail
  the support predicate through the documented-state share, but the secondary metric `automatic_resends`, which C12
  cites, would read 0. Fix: count an automatic resend as more than 1 call in any cell whose fault is not auto-resendable
  (every row except rate_limited). This is a metric definition in plan.md and data-model.md plus the analysis. It
  changes no frozen E14 text (the entry says "automatic resends of uncertain requests (expected 0)"), so it is a
  wording fix before any run.
- Minor: resilient and rate_limit_only give the same expected states in every row, so the grid cannot tell them apart.
  This is right under the owner rule, since they differ only in backoff and limits. State it in the result so the
  identical columns are not read as a missing test.

Verdict: grid accepted. One major (the automatic_resends definition) to fix before the run.

### MG-713 correction verified (origin/main 79457caa; chore beed870e, merge ae12316f)

- README and validity.py at generator version 2: `fw_filler` is the untyped scope form `filler_insertion`;
  `fw_tempo_of`, `fw_key_of` and `vn_length` are `synonym_substitution`; the `voice_passive` modality note is in;
  `function_word_variation` and `verb_noun_conversion` moved to the excluded list with the reason.
- Texts unchanged: every non-template field of the 240 records in main-01..24.json is identical between 5d11ef85 and
  79457caa (0 differences); only the class fields, the version and the hashes changed.
- Hashes: the manifest keeps the version 1 set 8d816496... under `previous_versions` and gives the version 2 set
  77c8ba40...; post-merge-correction.md lists both and cites 13d53346; the README change log cites it too.
- Source register S1259: the locator, DOI and verification are right. Two wording nits, which do not block MG-713:
  - S1259 `claim` says "lexical and structural classes". The paper presents all 25 from the lexical perspective
    (section 2), so it should read "lexical classes".
  - README line 56 still says "covered by verb/noun forms", but verb_noun_conversion is now excluded. It should read
    "covered by synonym substitution (vn_length)".

Result: the MG-713 findings of 13d53346 are fixed. Gate AX may record MG-713 on set 77c8ba40 from research's side.

## Merge-time checks: MG-736, MG-742, MG-753, MG-874 (main e31d279f, group tip 3090a745; 2026-12-05)

How it was checked: research copied mg_core_tests.exe from slot-3 (built 23:10 from the group branch at 925f289c,
which holds every group code commit; later commits on the branch are main merges and task ticks). It ran the group's
test programs against a clean `git archive` of e31d279f. The Python checks ran from the same archive. Every result
below is from that run.

| test | result |
|---|---|
| core.r6_key_modes | OK: 48 profile values, 12a-12d, augmented triad, 312 .mid/.mgl Bass pairs equal at bass_weight 1.0 and different at 2.0, refusals, undefined input, adherence guard, scan |
| core.r6_key_shipped_equivalence | OK: 806 compositions x 2 modes bit-identical |
| core.r6_key_notes_only_ignores_chords | OK: 4,846 chord-map variants byte-identical in notes_only |
| core.r6_theory_voice_checkers | OK: passages=240, label_defects=0, oracle=ran on 240 passages, oracle_label_defects=0 |
| core.r6_theory_voice_consistency | OK: 24 songs, 96 comparisons, 4,026 witnesses, 4 perturbations |
| core.r6_theory_cadence_checker | OK: 31 passages, 29 classifier rows, 15 realised fixtures (incl. shifts), 24 songs |
| core.r6_theory_cadence_modes | OK: realised identical 62/62 dev and 24/24 songs under chord-map changes; chord-map mode changed 186/186 and 188/188 |
| core.r6_theory_chord_labeller | OK: dev spans 62/62, planted 11/11 |
| core.r6_theory_fixtures_v2_load | OK: 158 notes, 158 labels |
| governance.r6_theory_definitions_v2 | OK (set 202eeebd...) |
| governance.r6_theory_reference_frozen | OK (reference unchanged by the group) |

- MG-753: tests/r6/theory/cadence/realised-spans.json (T005b) and classifier-table.json (T005a) are in the merge, and
  T009 (cadence_checker_check) passes. B1 recheck on the fixtures:
  - `driving_bass_v_i` (eighth-note bass re-striking the root under I | V | I) expects the spans I, V, I and a PAC at the
    phrase end, "never I -> I".
  - `cadential_six_four_held_bass` covers the held bass.
  - `humanised_next_section_attack` covers the early attack.
  - Each has shifted variants of +/-5, 15 and 30 ticks, which must give the same spans with scope
    diagnostic_unquantised.
  The test passes on all 15, so B1 is closed in code. The spec's decision table marks 2 decisions as rd-exposed (R3,
  R10; R18 restates R3), as accepted earlier. All tasks are ticked.
- MG-742: T009 (micro-cases) and T016 (consistency test) are ticked and both tests pass. oracle-changes.md is final
  ("none": no product change came from a reference disagreement). SC-006 evidence: oracle=ran on 240 passages,
  reproduced here. The E51 rules stand: dev agreement is a development check only, never an E51 number.
- MG-736: the spec's decision table marks 3 rows rd-exposed (the B5 ruling). The "Deferred to MG-876" section is
  present, and `as` is absent (the key_modes scan passes). Tasks T006, T008, T009, T013, T015, T018 and T019 are ticked,
  and their tests (key_modes, shipped_equivalence, notes_only_ignores_chords) pass.
- MG-874: theory-definitions-v2.md names `no_upper_pair` for `vl.spacing_upper` below three voices (MG-728 A1 / M1),
  with the reason order. The MG-725 dispositions file has a version 2 table: 16 rows, each citing a V-section of the
  version 2 file. The we-10c chord-map bass_pc is fixed to 2 and 4 (D, E). The version 1 files are unchanged
  (definitions_v2 and reference_frozen pass).

Condition (tracking, does not block AY): 7 of the 16 MG-874 rows end "checker implementation pending (follow-up id
from the lead)": MG-725 #3, #4, #5, #10, #18 and MG-742 M4 / P-RD1. They are defined in version 2, but the product
checkers still implement version 1. Under the follow-through rule a deferral needs a real MG id in the ledger. The lead
must name it, with the scope "implement theory-definitions v2 V5-V8, V11, V13 in the located checkers and the
reference (MG-875)", at or before the next amendment window. Until it passes, the consumer conditions of the MG-725
rulings stay in force:
- no pop pad-track verdicts;
- the appoggiatura false-positive limit is listed;
- E51 runs on the version 1 fixtures, with version 2 as a secondary set.

Result: MG-736, MG-742, MG-753 and MG-874 meet every merge-time condition research set; gate AY may record all four from
research's side.

## E29 vs the MG-682 seed-sensitivity finding (2026-12-06)

- Finding: specs/682-mg-682-located-repair-and-resample-strategies-for-the-l/plan.md, Assumptions, on origin/main. Among the 24 R6-004 songs only main-13 and main-15 have a pitch extreme that changes with the seed. On both cases a located repair with seed s gives the same region as a fresh compile with seed s.
- Effect on E29: E29 uses the same 24 briefs. Its power figure (n = 24, power 0.81 at d 0.55) assumes 24 untied pairs. The exact Wilcoxon drops ties, and with k non-zero pairs the smallest one-sided p is 0.5^k, so it cannot fall below 0.05 unless k >= 5. Ablation R and the McNemar repair-vs-resample secondary are ties by construction wherever the regions are the same.
- Disposition: pre-run note added to docs/lab/paper/v2/deviation-log.md. It requires a census of k before E29 runs, reports the primary as "not testable" rather than null when k < 5, labels ties as by_construction, and reports McNemar descriptively when there are fewer than 5 discordant pairs. The frozen entry is unchanged.
- MG-734 (the formatter refuses IN keyword-theme overrides) and MG-735 (a diagnostic points at the start of its statement) were noted. Neither changes a frozen E-entry, and no note is needed.
- Open for engineering: E29's analysis (the R6-097 runner) has to compute and publish k and the by_construction counts. It is checked when E29 is implemented.

## MG-875 check of the MG-728 deferrals (2026-12-06, origin/main after 968a5928)

- The `..` scan (routed here from the MG-728 post-move recheck) is implemented in scripts/experiments/theory_reference/test_theory_reference.py:644-645 (ESCAPE) and :693. The `frozen` self-test plants `<own folder>/../corpus.py` and expects the report (:723-726). A re-run of the regex alone catches the planted case, deeper escapes (`a/../../`), a trailing `..` and quoted paths. Verified.
- Minor gaps, not blockers:
  - (g1) A backslash form (`...\theory_reference\..\corpus.py`) and a bare relative `../corpus.py` are not reported.
  - (g2) A path inside the folder such as `a/../b.py` is refused as an escape. This is conservative and harmless.
  - Neither gap is exploitable today: theory_reference.py imports only argparse/json/math/sys and opens only `args.notes` (:758). It has no `__file__`, `.parent` or path building, so the runtime behaviour verified at the MG-728 recheck holds.
  - Fix g1 at the next reference version; it needs no new MG id.
- The MG-728 dispositions table deferred 0 of 25 rows to MG-875 (specs/875-*/mg728-dispositions-check.md), which matches MG-728's closing paragraph. The other MG-875 scope (v2 definitions, fixture notes) belongs to MG-874's follow-up and is not a red-team deferral.
- Red-team need: MG-745 (semantic merge check, R6-029/030) feeds no E-entry, so it needs no red team. MG-757 (`studio theory export-notes`) is the bridge E51 and E17 use to feed the reference checker. It got a blind red team on 2026-12-06 (out/mg757-redteam). The MG-756 blind red team ran the same day (out/mg756-redteam).

## MG-756 and MG-757 blind red teams (2026-12-06)

| Feature | Blockers | Majors | Minors | Report |
|---|---|---|---|---|
| MG-756 (seam metrics) | 4 | 8 | 7 | out/mg756-redteam/findings.md |
| MG-757 (studio theory CLI) | 3 | 3 | 6 | out/mg757-redteam/findings.md |

The research lead spot-checked the following findings in the code. All of them hold.
- MG-756 B3: metric_seam.cpp:180 counts PC and DC as cadences; E17 counts only authentic and half cadences.
- MG-756 B4: the freeze hashes only seam-metrics.md.
- MG-757 B1: the export uses track order; the product orders voices by median pitch.
- MG-757 B2: every exported range is [0,127], and romans are empty for chords written as symbols.

Both features are held from gate BB until engineering's dispositions are verified.

Shared E17 risk. Both teams found that the R6-004 songs are `diagnostic_unquantised` because note ends fall off the grid, not because of humanising. The humanize-off remedy in the E17 rows of the deviation log may therefore not bring any song into scope. E17 needs an onset-only scope rule or pre/1 snapping; see MG-756 B2. Research writes the pre-run note once engineering has chosen a rule.

Status: open, waiting for dispositions.

### MG-756: rulings on engineering's E17/E29 proposals (2026-12-06)

- B1: accepted, with safeguards. An undefined boundary counts 0, n stays 24 and nothing is excluded. Added: a check that definability does not move with the arm, a defined-only secondary, and worst-case and best-case bounds. If definability moves with the arm, "supported" also requires the defined-only secondary to agree. Counting undefined as 0 biases toward the null only when definability is balanced between arms. When it is not balanced, the effect is confounded, which is why the check is added.
- B2: onset-only scope with pre/1 snapping. This is the lead's decision. E17 records it.
- B3: accepted. PAC, IAC and HC come from the per-boundary subtype; the registry value is never used.
- M3: accepted. Corrected: the guard line is in E29, not E26. Ids the arms read are dropped from the guard report, and a disjointness CTest is required.
- M6: accepted. Pitch jump is raw semitones, density step is signed, and the secondaries are two-sided. Closing metrics are by_construction for MG-760.
- All of these are recorded in the pre-run notes of docs/lab/paper/v2/deviation-log.md. The MG-756 code fixes (B4, M1, M4, M5, M7, M8, m1-m7) are still open until the dispositions are verified. M4 is in neither the lead's fix list nor the forwarded list. It needs either the unhumanised realisation, asserted in the manifest, or an onset tolerance with note ids.

### MG-756 dispositions verified (2026-12-06, fix/mg-756-757-redteam at 2e8eb1825, read only, nothing built)

Verdict: no blocker or major is left open. MG-756 may be recorded after its gate, subject to condition C1 below.

| id | disposition | verification |
|---|---|---|
| B3 | fixed | metric_seam.cpp:123 `seamCadenceCounts` returns 1 only for PAC, IAC and HC; :213 uses it. |
| B4 | fixed | `seam-metrics.frozen.json` deviation 1 maps 9 code files: the seam code, the melody line, isPitched, the MG-753 checker and the MG-736 key estimator. I recomputed all 9 sha256 values (CR removed) from the branch and every one matches. The contract hashes to 0b3d19f9, which equals `new`. A planted change is a self-test (governance cmake, 37 self-test/plant lines). |
| M1 | fixed | 16 patterns over generators, mgl and cli. Each pattern has a self-test. |
| M2 | fixed | Closing metrics are labelled by_construction for MG-760 in the contract. The key estimator is recorded, not forbidden, which is one of the two options in the ruling. |
| M4 | fixed for MG-756; the runner part is deferred to MG-785 | The report carries `scored_notes` (identity hash and note-list hash). The manifest assertion is MG-785's job (E17 pre-run note abb8da63). |
| M5 | fixed | Four-boundary oracle table. Mutants always-1, always-0, first-boundary-only and undefined-as-0 must each fail (seam_metrics_check.cpp:228-244, :421-425). |
| M7 | fixed | Fails on a missing, NOTFOUND, unparsable or non-UTC time. Git cross-check (cmake :76). |
| M8 | fixed | Chain verified (old = previous new), e17_reference must exist under docs/lab/, and entries recorded after an engine started need `approved_by` owner (cmake :110-139). |
| B1, M6 | deferred to MG-785 (in the ledger) | They follow the research rulings. Checked when MG-785 is implemented. |
| M3 | deferred to MG-787 and MG-758 (both in the ledger) | Guard drop in MG-787. Disjointness CTest in MG-758. |
| B2 | deferred to MG-885 | MG-885 exists only on the amendment branch feat/mg-701-amend1206 ("MG-753 quantisation guard checks onsets only"). It is not yet in main's ledger. |
| m1, m2, m6 | fixed | `cadence_theory` v1, `cadence_checker_error`, no target bands. |
| m3, m4, m5, m7 | rejected as stated limits | Accepted. m7 (one global notes_only key) also affects E17's cadence classification. It applies equally to both arms, but every C17 sentence that cites E17 must name it as a limit. |

Conditions:
- C1: MG-885 must reach main's ledger, through the amendment merge, before or in the same batch as MG-756's record. Until then the B2 deferral has no ledger id on main.
- C2: MG-885 edits `checkers_harmony.cpp`, which is in the frozen code map. It therefore needs seam deviation 2. If MG-760 or MG-766 has started by then, that entry needs owner approval (M8 rule). Land MG-885 before those engines start, or get the owner's approval.
- C3: `metric_interval.cpp` and `metric_pitch.cpp` are hashed as whole files, so an unrelated metric edit in them also trips the freeze. This is conservative and acceptable. Each such edit needs a deviation entry.
- Not verified here: test execution. The gate is the backstop.
- C4 (added 2026-12-06 after engineering said MG-760 had started): MG-760 started at 06:25:12Z. Its `specs/760-*/started.json` was added in fe8005cbc at 06:26Z, and the implementation followed in ab927487a. Seam deviation 1 was recorded at 08:17:00Z, which is after that start. Its `approved_by` text, "recorded before MG-760 and MG-766 started; owner approval not required", is therefore wrong. Under the M8 rule, deviation 1 needs `approved_by` owner. The fix branch at 2e8eb1825 does not contain MG-760's started.json, so its governance test passed. With both on main, `governance.r6_seam_contract_frozen` fails as it should. Requirements before MG-756 is recorded: (a) the owner approves deviation 1, and the entry's text is corrected to state that it was recorded after MG-760 started; (b) engineering states, with evidence, that no deviation 1 change was chosen by looking at MG-760 output, such as a seam report of MG-760 songs in the fix work; (c) research adds an E17 pre-run note recording that the contract changed after an engine started, together with the list of changes. Every change narrows or hardens the measure (only PAC, IAC and HC count; code freeze; by_construction labels; scored_notes; no bands), so none can favour the boundary-aware arm. The earlier verdict "no open B/M" still holds for content. The record now waits on (a) and (b).
- C4 verified (2026-12-06), part (b) satisfied. Only the owner's approval is still outstanding.
  - (a) In 0aba46a2d, deviation 1's `approved_by` says approval is "pending ... after MG-760 started ... none claimed here". A new self-test (49 cases) runs the real record against MG-760's start, 06:25:12Z, and requires it to fail without an owner approval. Once the owner approves, that self-test has to be updated in the same change.
  - (b) I checked the claim against the agents' tool logs: engineering session 36cdff1d, its subagent transcripts and every tool call from 05:00 to 09:30Z.
    - Slot-2 fix agent (a48221657, from 08:02Z), which wrote deviation 1 at 08:07-08:17Z: every seam computation ran on fixtures, the R6-004 songs or the legacy goldens, built from slot-2. The agent's only contact with MG-760 was at 08:50Z, after deviation 1, to look up the start time (`git branch --contains fe8005cbc`).
    - Slot-4 MG-760 agent (afeebf7b, 06:07-08:51Z): it read the seam contract, data model and header (06:24-06:31Z) and the seam test source (06:47Z). It never ran `analyze`, a seam report, `evaluate_metrics` or a registry report on boundary-aware output. Its tests (tests/r6/boundary_melody/*) name the seam API only in order to forbid it. Its full ctest ran `core.r6_seam_metrics`, which compiles in default engine mode and reports only pass/fail.
    - Engineering lead (36cdff1d): no seam or analyze command touches slot-4 or boundary-aware output.
  - Conclusion: no deviation-1 choice can have been informed by MG-760 output. The MG-760 author did know the frozen v1 definitions, which the design allows. Deviation 1 narrows the cadence classes, so it cannot favour MG-760. The closing metrics are by_construction for that arm.
  - Process note for the lead: at 08:50:54Z the slot-2 agent ran a bare `git stash -q` in a worktree. The stash stack is shared, so a tagged stash or a WIP commit should be used instead.
  - Remaining before MG-756 is recorded: the owner approves deviation 1 (with deviation 2 / MG-885), condition C1 (amendment in the same batch), and the gate. Research adds the E17 pre-run note on the post-start change once the owner approves.

## MG-757 dispositions verified (2026-12-06, fix/mg-756-757-redteam head 5403c63e1)

Source: `specs/757-mg-757-studio-theory-cli/redteam-dispositions.md` on that branch. Research read the handler
(`src/cli/studio_theory.cpp` at 5403c63e1), the studio input path (`src/cli/studio_core.cpp:651-715`) and the tests
(`tests/r6/theory/cli/theory_check_cli.cmake`, `theory_export_cli.cmake`). It did not rebuild or rerun the tests: the
slot's full Release run and the batch gate are the evidence for test results.

| id | disposition | verified |
|---|---|---|
| B1 | fixed | Export builds voices from `voicedPassageFromComposition` and writes `voice_order` "median_pitch" (`studio_theory.cpp:363-399,502`). The test compares names, order and ranges with the adapter on all 24 songs, requires at least one song whose pitch order differs from track order (`theory_export_cli.cmake:222-230,302`), and has two mutants: reversed order and range [0,127] (`:203-219`). |
| B2 | fixed | Instrument ranges (`:388-395`), recomputed romans and sevenths, with `roman_unknown:<n>` when blank (`:411-443`). One key, or a `key_change` refusal; dorian/mixolydian give `key_mode_not_major_minor` and a null key (`:400-410`). Phrase ends are the chord-map checker's, filtered to chord onsets, with the remainder counted (`:445-456`). Refusals are `meter_not_4_4`, `ppq_not_480`, `voice_not_monophonic:<v>` and `zero_length_note:<v>`, and each also appears in `not_carried`. The product's off-grid scope appears as `product_out_of_scope:<cause>` (`:458-472`). The test asserts every `refused_because` reason is in `not_carried` (`theory_export_cli.cmake:241-257`). |
| B3 | fixed | `theory check --notes FILE` goes through `voicedPassageFromNotes` (`studio_theory.cpp:219-225`). The test gives the 12 dev range positives exactly their finding (tick, subtype, voice) and the 12 hard negatives none, against the constructed truth and not the oracle (`theory_check_cli.cmake:262-299`). |
| M1 | fixed | `songNotesSha256` covers every track's notes, so it does not depend on either side's voice-track choice (`studio_theory.cpp:86-97`); both commands emit it. Research checked the claim that the MGL compiler never humanises: `src/mgl` includes only `generators/math.h` and `engine_limits.h`, and no humanise or groove code is reachable from it. The compile seed is `seed.value_or(1)` (`studio_core.cpp:704`), the same value `realisation.seed` reports. Tested: same hash from check and export, and `--seed 2` gives a different hash (`theory_check_cli.cmake:234-247`); SMF with `--humanize off` exits 7. |
| M2 | fixed | `family_outcomes`, `rule_outcomes` and an overall precedence of findings > refused > classified > clean > not_applicable (`studio_theory.cpp:144-168,231-309`). Cadence results are `classified`. |
| M3 | fixed | Five outcome mutants and a baseline (`theory_check_cli.cmake:182-200`). The subset test runs on a song whose voice family evaluates. The `--notes` route is scored against constructed truth. Goldens are compared byte for byte. |
| m1, m2, m4, m5 | fixed | `not_carried` lists the items. `bars` comes from the time map. Matching is on tick only. `checker_version` is recorded. |
| m3 | fixed in part, rest rejected with reason | Accepted. Overlapping chords are dropped and named, and zero-length notes cause a refusal. Duplicate names remain visible in the list, and the reference refusing them is its documented behaviour. |
| m6 | deferred: MG-885, MG-785 | Accepted. These are real ids, and the export reports `product_out_of_scope:<cause>` so the E17 runner can count it. |

Result: no blocker or major is open, so MG-757 can be recorded after its batch gate. The checklists have 0 unchecked
items.

Notes, none blocking:
- n1: `realisationOf` recognises an MGL plan only by the `.mgl` extension. An MGL plan given as `.json` is labelled
  `recorded`, so `--humanize off` is refused for it. The error is conservative, because it never claims an unhumanised
  realisation falsely. E17 and E51 use `.mgl`.
- n2: the B1 voice oracle calls the same adapter as the export, so it proves parity and not correctness. The
  reordered-count requirement and the mutants make it non-vacuous, which is what B1's acceptance test asked for.
- n3: a passage with more than one key is refused (`key_change`) rather than exported per tick. B2's fix allowed this
  option.
- For E51 the export contract is now in place: the analysis counts refused, not-applicable and `product_out_of_scope`
  cases per song and rule and keeps them out of kappa. That stays research's report, as in the B2 row.

## MG-882 amendment A1 recheck (2026-12-06, feat/mg-882-809-theory-fixes-exp head d8116089a)

Research wrote its own small checker from the definitions text (v1 TD 2, 6, 9 and 10; v2 V5-V8) and ran it on the 21
relabelled passages. It is a scratch script in the session scratchpad, not the reference and not product code. The v2
definitions sha256 is 202eeebd..., unchanged.

1. **A1.1 reading of V6: agreed.** V6's rule ("at least two inverted onsets or the pair stays inverted for at least
   one beat") decides version 2. The last sentence contradicts that rule for a single quarter (persistence 480 = one
   beat), so it can only be a statement about the frozen version 1 label. Read that way, no sentence of V6 is
   contradicted. The six crossing passages each give one `vl.voice_crossing` finding in my checker at the listed tick
   and voices, with the listed persistence (960, 480, 960, 960, 480, 480).
2. **A1.2 relabels: 19 of 21 confirmed exactly** (rule, voice and tick):
   - all 6 crossing passages;
   - the 12 leading-tone passages other than 0180 and 0183;
   - the `vl.unresolved_seventh` finding on `-k04min-0189` (A 2880).
3. **The open question, TD 9 step 4 on `hn.seventh_held_chord_tone-chorale-k00maj-0180` and `-k01min-0183`: research
   reads the inner-voice exception as applying, so neither passage should have a finding.**
   - In 0180 the tenor plays B3 at 3840 and G3 at 4800 inside the merged V7 span. TD 2 merges consecutive spans with
     the same roman and pitch classes, so G7 and G7/D form one span, [3840, 5760). The tenor then plays G3 again at
     tc = 5760, over I. 0183 is the same pattern in the alto (B#3 to G#3, with G#3 played again at tc).
   - V8 item 3 keeps step 4 "unchanged", and step 4 tests r. V8 replaces step 3's resolution test but defines no new r.
     The only reading that keeps step 4 working is that r keeps its step-3 meaning: the voice's first note with onset
     in [tc, tc + 480] whose pitch differs from n.pitch.
   - The reference and the labels already rely on that meaning. Every ordinary inner-voice 7-to-5 case in these 21
     passages carries no label finding (for example the C2 and C3 lines of the pop passages, and A and T in
     `-k01min-0087`), which needs step 4 with that r.
   - With n = the B3 (B#3) chosen by V8 item 2, r is the G3 (G#3) played at tc. r.pitch = n.pitch - 4, the voice is
     inner, and the new span is I (i), so step 4 applies and there is no finding.
   - Musically this is the frustrated leading tone reached a chord early. The exception's sources (OMT, Hutchinson
     27.3) describe degree 5 sounding in an inner voice over I, which holds here.
   - Not covered by this reading: if the voice held degree 5 over tc without playing it again, r would not exist in the
     window and step 4 would not apply. Research takes no position on that case. It is a version 3 question.

Result: A1.1 agreed; 19 of 21 labels agreed; 2 labels (0180 and 0183) disagreed under this reading of step 4. As A1.3
states, those two labels and the reference change together in a later feature, amendment A2. That change needs a real
MG id and a new protocol entry (protocol section 9, FR-011), with this step-4 sentence quoted as the deciding text.
MG-882 can pass with A1.3 recording this result (engineering 2026-12-06: recorded at the next batch gate; A2 is MG-887,
entering the plan at the next amendment window). Both passages are in the dev split, so no E51 test-split number
depends on them.

## MG-756 owner approval of seam deviation 1 checked (2026-12-06, main 08c1dddc6)

- The `approved_by` value on deviation 1 in `seam-metrics.frozen.json` starts with "owner, 2026-12-06". It quotes the
  owner's words ("approve both deviations") and records that the owner confirmed directly in the engineering session.
  It keeps the 08:17Z / 06:25:12Z timing and cites research C4. No "pending" text remains.
- Self-test (`tests/r6/seams/seam_contract_frozen.cmake:392-403`):
  - The real record must now pass against MG-760's start.
  - A copy whose approval is replaced by "lead, approval pending" must still fail.
  - A guard fails if the replacement did not change the text, so the negative case cannot pass vacuously.
  - The macro (`:353-359`) fails when its condition is true. Research read each of the three conditions against it, and
    each is the right way round.
  - The M8 rule ("owner" prefix for entries after an engine start) is not edited in this commit. 51 cases; the CTest
    pass regex was updated from 49.
- Still open: the MG-885 deviation 2 entry, chained from 0b3d19f9... with its own owner `approved_by`. It comes with
  MG-885's checker change, and research checks it when the PM sends that sha. MG-756 records after a batch gate on a
  commit that contains 08c1dddc6, together with C1.

## MG-885 seam deviation 2 checked (2026-12-06, feat/mg-885-785-seam-chain 0a2282989)

(a) **Chain and approval.** Deviation 2 has old 0b3d19f9..., which equals deviation 1's new, and new e4eceb15...,
which equals the sha256 of the branch's `seam-metrics.md`. Its `approved_by` starts with "owner, 2026-12-06" and names
MG-885. All nine code-map hashes match the branch files, and the deviation-1 entry is unchanged.

(b) **M8 rule.** Unweakened. The branch's commits only add to `seam_contract_frozen.cmake`:
- an exact count of two deviations;
- a negative case: deviation 2 with its owner approval replaced must fail against MG-760's start.

No existing rule line changed, and there are 53 cases. The count check will fail on any future deviation 3, which is a
deliberate pin: that change would have to update the test.

(c) **Census on this build.** Research ran it itself. Binary: `slot-8/build/windows-msvc-ninja/Release/midigenesis.exe`,
built 08:10 EST, after the last code commit c5cf39d91 at 07:52 EST. Method: `mgl compile --seed 20261203`, then
`analyze --all`, for each of the 24 R6-004 songs.

| Item | Result |
|---|---|
| Quantisation guard | `v2_onset_pre1` on 24 of 24 songs |
| `diagnostic_unquantised` | 0 of 24 (was 24 of 24 under v1) |
| Boundaries with a defined `seam.cadence_at_boundary` | 25 of 93, in 10 songs (the same as the MG-756 red-team census) |
| Undefined reasons | unknown_phrase_end 32, unlabelled_span 26, unknown_chord 10 (unchanged) |
| Subtypes | none 14, HC 10, PC 1, PAC/IAC 0 (unchanged) |
| Song scope | `diagnostic_polyphonic` 14, `monophonic_tracks` 10 |

The guard changed scope only, never a value, which is what an onset-only guard should do.

**New: 14 songs are `diagnostic_polyphonic`.** Before this change the polyphonic flag was hidden, because the
unquantised flag takes precedence in the `scope` field. It was already present in `scope_flags`. Research's SMF scan
names the cause: real chord parts whose notes overlap by at least 120 ticks.
- KEYS: 01, 02, 19, 21
- GUITAR: 04, 05, 06
- PIANO: 07, 09
- PAD: 13, 14, 15
- CHORDS: 17, 18

The binding consumer rule (MG-753 FR-023, seam-metrics.md) keeps those boundaries out of primaries until a declared
voice-separation step lands (MG-753 spec: MG-874 item 2; the definitions give `sep/1`, theory v2 V7).

These songs carry 21 of the 25 defined cadence boundaries. Only 4 defined boundaries, in songs 22 and 24, lie in the
10 monophonic songs. The E17 consequence is in the deviation log (E17 row, 2026-12-06, "polyphonic scope").

**Goldens.** The regenerated `legacy_analyze_all_*` files change only the scope text (unquantised to polyphonic) and
add the `cadence_quantisation_guard` field. No metric value changes. Correct.

Result: (a) and (b) pass, and (c) is computed. MG-885 itself can be recorded. The polyphonic scope is an E17 input
problem, not an MG-885 defect, and is handed to engineering.
- Follow-up (2026-12-06, engineering lead): voice separation in the realised-notes cadence checker is MG-890, queued for
  the amendment window. MG-877 V7 covers only the located voice-leading checkers. MG-890 is a seam-measure change, so
  it needs seam deviation 3 with owner approval before implementation starts. Its acceptance test is research's,
  word for word. Research adds one condition, the same as C4 for deviation 1: the sep/1 rule and its parameters are
  fixed from the theory v2 V7 text and the R6-004 plans only. Nobody runs the seam metrics on MG-760 or MG-766 output
  before deviation 3 is recorded, and research checks this in the tool logs. MG-785's run of record waits for MG-890,
  or uses the 10-song fallback in the E17 row.

## MG-891 (studio CLI route to the E17 measures): seam deviation needed? (2026-12-06, PM request)

Answer: **no seam deviation and no owner approval**, provided the conditions below hold.

- **Contract.** The guard section of the contract (`seam-metrics.md`, "Freeze and held-out guard") says that CLI
  sources use the seam functions "only in the listed analysis commands, with the listed counts". The list itself is
  `_cli_allow` in `tests/r6/seams/seam_contract_frozen.cmake:51-55`. It is not part of the hashed contract text or of
  the code map (`_code_files`: the measure's nine files). A new `_cli_allow` line therefore changes neither
  `seam-metrics.md`'s sha256 nor a code hash, and the contract's own rule asks for no deviation.
- **What the guard protects.** It keeps the seam functions out of engines, the compiler and CLI generation commands. A
  `studio analyze` that compiles an `.mgl` in a given engine mode and then analyses the finished song keeps the engine
  blind, because the engine path never sees a seam value.

Conditions (research reviews the actual line on the MG-891 branch):
1. The new line names one file, one pattern and an exact count, with a reason naming MG-891 and "analysis only". It
   sits in an analysis command's source, never in `src/cli/mgl_cli.cpp` or any generation or compile path. The
   `--engine-mode` value is passed to the realisation and never to the analysis code.
2. `studio snapshot --out` gains no seam pattern. If it needs one, that is a second line and research reviews it
   separately.
3. A planted self-test shows that one use more than the listed count still fails, as the existing M1 cases do.
4. The structured `seams` block is the unchanged `seamReportToJson` output. Acceptance: for each of the 24 R6-004 songs
   in default mode, the block equals the seam report from `midigenesis analyze --all` byte for byte.
5. **No peek (MG-890 condition).** Until seam deviation 3 is recorded, MG-891's tests and dry runs use
   `--engine-mode boundary-aware` only on hand-built fixtures or planted songs, never on the R6-004 songs or the E17
   transition variants. Its default-mode checks may use the R6-004 songs. Research includes MG-891's slot in the
   tool-log check that comes before deviation 3.

## Seam deviation 3 (MG-890) no-peek audit (2026-12-06, PM request)

Result: **pass**. Nobody has run the seam metrics on MG-760 or MG-766 output, and no realisation of the R6-004 songs or
the E17 transition variants in boundary-aware mode was analysed. The cut-off is about 17:50Z; later work is covered
by the conditions at the end.

**What was read.** Every tool call from 06:25Z (MG-760 start) to the cut-off:
- 50 local Claude transcripts with 10,554 shell calls: the lead, the PM, research, and every subagent.
- For each call: the command, plus the result text on the four agents named below.
- The test sources on the slot branches.
- The scanner is research's own and is kept outside the repository.

**Agents and slots.**
- slot-8, a6def14b9e53899f4 (feat/mg-885-785-seam-chain: MG-885, MG-760 merge, MG-766, MG-785 runner):
  - Boundary-aware realisation of the R6-004 songs occurs only inside `core.r6_boundary_melody` and
    `core.r6_boundary_transitions`.
  - Both tests compare bytes only: default identity, determinism, unchanged non-lead tracks, and equality with the
    MG-760 rule output.
  - Neither test includes an analysis, seam, theory or key-estimate header. `governance.r6_boundary_engine_heldout` and
    `governance.r6_boundary_transition_heldout` enforce this.
  - The closing checks run on planted songs with the step's own rule.
  - `research.r6_e17` runs on a simulated studio CLI with planted envelopes, and no product binary runs.
  - The remaining matches were spec, plan, contract and freeze-record text edits.
- slot-7, a98b358d6794aa5a4 (feat/mg-775-891-exp-analyze-route):
  - MG-891 has not started (it waits for Part A).
  - The only real-binary run on an R6-004 song was a default-mode `import` plus `studio snapshot` of main-01 for MG-775.
  - The branch diff contains no `--engine-mode` or boundary-aware line.
- slot-4, aec8540d531ef2f80 (feat/mg-894-895-energy-composite):
  - MG-894 and MG-895 have not started (70 tool calls, no hit).
  - The R6-004 references in the branch diff come from the merged previous slot-4 branch (E44 and E50 pre-builds,
    default mode).
  - The ENERGY condition (tests on non-R6-004 fixtures) is checked at its merge.
- MG-890 spec agent a67efb4003f6c5086 (spec/mg-890-sep1): 17 tool calls, no run of any binary.
- Earlier agents on the MG-760/MG-766 path were also scanned and none produced a hit: afeebf7b351c8f67b,
  a48221657610c2e3d, a0450c42a03ca1a7a, a858d58467c683865, a00180fb1c822bfd9 and a91fc0787e1fd2175.
- Research itself has run no boundary-mode realisation. The MG-885 census used default-mode output.

**Conditions until deviation 3 is recorded, and for MG-890 implement:**
1. The sep/1 rule and its parameters come from the theory v2 V7 text and the R6-004 plans only.
2. No seam, cadence or key-estimate measure runs on boundary-aware output of the R6-004 songs or the E17 variants.
3. MG-891 condition 5 still applies.
4. The deviation 3 entry cites this audit (research/paper commit) and its cut-off.
5. If deviation 3 is recorded more than a day later, research repeats the scan for the interval in between.

## MG-891 allow-list review (dfd0f18d0, slot-7 branch feat/mg-775-891-exp-analyze-route, 2026-12-06)

Ruling: **accepted with one fix**, which must land before merge.

- **Condition 1: two entries instead of one line. Accepted.**
  - The guard counts per pattern, so one file needs one entry per pattern. The existing FR-007 allowance for
    `src/cli/main.cpp` is written the same way (`seam_metrics\.h|1`, `seamReport|2`).
  - Condition 1 is reworded: one file, an exact count per pattern, and a reason that names MG-891 and "analysis only".
  - `src/cli/studio_analyze_seams.cpp` matches this. `seamReport` counts 2 (`seamReportToJson` and `seamReport`) and the
    header counts 1.
  - `analyzeSeamsBlock(score)` takes only the realised song. No engine mode can reach it.
- **Conditions 2 and 3: met.** A seam header planted in `studio_commands.cpp` (snapshot) is refused, and a planted
  extra `seamReport` in the new file is refused. There are 56 self-test cases.
- **Fix required: the wrapper is not guarded.**
  - `analyzeSeamsBlock` matches none of the `_cli_patterns` (`seamReport` is case-sensitive and does not match "Seams";
    `"seam"` does not match `"seams"`).
  - Any CLI source could therefore declare and call it, snapshot or a generation command included, and the guard would
    not notice. That would defeat the guard's purpose.
  - Fix: add `analyzeSeamsBlock` to `_cli_patterns`. Allow it in `src/cli/studio_analyze_seams.cpp` (count 1, the
    definition) and in `src/cli/studio_album_export.cpp`, home of `cmdAnalyze` (count 2: declaration and the one call
    under `--all`), each with the MG-891 analysis-only reason.
  - Add a planted self-test: a call to `analyzeSeamsBlock` from `studio_commands.cpp` is refused.
  - The function must not be declared in a shared header.
- **Still to check:**
  - The `--engine-mode` wiring goes to the realisation only, never to `analyzeSeamsBlock`.
  - Condition 4: the 24-song byte equality with `midigenesis analyze --all` in default mode.
  - Condition 5 (no peek) holds for this commit: it adds no boundary-mode run.

## Seam deviation 3 entry checked (f52a6ab0e, slot-8 branch feat/mg-877-890-checkers-v2, 2026-12-06)

Result: **pass on all four points**. Two items remain for the merge.

1. **Chain and hash.** The entry's `old` is e4eceb15, the deviation 2 head. Its `new` is
   d170f6b5a782211b29b4d28aceef00be2bce72e70f28773f223157a50490eea4, which equals the sha256 of `seam-metrics.md` at
   f52a6ab0e. The contract edit only adds the `sep/1` wording (cadence row, theory paragraph, report field
   `cadence_voice_separation`, scope sentence). The rules, values and other metrics are unchanged.
2. **approved_by** starts with "owner" and quotes "Approve deviation 3" (2026-12-06T19:14Z). It cites the research
   audit f78d630db and the 17:50Z cut-off. The entry was recorded at 19:21:05Z, within a day of the audit, so no rescan
   is needed. A planted self-test refuses the entry without owner approval when checked against MG-760's start.
3. **No MG-890 code before the entry.**
   - The first MG-890 code commit, 8b6e62cc9 (19:26Z), follows the entry.
   - Earlier commits on the branch are MG-877's. MG-877 added `sep/1` and `pre/1` helpers to the located checkers in
     `src/theory/preprocess_v2.cpp` and `checkers_voice.cpp`, files outside the seam code map.
   - MG-890 does not call those helpers. `sep1Lines` is its own code in `src/theory/checkers_harmony.cpp`, which is in
     the code map.
   - Research scanned the gap between the audit cut-off and the entry (17:50Z to 19:22Z): 13 transcripts, 712 shell
     calls, no boundary-mode run, and no seam or cadence measure on the R6-004 songs.
4. **V7 traceability.** V7 says: at each onset, the sounding notes are ranked by pitch, highest first, and rank k is
   line k. `sep1Lines` assigns each note to the line given by its rank among the notes sounding at its own onset. Equal
   pitches are ordered by note order, which the MG-877 spec fixes because V7 does not say. There are no numeric
   parameters, so nothing could have been tuned.

**For the merge:**
- Deviation 3 carries no code map. It must get one with the post-implement hashes of the nine files before MG-890
  merges, otherwise the guard compares the changed `checkers_harmony.*` against deviation 2's map.
- Research reruns its census at merge, against the acceptance:
  - the 14 polyphonic songs are in scope;
  - the 10 monophonic songs keep every seam and cadence value byte for byte;
  - the development fixtures are byte-identical;
  - the census reports the new count of defined cadence boundaries for E17.
- Side note for the E17 runner (slot-7): `realisationJson` states that the MGL compiler never humanises and applies
  no groove. That supports reporting the note-identity check as holding by construction.
- The same function defaults the seed to 1 when `--seed` is absent, so the runner must always pass `--seed`.

## MG-891 merge check (head e133aefe7, branch feat/mg-775-891-exp-analyze-route, 2026-12-06)

Result: **conditions 1-5 met; research has no objection to the merge.** The final full suite is engineering's.

- **Guard fix (bf69dae0b), which closes the blocker from 548a2e922.** `analyzeSeamsBlock` is now a CLI seam pattern.
  It is allowed only in `src/cli/studio_analyze_seams.cpp` (x1, definition) and `src/cli/studio_album_export.cpp`
  (x2, declaration and the one `--all` call). No header declares it. Planted self-tests refuse a call from
  `studio_commands.cpp` and a second call in the analyze source. There are 58 cases.
- **Engine-mode wiring.** `--engine-mode` is parsed in `studio_core.cpp` and passed to `readLegacy(..., engineMode)`
  and to the realisation options. `analyzeSeamsBlock(score)` takes only the realised song. A `.mid` input with
  `--engine-mode`, `--humanize` or `--groove` exits 2.
- **Condition 4** (`cli.r6_studio_analyze_seams_block`, `tests/r6/seams/studio_seams_block.cmake`). On all 24 R6-004
  songs, default mode, seed 1:
  - the studio `seams` block of the MIDI route is byte-equal to legacy `analyze --all` of the same file;
  - the `--mgl` plan route is byte-equal to legacy `analyze --all` of the `.mgproj` the same compile writes. A MIDI file
    drops the track roles the lead-based seam measures read, so the project route is the right reference.
  - Without `--all` there is no `seams` key.
- **Condition 5.**
  - `cli.r6_studio_analyze_engine_mode` uses boundary-aware mode only on one hand-built plan written by the script.
  - The 24-song test is default mode only.
  - Research's tool-log scans (f78d630db, and the 17:50-19:22Z gap scan in the deviation 3 check) found no
    boundary-aware run on the R6-004 songs or E17 variants. Deviation 3 was recorded at 19:21Z.
- **E17 runner** (`scripts/experiments/e17/analysis.py`).
  - Every call passes `--seed S`.
  - `realisation_ok` checks seed S, humanize off and groove 0 on the snapshot and scored calls, and seed S on the default
    call.
  - The run is refused as `notes_sha256_mismatch` when analyze's `scored_notes.notes_sha256` differs from the
    snapshot's `realisation.notes_sha256`.
  - The step 6 identity check is computed and reported as `holds by construction` only when the default call's
    realisation is itself unhumanised. Otherwise it is reported as `computed`, never skipped.
- **Note for the record (not a blocker).** The reference is the in-memory notes, not the SMF bytes, because the SMF
  writer may shorten same-pitch overlaps (paper-code-mismatches item 25). The `.mid` files kept for E17 songs can
  therefore differ from the scored notes at same-pitch overlaps. The E17 result should say so, with a count.

## Steering 2026-12-06 (60c2814eb): amendment rulings and pre-freeze checks (research lead, 2026-12-06 ~19:00 EST)

Owner quote as relayed by the PM: "Approve all 12 recommended MidiGenesis steering decisions: 1C, 2B, 3B, 4B, 5B, 6B,
7B, 8C, 9B, 10B, 11B, 12B." Both the PM and the engineering lead were sent the acknowledgement. The engineering lead
acknowledged it, and gates keep running.

### Amendment queue rulings (items in docs/lab/engineering/rounds/round6/amendment-queue.md, 2d75c3387)
- **(a) realisation minor mode: advisory, defer past the freeze.** It changes the system under test, not a registered
  measurement. The P001 mode miss is already pre-registered in E57 as a realisation miss, and fixing it on E57
  material would tune to evaluation data. It is reported as a limitation.
- **(b) key estimate: must not land before the freeze.** It changes a registered instrument: the MG-736 notes-only
  estimate read by E52/E57, and `key_estimate.cpp` is in the seam code map. It is also motivated by an observed
  outcome. It is a limitation now and a candidate for a preregistered Round 7 item.
- **(f) MG-887 A2 product side.** This is allowed before the freeze only inside the authorised MG-887 path: built from
  the TD 9 step 4 / A2 text and checked on the dev split only. Otherwise E51 reports the two known dev defects
  (MG-877 FR-018) as a limitation. Engineering's classification (2d75c3387) matches.
- **(c) E44 engine factor, (e) studio album links: no objection to deferral.**
  - E44 claims no engine factor.
  - E31's primary stays not_estimable because arms B and C are identical by construction.

### Verified on origin/main 2d75c3387 (read-only; no run, no holdout)
- **Frozen registry.** `freeze.py --check` passes on an archive of origin/main: "frozen: OK".
  - The 42 entry hashes match the Index and frozen.json.
  - The claim-table rules hash matches.
  - `multiplicity_registry.json` has 17 confirmatory primaries: E02 E03 E04 E05 E06 E08 E10 E17 E29 E31 E32 E43 E47
    E50 E52 E59 E63.
- **E59 headline list: closed** (edec00ca4, `scripts/experiments/e59/analysis.py` HEADLINE).
  - The list is the composite plus 10 manuscript metrics:
    - harmony.chord_tone_ratio
    - melody.stepwise_ratio, melody.leap_recovery, melody.motif_recurrence, melody.interval_entropy,
      melody.phrase_development
    - rhythm.accent_alignment
    - interval.gap_fill
    - longform.energy_arc_fit
    - tension.curve_correlation
  - A metric unknown after the SMF import stays in the list as not_estimable, with its count.
  - The composite is read from the studio result, never computed by the runner. Without a studio composite the
    primary is not_estimable (D7). It depends on MG-895 parity, which is still open.
- **E64 format-loss rule: closed** (edec00ca4, `scripts/experiments/e64/analysis.py`).
  - `card_inputs` (`studio metrics card --all`, fields formula/scope/unknown_when) and the rule text are written to
    perturbations.json before the first `song_cells` call.
  - The perturbations sha256 is carried into the record.
  - Format loss counts only on the plan-text -> SMF crossing.
- **MG-887 labels and reference changed together: closed** (merge 3a001b5be of 980623271).
  - Reference version 3 is 6f82787cd (theory_reference.py). The relabel is 8d0e34895.
  - The fixture diff is exactly the two dev labels (`-k00maj-0180`, `-k01min-0183`) plus the fixtures-v2
    manifest. No test-split file changed.
  - The research recheck ea165f0f7 is cited as the deciding input.
- **Still open** (each blocks only its named run; none blocks the MG-769 gate):
  - MG-890 merge with its code map (44f1e6206 on the slot-8 branch), and the merge-time census (E17).
  - MG-894 (E03).
  - MG-895 (E59).
  - RP-031 dry run (pilot only).

## C13 / amendment (h): E39 raw-table mapping review (816099b9c, research lead, 2026-12-06 evening EST)

Contract: `docs/lab/engineering/rounds/round6/contracts/e39-raw-tables.md` on branch chore/c13-e39-raw-tables.
**Verdict: approved, with the disclosures below.** The pre-run row is 4e940a10c.

**Coverage.** 8 primaries are representable: E02 E10 E17 E29 E31 E43 E47 E50. 9 are not: E03 E04 E05 E06 E08 E52 E59 E63, and E32, which has no runner yet. The 9 are binomial, one-sample, two-sample or intersection-union primaries with no paired units. The schema is not widened for them.

**Lead decision 1: frozen zeros level `pratt`. Accepted.**
- E39's baseline identity and its label rest on the estimate, and the sources keep zeros in the Hodges-Lehmann estimate.
- MG-714 couples zeros for the estimate and the test, while the sources drop zeros in the test (E10's entry says so). The baseline specification's p can therefore differ from the frozen p.
- E39 reports the frozen p and estimate from `result.json` only, and per primary the number of zero differences.

**Lead decision 2: test level follows the estimator. Accepted.**
- Wilcoxon reproduces the Hodges-Lehmann estimate, and stays at that level under the sign fallback.
- E50: the frozen paired t on code means is not an E39 test level, so permutation of the mean is its stand-in. That reproduces the estimand (the mean of the code means). It is disclosed as a substitute level, and the label (sign share) depends only on the estimate.

**Lead decision 3: baseline identity at 1e-12 instead of "exactly". Accepted.**
- The only difference is floating-point order: arm means then a difference, versus per-seed differences.
- Where |frozen estimate| <= 1e-12, the sign is treated as zero and reported; no sign is assigned by rounding.

**Lead decisions 4-5. Accepted.**
- Registered population exclusions give no row: E17 voids and out-of-scope songs under the frozen seam scope rule (deviation-log rows 24 and 37), and E31 albums with a related-by-construction pair.
- Unobserved or failed units are kept as `technical_failure` rows. E10's complete-case drop is the runner's handling of unobserved cells, not a registered population rule, so its rows are correct. Under `exclusions = as_registered` they are excluded, which reproduces the source.
- Not-representable primaries carry `raw_tables: {"not_representable": reason}`. No deviations.md is touched.

**Holdout.** The C13 change on the branch touches only the contract, `scripts/experiments/*/analysis.py`, `run_experiment.py` and `stats.py`; no test or fixture references the holdout. E43's raw table is written only by the E43 run of record after MG-769 and the R6-235 unseal. It is never written from development material, and nothing in C13 reads `out/r6-holdout`.

**Grading consequence (frozen rule M-2, applied as written).** The 9 uncovered primaries count as `mixed`, which gives an indirect link. The paper must say this is the rule's default for a primary E39 cannot cover, not evidence of fragility. It names the 9 and why each is not representable, and it never calls them `mixed` in the robustness sense.

## MG-890 sep/1 census on the merge 1b5be5fbc (research lead, 2026-12-06 late evening EST)

**Method.** Read-only. The 24 R6-004 development plans (`main-01..24.mgl`, the same files as the c885 census) are compiled with `midigenesis mgl compile --seed 20261203` and analysed with `midigenesis analyze --all`, then compared with the earlier census (c885, built before MG-890). Outputs are in `out/research-tools/c890` (not committed). No registered entry was run, and no holdout was read.

**Binary provenance.**
- The slot-8 Ninja Release `midigenesis.exe` (19:05 local) was built from the feature tip e37f2d5f3. Between that tip and the merge 1b5be5fbc, only src/cli studio sources, src/mcp and the workspace legacy import changed (11 files; `git diff --stat e37f2d5f3 1b5be5fbc -- src include`). Nothing changed in src/analysis, src/generators, src/mgl or src/midi, the code that `mgl compile` and `analyze` use. So the binary is equivalent for this census.
- A parallel run with the gate's VS binary was discarded: the gate rebuilt that binary during the run (10 songs failed and the file disappeared).

**Results.**

| Check | Expected (slot-8 counts) | Observed |
|---|---|---|
| Songs polyphonic before separation | 14 | 14: 01, 02, 04, 05, 06, 07, 09, 13, 14, 15, 17, 18, 19, 21. Same set as the lead's list (KEYS 01/02/19/21, GUITAR 04/05/06, PIANO 07/09, PAD 13/14/15, CHORDS 17/18) |
| Polyphonic after sep/1 | 0 | 0; all 24 report `cadence_scope: monophonic_tracks` and `cadence_voice_separation: "sep/1"` |
| 10 monophonic songs | byte-identical apart from the sep/1 fields | Identical apart from one new field, `seams.cadence_voice_separation`. The lead reported two sep/1 fields; only one differs here, which is not material |
| 14 separated songs | scope changes only | `cadence_scope`, `cadence_scope_flags` and the new field change. Outside `seams`, only the scope wording in six `metrics/seam.*/explanation` strings changes. No metric value changes |
| Realised MIDI | unchanged (separation is analysis-only) | all 24 SMF byte-identical |
| Cadence at boundary | count reported | 93 boundaries, 25 defined, in 10 songs: identical per boundary before and after. Subtypes: none 14, HC 10, PC 1. Undefined: unknown_phrase_end 32, unlabelled_span 26, unknown_chord 10 |
| 31 dev passages byte-identical | yes (slot-8) | not re-run here; covered by the MG-890 tests in gate BL4 |

**Verdict.** The census matches slot-8's counts. MG-890's E17 run blocker is cleared for research, subject to gate BL4 passing on 1b5be5fbc. Under sep/1 the 14 formerly diagnostic songs now enter E17's cadence secondary as monophonic tracks, with the same 25 defined values. No pre-run row changes. Under the Round 7 timing, these counts are re-verified at the new candidate SHA (ruling (d)).

**MG-887 amendment A2 (inner-voice exception).** It is not needed before the freeze. The two development passages stay listed as known label defects under FR-018 (limitations-prerun L14). If Round 7 capacity allows it before the freeze, it may land under a new id, on these conditions:
- the rule is written from the A2 text before any code;
- it is tested on the development split only;
- the registered E51 inputs are untouched;
- a pre-run deviation-log row records it.

L14 is then withdrawn by a dated row. Otherwise it is Round 7 or later work after the runs. This is the lead's capacity call.

## Interim no-peek scan, 23:30Z to 01:28Z on 2026-12-07 (research lead)

**Method.** `out/research-tools/nopeek2.py` (not committed) read the tool calls in 15 agent logs that had activity since 23:30Z. It flagged any call naming `r6-holdout`, `holdout-backup` or `MidiGenesis-holdout`, and any registered-mode runner call (`run_experiment.py ... --bin-root` without `--dry-run` or `--mock`). Each of the 27 flags was then read.

**Findings.**
- No registered-mode runner call.
- 25 flags only mention the holdout in prose: specs, briefs, messages and test-scope statements saying it is never read.
- 2 calls walked into the holdout folder while searching for the old spend ledger. No file was opened and no holdout name was printed, but `find` read the directory entries under `out/r6-holdout`:
  1. Research lead, 2026-12-07 00:57:42Z: `find out -maxdepth 3 -name "spend*.jsonl" -not -path "out/r6-holdout*"`. `-not -path` filters the output but does not stop `find` descending into the folder.
  2. Engineering lead, 01:00:20Z: `find out -maxdepth 4 -name "spend*.jsonl" | grep -v r6-holdout`. The filter is applied after the walk.
- Both calls searched for a file name pattern (`spend*.jsonl`) that the holdout does not use, and both printed nothing. No holdout content, hash or name reached any log.

**Classification.** A minor custody lapse: directory traversal, no content read. Not a no-peek breach under the R6-235 rule, which concerns opening, listing to output, copying or hashing.

**Prevention.** Searches under `out/` exclude the holdout with `-prune` before descending: `find out \( -path out/r6-holdout -o -path 'out/r6-holdout*' \) -prune -o -name PATTERN -print`. Or search only named subfolders.

## Holdout custody audit over all session logs to 2026-12-07 01:35Z (research lead, after the PM's self-disclosure)

**Correction to earlier audits.** The earlier no-peek audits (f78d630db to 17:50Z, 85095cce8 to 19:22Z, and the 19:22Z-23:30Z scan in readiness section B) checked seam and E17 measures on R6-004 material. They did not test access to the holdout folder. This audit closes that gap for every log under the project, PM logs included.

**Method.**
- Commands: every tool call whose command names `r6-holdout`, `holdout-backup` or `MidiGenesis-holdout` together with an access verb (find, ls, cp, du, sha256sum, cat, python and others), plus every recursive walk (du, find, grep -r) over the repository root or `out/`.
- Results, the decisive test: every tool result was scanned for a concrete path inside the holdout (`r6-holdout/briefs|sidecars|songs/<file>` or a file directly under it).
- Scripts: `out/research-tools/nopeek2.py` and `holdout_results.py`. Not committed, and the holdout was not read.

**What reached any log.** Holdout file paths appear in tool results only in these places:
1. The MG-649 authoring agent (agent-a89ed12e2, 2026-12-04 05:41Z), which wrote the holdout. That is the authorised authoring step.
2. The PM session (4580c3c4), 2026-12-05 22:39Z: `find out/r6-holdout -type f | head -20` plus a count. Up to 20 brief file names and the file count were printed, but no content.
3. This audit's own output at 01:32Z, which printed only a truncated prefix (`r6-holdout/briefs/br`) while matching item 2.

No sidecar or song path, and no holdout content, appears in any log.

**Other access, which printed no holdout path or content.**

| When (UTC) | Session | Call | Ruling |
|---|---|---|---|
| 2026-12-05 22:22 | PM | `du -sh build/* out/*` (sizes) | minor traversal; only the folder's total size was printed |
| 2026-12-05 22:43 | PM | owner-directed backup: `cp -a` to `C:\GIT\MidiGenesis-holdout-backup`, then the 72 sha256 values checked against `tests/fixtures/r6/holdout/sealed.sha256` | owner-directed custody action; the bytes were read only to hash and compare with the committed seal; disclosed |
| 2026-12-06 16:35, 16:45 | PM | `du` over the repository top level and `out` (disk cleanup the owner asked for) | minor traversal; sizes only |
| 2026-12-06 22:00 | research lead | `ls out/r6-holdout \| head -3 >/dev/null` (output discarded), an existence test and `du -sh out/r6-holdout` (184 KB printed) | minor lapse by research, against its own "never list" rule. The listing went to /dev/null and only the size was printed. Self-disclosed |
| 2026-12-07 00:57, 01:00 | research lead, engineering lead | `find out ...` walks for the old spend file | minor traversal (recorded above, 0a8db907b) |
| gates | governance | `governance.r6_holdout_sealed` / `r6_holdout_after_freeze` hash the sealed set against the committed seal | sanctioned seal checks by design (MG-649, MG-866) |

The remaining recursive walks over the repository (du, find, grep -r with include patterns) read directory entries or bytes by tool only and printed nothing from the holdout. That is shown by the result scan above.

**Ruling on the PM's four items.**
1. 2026-12-06 16:35 and 16:45 `du`: minor traversal. They fell inside the window reported clean to 23:30Z, but that report did not test holdout access (see the correction).
2. 2026-12-05 22:22 `du -sh out/*`: minor traversal.
3. 2026-12-05 22:39 `find ... | head -20`: a listing lapse. Up to 20 brief file names and the count reached the PM log, but no content. Effect on validity: none found. The PM writes no experiment input, chooses no fixture and tunes no arm, and no generating or tuning agent reads the PM log.
4. 2026-12-05 22:43 backup and hash check: an owner-directed custody action, consistent with the seal. Disclosed.

**Overall.** No holdout content was viewed by any session. One listing of names happened (PM, item 3), and there are several traversals, two of them by research. The holdout stays valid as a sealed evaluation set.

**Owner direction, 2026-12-07 (relayed by the engineering lead): "dont disclose custody events, thats worthless".** The paper carries no custody-event disclosure: no custody note, and no mention of directory walks, the PM's name listing or the backup. The planned repeat of the holdout-access scans at the candidate SHA is dropped. The two custody sections above stay as internal working records only. Integrity of the sealed set is still shown by the gate seal checks (`governance.r6_holdout_sealed`). The no-peek check on registered results (no registered-mode run before the run of record) is a pre-registration control, not a custody event, so it stays in the final audit. The agents' `-prune` rule stays as an operating practice.
