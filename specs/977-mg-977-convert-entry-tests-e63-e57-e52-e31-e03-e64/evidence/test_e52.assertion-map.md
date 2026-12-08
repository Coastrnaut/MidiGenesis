old: tests/r6/e52/test_e52.py assertions: 37 new: tests/r6/e52/test_e52.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence) (dry run: if(TARGET midigenesis_ws))

Subject: `mg_evidence entry describe|analyze --entry E52` (subprocess), fed the recorded run folders of
tests/r6/e52/recorded/ (the step list's recording of the old simulated studio through the M6 harness), and the bounded
real dry run in tests/r6/e52/test_e52_dry_run.cpp. New source for map-lint:
`tests/r6/e52/test_e52.cpp;tests/r6/e52/test_e52_dry_run.cpp`. Counting rule (FR-003): every `c.expect(` and `assert` site.
Retired ids (kRetired in test_e52.cpp): the simulated studio's asserts and the analysis helpers kappa, relation and
correct, which moved into tools/evidence/entries/e52.cpp and are read through the result (kappa, partial credit,
accuracy per class). The old pure stats checks of lines 95, 98 and 99 (upper_tail, mde, wilson) moved with the stats
port (governance.r6_stats_parity covers the methods); here they are read through the result's MDE note and bounds.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 62 | "release (new: retired: simulated studio assert, fake studio removed)" | analysis | E52-190 | equivalent |
| 67 | "key (new: retired: simulated studio assert on theory key, fake studio removed)" | analysis | E52-190 | equivalent |
| 90 | "E52 frozen settings: test split, K1 at 8 bars, 0.90 bar, 10,000 resamples, seed 20261203, five estim (new: describe)" | analysis | E52-090 | equivalent |
| 95 | "critical count 224 of 240 at alpha 0.05 (the entry's power note) (new: the power note in the result's MDE note; upper_tail moved to the stats port)" | analysis | E52-118 | equivalent |
| 98 | "MDE at n = 240 (new: the MDE note of the result; mde moved to the stats port)" | analysis | E52-118 | equivalent |
| 99 | "the 0.10 chord-following bound is attainable at the 576 test cases, not at the 24 dev cases (new: the follow bar read through the result; wilson moved to the stats port)" | analysis | E52-146 | equivalent |
| 115 | "US1-1 perfect: 24 of 24 K1 passages at 4 bars: /" | analysis | E52-114 | exact |
| 117 | "US1-1 Wilson bounds from the observed counts" | analysis | E52-116 | exact |
| 118 | "US1-1 raw p = 0.9^24" | analysis | E52-117 | exact |
| 119 | "US1-1 n = 24 cannot reach p < 0.05: null, MDE note" | analysis | E52-118 | exact |
| 121 | "result passes the runner's check" | analysis | E52-120 | exact |
| 122 | "per-passage.jsonl: 144 key passages + 24 contradiction cases" | analysis | E52-121 | exact |
| 123 | "US2-2 the as profile is probed once, refused and listed in the coverage" | analysis | E52-123 | exact |
| 128 | "accuracy 1 for every class of a perfect product (K4 tonic-only)" | analysis | E52-127 | exact |
| 130 | "chord-following 0, kappa over the 144 key passages" | analysis | E52-129 | exact |
| 132 | "partial credit 1 when every estimate is exact" | analysis | E52-131 | exact |
| 133 | "baseline scored on every key passage" | analysis | E52-132 | exact |
| 134 | "two McNemar secondaries" | analysis | E52-133 | exact |
| 140 | "support path" | analysis | E52-138 | exact |
| 144 | "US2-1 shipped follows the chord map on every contradiction case, notes_only never" | analysis | E52-142 | exact |
| 146 | "US2-1 McNemar on contradictions" | analysis | E52-144 | exact |
| 147 | "a chord-following shipped mode does not move the primary" | analysis | E52-146 | exact |
| 149 | "US2-3 notes_only following the chord map is contrary" | analysis | E52-148 | exact |
| 152 | "US1-2 low accuracy is contrary and named" | analysis | E52-152 | exact |
| 155 | "US1-3 missing theory key -> not_estimable" | analysis | E52-154 | exact |
| 179 | "FR-002 matching frozen hashes: no mismatch (new: the perfect case analyses with matching frozen hashes (exit 0))" | analysis | E52-B00 | equivalent |
| 186 | "FR-002 a changed group hash -> not_estimable, fixture_mismatch" | analysis | E52-185 | exact |
| 192 | "kappa on a hand-computed 2x2 table (0.5) (new: retired: kappa helper, now in e52.cpp, read through the result)" | analysis | E52-192 | equivalent |
| 194 | "kappa over three categories (new: retired: kappa helper over three categories, read through the result)" | analysis | E52-194 | equivalent |
| 195 | "partial-credit relations (new: retired: partial-credit relation helper, read through the result)" | analysis | E52-196 | equivalent |
| 197 | "section 12 ties and null (new: retired: correct helper (section 12 ties and null), read through the result)" | analysis | E52-196 | equivalent |
| 203 | "no network or process module imported (new: the step list's import lines as text)" | analysis | E52-200 | equivalent |
| 216 | "bounded dry run: the planted analysis has the line to bound (new: test overrides in place of the source edit)" | analysis | E52-240 | equivalent |
| 224 | "method gate: no validated methods -> not_run" | analysis | E52-252 | exact |
| 232 | "(multi-line condition)" | analysis | E52-258 | exact |
| 240 | "bounded dry run: a valid result" | analysis | E52-268 | exact |
| 244 | "bounded dry run: passages estimated:  calls" | analysis | E52-271 | exact |

## Residual sites (docs/lab/round7/residual-python-baseline.md, e52)

Each baseline site of the old test and why it needs no residual Python (governance.r7_residual_python):

site 92: upper_tail unneeded: moved to the stats port; E52-118 reads the power note of the result
site 94: mde_binomial unneeded: moved to the stats port; E52-118 reads the MDE note of the result
site 99: SPLIT, PRIMARY_BARS, RESAMPLES, FOLLOW_BAR unneeded: passed as test overrides to `entry analyze` (E52-146)
site 134: BAR_P0 unneeded: the support case is a recorded case with BAR_P0 0.80 (E52-133, E52-138)
site 136: BAR_P0 unneeded: restores site 134; nothing to restore (E52-001 reads 0.90 from `entry describe`)
site 172: SPLIT unneeded: the registered SPLIT test is read from `entry describe` (E52-001)
site 175: materialise unneeded: the materialised fixtures and their frozen hashes are the recorded run folders (E52-B00)
site 182: scored_result unneeded: the scored result is the analysis result of the changed-hash case (E52-185)
site 188: kappa unneeded: retired (kappa helper, now in e52.cpp), read through the result (E52-192)
site 190: kappa unneeded: retired, read through the result (E52-194)
site 192: relation unneeded: retired (partial-credit relation helper), read through the result (E52-196)
site 193: relation unneeded: as site 192 (E52-196)
site 194: correct unneeded: retired (correct helper, section 12 ties and null), read through the result (E52-196)
site 195: correct unneeded: as site 194 (E52-196)
