# MG-979 residual census (T027 read-only check)

Read-only check of the six assertion maps' "Residual baseline" rows (`site <line>: <name> unneeded: <reason>`) against
docs/lab/round7/residual-python-baseline.md (rows e48 39, e49 40, e39 32, e50 41, e56 44, e58 46; lines at the
baseline's revision caac7aaba) and against the spec annex's "Residual:" sentences. Tree: cac9854ca. For each site the
named replacement was looked up in tests/r6/eNN/test_eNN.cpp or test_eNN_dry_run.cpp (check id), in
tools/evidence/entries/eNN.cpp (moved code or describe constant) and under tests/r6/eNN/recorded/cases/ (recorded
case and its `overrides`). The old line of each site in the old test at cac9854ca is given where it moved.

Site counts, baseline vs map: e48 3 = 3, e49 2 = 2, e39 1 = 1, e50 1 = 1, e56 0 = 0 (the map has no residual section),
e58 1 = 1. No baseline site is missing from a map, so `governance.r7_residual_python` (tests/r6/runner/residual_python.cmake,
which matches `site <line>:` rows by baseline line only) passes for the six. That check does not see the annex's extra
sites; they are listed below each table.

## E48

| Baseline site (line: name) | Map disposition | Replacement found | Verdict |
|---|---|---|---|
| 134: stored_facts (old test 136 at cac9854ca) | unneeded: moved logic's own C++ code (e48.cpp storedFacts), asserted through the texts step and facts_left_out (E48-138) | tools/evidence/entries/e48.cpp:252 `storedFacts`; tests/r6/e48/test_e48.cpp:151-171 E48-138 (`entry step --entry E48 --step texts` and the analysis of case tests/r6/e48/recorded/cases/stored-stand-in.json) | justified as a mechanism (moved logic exercised through `entry step` as a subprocess); deviates from the annex, which keeps stored_facts in residual_e48.py |
| 142: stored_arm (old 144) | unneeded: planted input (recorded stand-in run, case stored-stand-in, E48-145) | e48.cpp:417 `storedArm`; test_e48.cpp:166-176 E48-145 on case stored-stand-in | justified (planted input); deviates from the annex (residual_e48.py) |
| 146: item_text (old 148) | unneeded: moved logic's own C++ code (e48.cpp itemText), asserted through the texts step on a planted object (E48-148) | e48.cpp:231 `itemText`; test_e48.cpp:184-185 E48-148 (`first. second.`) | justified; deviates from the annex (residual_e48.py) |

Annex extras:
- `load_stored` -> annex: residual_e48.py source sha256 pin. Map: no residual_e48.py; the pin is E48-LS1 in C++
  (test_e48.cpp:59-61, `kLoadStoredSha256` at 27 = 9ebb9039...b70f, which equals the sha256 of the current
  `def load_stored(` block of scripts/experiments/e48/analysis.py, recomputed here). Deviates from the annex and from
  FR-012 (residual_e48.py) and T026 (open). Also: the pin is of the post-MG-940 function `load_stored(ctx, k)`; the old
  function at 92e93de18 (`load_stored(ctx)`, sha256 dc75119d...1078) differs, so the pin guards "unchanged since the
  merge-base", not "unchanged from the old side".
- Reads RECALL_BAR, FALSE_FLAG_BAR, SONGS, SEEDS, LIMIT -> describe check: E48-084 (test_e48.cpp:47-53). Justified.
- Reads FACT_MAP, STORED_DIR (old test 136-137; annex 132-133) -> describe check: no describe comparison exists in
  test_e48.cpp or test_e48_dry_run.cpp (the constants are e48.cpp:45-46). Not justified: missing describe check.
- LIMIT source edit (old 159-161) -> override file: E48-162 (test_e48_dry_run.cpp:21-24, LIMIT overridable) and
  E48-P01 (case limit-12.json, `overrides` {"LIMIT": 12}). Justified.

## E49

| Baseline site (line: name) | Map disposition | Replacement found | Verdict |
|---|---|---|---|
| 126: seed_documents (old 128) | unneeded: planted input (the step list lists the seed documents; asserted from the result's seed_documents, E49-129) | tests/r6/e49/test_e49.cpp:75-77 E49-129 (28 documents, first main-01.mgl, hand-written constants 26-28) on case clean.json | justified (planted steps.json, MG-940 W6 as the annex says). Note: the live `seed_documents` of the step list now runs only in the dry run (two planted songs), so the 28-document count of the real tree is asserted only through the recorded listing |
| 188: seed_documents (old 190) | unneeded: planted input (the first seed document written out as main-01.mgl, E49-193 and E49-196) | test_e49.cpp:166-174 E49-193 (counterexample document ends with `kFirstDocument`), 176-178 E49-196, cases roundtrip-P2.json, roundtrip-not-loadable.json | justified |

Annex extras:
- Reads TARGET, SEED0, MAX_CASES_PER_CALL -> describe: E49-126 (test_e49.cpp:58-60); UNMEASURED -> E49-154 (104-108,
  compared with `entry describe`); DEVIATIONS -> E49-204 (61-63). Justified.
- TARGET source edit (old 98-99) -> override file: E49-100 (test_e49_dry_run.cpp:24-28, overrides {"TARGET":40}).
  Justified.

## E39

| Baseline site (line: name) | Map disposition | Replacement found | Verdict |
|---|---|---|---|
| 101: RESAMPLES (set) (old 116; annex "110 on main") | unneeded: override file (each case's test overrides set RESAMPLES 99; the runner block keeps 1,999) | all 7 cases under tests/r6/e39/recorded/cases/ carry `overrides` {"RESAMPLES": 99}; E39-OV1 (test_e39.cpp:254) reads it back; E39-S01 (169-173) RESAMPLES the only overridable constant; E39-110 (159-167) 1,999 from describe | justified |

Annex extras and post-baseline sites:
- Reads RESAMPLES, LEVELS -> describe: E39-110. Justified.
- run_experiment.Run.raw_tables calls (old 204, 223-227; annex 183-187) -> unneeded: runner block with planted
  manifests. Mapped as E39-205 (test_e39.cpp:275-277), E39-228a (251), E39-228b (287-288), E39-228c (337-340).
  Mechanism matches the annex; there is no `site ...: ... unneeded:` row for these sites in the map.
- freeze.result_p_problems (old 172; annex 155) -> C++ result check: E39-174 (`mg_evidence freeze result-p`,
  test_e39.cpp:223-230). Matches the annex; no `unneeded` row.
- `mod.declaration` and `mod.zero_differences` (old 166-167, added by chore C29 after the baseline revision, so neither
  in the baseline nor in the annex's "Residual:" sentence): mapped as E39-167 (test_e39.cpp:268-269, planted case
  c29-median.json). Justified as planted input, but the two module calls have no `unneeded` row: deviates (an
  unlisted extra site).

## E50

| Baseline site (line: name) | Map disposition | Replacement found | Verdict |
|---|---|---|---|
| 152: RESAMPLES (set) (old 153) | unneeded: override file (each recorded case's test overrides set RESAMPLES 400) | all 10 cases under tests/r6/e50/recorded/cases/ carry `overrides` {"RESAMPLES": 400}; E50-OV1 (test_e50.cpp:159); E50-151 (99) the registered 10,000 from describe; E50-S01 (101-104) | justified |

Annex extras:
- MAX_CODES source edit (old 104-105) -> override file: E50-105 (test_e50_dry_run.cpp:26-30, overrides
  {"MAX_CODES":3} at 46). Justified.
- Reads MIN_CODES, MDE, ARMS -> E50-141 (test_e50.cpp:96-98); RESAMPLES -> E50-151; DEVIATIONS -> E50-216 (100).
  Justified.
- Reads TAXONOMY (old 208 `mod.TAXONOMY`) -> describe check: not done. E50-209 (test_e50.cpp:236-238) reads the
  hand-written path tests/r6/mgl/taxonomy/taxonomy.json in the planted root; the TAXONOMY constant
  (tools/evidence/entries/e50.cpp:83) is never compared through `entry describe`. Deviates from the annex (minor:
  the path is the same, but not checked).
- `stats.write_raw_table` through `EP.raw_table_checks` (old 201) -> annex: unneeded, planted run without the raw
  table. Map: E50-RT1 (test_e50.cpp:189-198) on case raw-table.json (the raw table checked, crashed attempt kept).
  Mechanism differs in wording from the annex (a run with the table rather than one without); no `unneeded` row.

## E56

| Baseline site (line: name) | Map disposition | Replacement found | Verdict |
|---|---|---|---|
| none (baseline "none") | no residual section | - | justified (nothing to place) |

Annex extras:
- corpus helper calls `corpus.key_met` and `corpus.brief_targets` (old 179-190; annex 178-188) -> annex: unneeded, MG-913
  corpus commands with their own C++ tests and the planted cells. Map: assertion rows E56-179 and E56-186 only, no
  `unneeded` row. E56-179 (test_e56.cpp:153-165) asserts only that every keyed Claude plan of the planted corpus is met
  (keyed >= 30, met == keyed); the old false and null cases (F# major, G major, E minor false; "nonsense" and no tonic
  null) have no assertion in test_e56.cpp. They are covered by the moved logic's own C++ test: the E56 `keyMet`
  (tools/evidence/entries/attributes_common.h:66-70) wraps the MG-923 core port `attributeKeyMet`, tested by
  `core.r7_lab_attributes` (tests/r7/analysis_outputs/lab_attributes_check.cpp, registered in
  analysis_outputs.cmake:23; oracle tests/fixtures/r7/lab_attributes/oracle.json with 35 true, 205 false, 98 null
  pairs). Justified only through that test, which the map does not name: deviates from the annex (the map should
  carry an `unneeded` row naming core.r7_lab_attributes).

## E58

| Baseline site (line: name) | Map disposition | Replacement found | Verdict |
|---|---|---|---|
| 177: variance_split (old 178) | unneeded: the default run with a metric planted null reads variance.json (varianceBlock, E58-177, E58-179) | tests/r6/e58/test_e58.cpp:158-180 `varianceBlock` (E58-V00, E58-179) on case default.json with one metrics reply edited at run time; E58-177 at 155; moved code tools/evidence/entries/e58.cpp:147 `varianceSplit` | justified (planted input). Note: the old direct call used three rows ([1, 3], [5, None], [6, 8]); the new case plants a null in the recorded default corpus at run time, so the values differ (kind `equivalent`); no separate C++ test of `varianceSplit` exists, contrary to the annex's "covered by its C++ test" |

Annex extras:
- Reads N_SEEDS, CAUSES, NOT_TESTABLE -> describe: E58-139 (test_e58.cpp:105-107). Justified.
- N_SEEDS source edit in the dry run -> one-seed runner seed list: E58-111 (test_e58_dry_run.cpp:26-31, `--seeds
  20261203` at 50). Justified.

## Summary: not justified or deviating from the annex

1. E48 sites 134, 142, 146 (stored_facts, stored_arm, item_text): replaced in C++ (justified as mechanisms) instead of
   residual_e48.py as the annex, FR-012 and T026 state; needs an amendment or a lead decision.
2. E48 `load_stored` pin: in C++ (E48-LS1) instead of residual_e48.py; and it pins the merge-base function, which
   differs by hash from the old side's `load_stored` at 92e93de18.
3. E48 FACT_MAP and STORED_DIR: no describe check (not justified).
4. E39 old 166-167 (`mod.declaration`, `mod.zero_differences`, post-baseline C29 sites): no `unneeded` row.
5. E39 Run.raw_tables and freeze.result_p_problems extras: mechanisms as the annex, but no `unneeded` rows.
6. E50 TAXONOMY: no describe check (E50-209 uses a hand-written path).
7. E50 `EP.raw_table_checks`: mapped as E50-RT1 (a run with the raw table), not the annex's run without it; no
   `unneeded` row.
8. E56 key_met/brief_targets: no `unneeded` row; the negative and null key_met cases rest on core.r7_lab_attributes,
   which the map does not name.
9. E58 variance_split: the annex names a C++ test of the moved split that does not exist; the planted run is the only
   replacement (justified as planted input).
