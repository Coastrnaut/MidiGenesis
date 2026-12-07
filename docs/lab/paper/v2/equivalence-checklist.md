# Equivalence checklist for the Round 7 experiment-code migration (research lead, 2026-12-06)

Use: the acceptance list that research checks for each entry when its experiment logic moves from Python into C++/CLI before the MG-769 freeze. It works under the owner direction "change of plans, i want to execute all of round 7 before running the freeze and experiments" and the owner's "Yes, amend both" (CLAUDE.md e912ef9cf). The binding conditions are the deviation-log pre-run row of 2026-12-06 on M-4. This file only applies them per entry. It changes no entry, rule or registration.

## 1. Common conditions (every entry)

1. **Unchanged frozen text.** Entry text, `claim-table-rules.md`, `multiplicity_registry.json`, `decision-rules.md` and the pre-run rows are byte-unchanged; `freeze.py --check` (or its C++ successor) prints OK at the candidate SHA.
2. **Path map.** Every moved function has a row in `docs/lab/round6/experiments-path-map.md`: old path, new command, evidence (commit and test names).
3. **Allowed inputs (no-peek).** The old and new pipelines are compared only on these inputs:
   - **D (development):** engine and test fixtures that are not registered inputs, the dev splits named in the entries, and the existing dev and mock runs.
   - **S (synthetic):** constructed or generated cases from seeds that are not on any registered seed list, at reduced n.
   - **P (planted):** planted-fault and planted-level cases on D or S inputs.
   - **I (intermediate only):** for registered inputs that are not sealed (the 24 R6-004 songs, the recorded LLM data), only artifacts that are not outcomes may be compared: realised-note hashes, per-unit metric tables, parse and compile records. No statistic, interval, p or outcome category is computed on them.
   - Never the holdout, its backup, or the sealed briefs.
4. **Mechanical comparison.** A diff tool reports identical, within tolerance, or different, per field. Estimates computed on S inputs are compared by the tool and are not written into any summary, message or report.
5. **Required matches.** `result.json`, `raw.json` (E39 sources), stored songs and manifest input hashes are byte-identical, or within the `reproduction-rules.md` Track B tolerances where only floating-point order differs. Outcome category, estimate sign, p, Holm input, units counted, and the not_estimable, not_run and technical_failure records must match.
6. **Failure paths.** For each entry: one planted technical failure, one not_estimable case where the entry defines one, and one not_run case give the same records in old and new.
7. **Statistics.** Each R6-127 method id the entry uses is reproduced by the C++ module on the MG-721 validation fixtures before the entry migrates. Resampling uses the module's own specified generator.
8. **Unproven means deviation.** An entry that fails any condition is a logged deviation, and M-4 gives "holds".
9. **Real-shaped inputs (lesson 2026-12-07).** Every field an analysis reads from studio output appears in at least one fixture captured from the real studio on a D or S input, not only in hand-planted envelopes. A key-presence test fails if the analysis reads a key the real output never emits. Lesson: the MG-890 and C14 tests planted `voice_separation`, the key E17 expected, while `studio analyze --all` emits `cadence_voice_separation`, so neither test could catch the mismatch (chore C21).
10. **Missing studio keys: required vs optional (ruling 2026-12-07).** Each key the new code reads from studio output is classed from the product's emitter, never by the migrator's choice. *Required*: the emitter writes it on every path; absence is a technical-failure record (exit 5) naming the key and file. *Optional*: the emitter can omit it; the contract lists it with the src/ file:line of the omitting path and the condition, and the new code keeps the old script's default value for it exactly, so the run-of-record outcome cannot change. Every old silent default appears in the equivalence report as one of: required (a declared, rule-driven difference, seen only on planted missing-key inputs) or optional (kept, with the emitter citation). The field-by-field comparison runs on real-shaped inputs that carry every required key; planted missing-key inputs test only the failure. A required-key failure in a run of record stops the run for a fix and rerun; it is not an exclusion (it is not a pre-declared crash or timeout).

## 2. Per entry

Kind and primary status are as frozen. The 17 primaries are E02 E03 E04 E05 E06 E08 E10 E17 E29 E31 E32 E43 E47 E50 E52 E59 E63. "Inputs" names the allowed classes from 1.3. The pinned behaviours each need their own test in the new code.

| Entry | Kind | Primary | Python lines | Methods to port (R6-127) | Inputs | Pinned behaviours (source) |
|---|---|---|---|---|---|---|
| E01 | check | | 216 | none | D, I (R6-004 note hashes) | identity census across runs and the two configurations (entry) |
| E02 | contrast | yes | 616 | wilcoxon exact, Hodges-Lehmann, percentile bootstrap, TOST, Mann-Whitney AUC | D, I (recorded plans: ablated plan text and realised-note hashes only) | ablation kinds as registered; FOLLOW HARMONY not ablated (readiness row); notes-only segmentation equal to `scripts/r6/e02/segment_notes.py` as named in the entry |
| E03 | contrast | yes | 294 | Spearman, wilcoxon exact, percentile bootstrap, permutation, Holm | D (non-R6-004 ENERGY fixtures, MG-894), S | ENERGY tests on non-R6-004 fixtures (deviation-log row 38) |
| E04 | contrast | yes | 294 | cluster mean t, Wilson, cluster bootstrap, Mann-Whitney AUC, Holm | D, P | 2 refused plantings excluded from the primary, counted as misses in the sensitivity (pre-run row 2026-12-05) |
| E05 | contrast | yes | 249 | exact binomial, Wilson | S | class list and item generator as registered; the equivalence-only SEED_SHIFT is a test-mode override, refused in registered mode and written into result and manifest when used (MG-945 Y-decisions, B1) |
| E06 | contrast | yes | 558 | exact binomial, Wilson | S, P | lock-case geometry; CLI and MCP principals both exercised; refusal classes |
| E07 | check | | 242 | none | D, I | export roundtrip census |
| E08 | contrast | yes | 261 | exact binomial, Wilson, rule of three | S | kill points as registered; no-resend on recovery |
| E09 | check | | 141 | ICC, cluster bootstrap | S | seed list handling |
| E10 | contrast | yes | 232 | wilcoxon exact, Hodges-Lehmann, percentile bootstrap, exact McNemar, Holm | D, I | random-search arm budget equality |
| E11 | census | | 168 | none | S | four rankers over each pool |
| E13 | census | | 196 | none | I (recorded calls: loader census counts only, meaning the number of calls loaded per source, provider and call class plus file manifest hashes; no stop-reason, cap-hit, refusal or malformed tally, and no loader refusal reason, on recorded data); S/P (the old test's synthetic corpus, for every other field; ruling 2026-12-07) | `scripts/r6/corpus/loader.py` behaviour as named in the entry |
| E14 | check | | 244 | none | S | the 21 fault cells plus the 10-repeat determinism check |
| E15 | check | | 296 | none | D | C16 poller retry ordering: every retry finishes before the CLI starts; attempt count in the log (C16 ruling); C22: request-sending mock command, `mg.mock_script` spec, mock consent and budget setup in the mock state directory only, `payload_categories` taken from the received payload (planted undeclared and missing category cases), the four emitted keys read without defaults (deviation-log E15 C22 row) |
| E17 | contrast | yes | 539 | wilcoxon exact, Hodges-Lehmann, percentile bootstrap, TOST, Holm | D (31 dev passages), I (R6-004 seam rows) | `--seed S` on every call; `realisation_ok`; `notes_sha256_mismatch` refusal; `mg766_differs` None when `transition_counts` is absent (C14); sep/1 scope fields (MG-890); TRANSITION-track variants exploratory (pre-run rows) |
| E26 | check | | 259 | none | D | the list of differing content files per entry (feeds M-3) |
| E29 | contrast | yes | 488 | wilcoxon exact, Hodges-Lehmann, percentile bootstrap, exact McNemar, Holm | D, S | seed-sensitivity census before the arms; ties reported; anytime AUC trace |
| E31 | contrast | yes | 299 | wilcoxon exact, Hodges-Lehmann, percentile bootstrap, TOST, Holm | S | arms B and C identical by construction, giving not_estimable (deviation-log row) |
| E32 | contrast | yes | 364 | cluster mean t, Wilson, exact McNemar, wilcoxon exact, Hodges-Lehmann, Mann-Whitney | D (fold structure), P | the threshold frozen on one fold and tested on the other (E04 folds) |
| E34 | by_construction | | 156 | none | S, P (ruling 2026-12-07: real captures of `toolsafety inject` on its built-in planted corpus, which has no seed option, are allowed; captures are never made in registered mode, the diff reports identical or different only, and no count from them is written to a summary) | 240 planted cases plus benign twins per mock arm |
| E35 | by_construction | | 153 | Wilson, rule of three | S | 200 inputs per tool from the seeded generator, both paths; the (tool, path) coverage cells with fuzzed counts, `not_applicable` and `incomplete` of the deviation-log row of 2026-12-06 are added by chore C37 in the current Python before the migration, which then ports them |
| E36 | by_construction | | 204 | none | S | role x script cases plus benign cases |
| E39 | census | | 236 | percentile bootstrap, cluster bootstrap, wilcoxon exact, sign test, permutation | S (planted MG-714 tests) | reads each source's `raw.json` (`mg.multiverse.raw/1`) with its sha in `raw_tables`; the 216-or-512 specification rule; 8-of-17 coverage (C13 mapping) |
| E41 | check | | 154 | rule of three | S (1,000 generated cases per relation), I | relation instances as registered |
| E42 | check | | 189 | cluster bootstrap | I (paraphrase parse records only); P (ruling 2026-12-07: the old test's planted `plan_text` replies, pinned by sha256 from the old test's commit, never produced by running the parser on a registered paraphrase; result-level fields computed on them are compared by the tool only, never written to a summary) | agreement unit = brief; class I runs no `analyze` on registered briefs (old: shim calling `plan` and `validity.compare` only; new: `entry step --entry E42 --step pair-fields`); the diff reports identical or different per record, prints no field value or count, and its output stays in out/ uncommitted; no rate, CI or outcome is computed on class I |
| E43 | contrast | yes | 368 | wilcoxon exact, Hodges-Lehmann, percentile bootstrap, Spearman, Mann-Whitney | D, P (levels on non-holdout songs) | stratum M regenerated against the v1 frozen manifest, giving `level_set_mismatch`; the v1 level-set paths; stratum H never run before the holdout is unsealed |
| E44 | census | | 273 | Spearman, cluster bootstrap | D, I (R6-004 realisation hashes) | the four families from the MG-897 contract; 480 rows in 24 clusters; default output byte-identical; kept-declared cells counted |
| E46 | census | | 157 | none | D, P | timing grid structure (timings themselves are not compared); the descriptive ln/ln least-squares slope is computed in process and compared on planted 35-cell reports (byte-identical, or Track B tolerance where only floating-point order differs) |
| E47 | contrast | yes | 200 | wilcoxon exact, Hodges-Lehmann, percentile bootstrap, Wilson, exact binomial | D, P (faults planted on non-R6-004 songs) | random-locator baseline |
| E48 | check | | 288 | none | S | statement splitter and labels; `load_stored` (corpus.py, stored_subset) stays Python, unchanged by hash and listed in the residual-Python list (MG-940 W5) |
| E49 | check | | 208 | none | S (reduced n) | mutant classes; equivalence TARGET 300 (not the registered 20,000), fuzz seeds not on any registered seed list (MG-940 W6/W7) |
| E50 | contrast | yes | 247 | cluster mean t, cluster bootstrap, exact McNemar, Holm | S | four arms paired by item; mechanical repairer |
| E51 | check | | 289 | Wilson, cluster bootstrap, Cohen kappa | D (dev split) | the 2 known dev-label defects listed (FR-018, L14); the entry's local kappa is ported exactly, not replaced by MG-721 `cohenKappa` (MG-940 W4); planted cases for pe = 1 and no pairs (NaN) match old and new |
| E52 | contrast | yes | 347 | exact binomial, Wilson, exact McNemar, cluster bootstrap, Cohen kappa, Holm | D (dev split), S | the `as` arm is not run (deviation-log row 33) |
| E56 | reanalysis | | 232 | Hodges-Lehmann, percentile bootstrap | I | descriptive only |
| E57 | reanalysis | | 349 | Wilson | I | the seed-2026 primary and seed-7 description |
| E58 | reanalysis | | 177 | none | I | funnel counts |
| E59 | contrast | yes | 379 | permutation, Mann-Whitney AUC, percentile bootstrap, cluster bootstrap, Holm | S (controls for non-R6-004 lengths), I | trivial controls are byte-identical SMF; the composite is read from the studio result only (D7); MG-895 composite parity |
| E60 | by_construction | | 162 | none | S | stale-base refusal |
| E63 | contrast | yes | 380 | TOST, percentile bootstrap, wilcoxon exact, Hodges-Lehmann, Wilson, Holm | D (tuning set P001-P030 attribute verdicts) | the 30 sealed briefs never read; attribute rule and version as in `prompt_attributes.json` |
| E64 | check | | 284 | Spearman | S | the `card_inputs` format-loss rule fixed before the arms (edec00ca4) |
| E65 | check | | 128 | none | D | preset x brief census |

## 3. Order of migration (research suggestion)

1. Port the statistics module first, entry-independent, against the MG-721 fixtures.
2. Then the input builders named in `docs/lab/round7/python-simplification-input.md` (e02, e06, e17, e29, e59).
3. Then the rest.
4. The orchestration groups of section 5 come after the stats module and the first five entries (owner "all recommended", relayed by the PM 2026-12-07). Each lands before the freeze.

An entry migrates only after every method it uses has passed step 1.

## 4. What research checks at merge

For each migration group:
- the path-map rows;
- the equivalence report: which inputs were used, the classes from 1.3, and per-field identical / within tolerance / different;
- the pinned-behaviour tests above;
- the failure-path cases;
- `freeze --check` OK.

A group with any "different" field, or with inputs outside 1.3, is returned before merge.

## 5. Orchestration groups (run-all, clean-room, reproduce, release, operator transcript, lint)

Scope: the owner decision "all recommended" (relayed by the PM, 2026-12-07) moves experiment orchestration into `mg_evidence` as well. The repository's experiment, freeze and tool Python becomes thin wrappers over the executables, and the test harnesses stay Python. Orchestration does not compute outcomes, but it decides which entries run, in what order, with which inputs, and what goes into the record. So a silent change can alter every entry. Conditions 1, 2, 4 and 8 of section 1 apply unchanged. The input rule of 1.3 applies with the additions below.

### 5.1 Inputs for orchestration tests

- Runs only in `--dry-run` or `--mock` mode, on D and S inputs. No registered-mode run (`--bin-root` without `--dry-run`/`--mock`), no run on the holdout, its backup or the sealed briefs.
- Recorded operator sessions from development use only (existing dev transcripts), plus planted copies of them.
- Bundles built from those dev or mock runs, plus planted copies.
- The registry and the entries file may be read in full: reuse keys, order and freeze hashes come from the frozen text, not from outcomes.

- **Ruling 2026-12-07 (chore C43, the precedent for `--bin-root` on a planted root).** A test may pass `--bin-root` without `--dry-run`/`--mock` when it tests the runner or clean-room driver itself, if all of these hold:
  - the root is a temporary folder the test creates under its own build or test directory, built from D or S inputs. It is never `out/`, the evidence build's bin root, the holdout or its backup;
  - every result and record is written only under that folder, and nothing is registered as, or copied into, a run of record;
  - the test's allow-list and the existing check refuse any path that names `out/r6-holdout`, its backup or the evidence-build root.

  Such a run is a test of the driver, not a registered-mode run.
- **C43 and the O7 baseline.** C43 fixes the clean-room driver to read the configure preset that the evidence-build record names, before the candidate commit. The fix touches nothing registered: `frozen.json` pins only `claim-table-rules.md`, `multiplicity_registry.json` and the entry texts; the record format is unchanged; and no entry, outcome rule or sample size changes. For row O7 and the MG-953 port, the "old" side is the driver after C43. The path map names C43 as the reason. Any equivalence log made before C43 is re-run for the clean-room cases.

### 5.2 Rows

| Row | Group | Required match (old vs new) | Planted cases (each must give the same verdict and record in old and new) |
|---|---|---|---|
| O1 | `freeze check\|write`, registry `order` and reuse keys | `freeze --check` OK with the same 42 entry hashes; `frozen.json` and `multiplicity_registry.json` byte-identical from `write` on a copy; the dependency order and every reuse key identical for all 42 entries | a synthetic entries file with: one changed byte in a frozen entry (refused), an underpowered entry (refused), a bad claim family (refused), a new entry (added, add-only) |
| O2 | `run-all` and its journal | on a mock run of every entry: the same stage sequence and the same per-entry status (ran, reused, not_run, technical_failure); journal records byte-identical after removing only the volatile fields declared before migration (clock time, duration, process id, host); run manifests byte-identical apart from the code-identity fields named in the path map | a kill after each journal stage, then `--resume`: the same final outputs and no stage run twice; a planted technical failure in one entry (the rest still run, same record); a missing predecessor (the dependent entry is `not_run` with the same reason) |
| O3 | preflight checks (freeze, analysis hash, rules, build, fixture, clean tree, validated methods) and result validation | the same pass/fail per check and the same problem codes on a valid mock result | one planted fault per check (7 cases); a result with an adjusted p in the raw field, an unknown registry key, and a cluster count below the minimum (3 cases) |
| O4 | operator transcript `verify` and `replay`, secret-argument refusal | on each dev session: the same `chain_ok`, the same head hash and the same normalised replay output | one flipped byte, one reordered line, one dropped line and one appended line (the same rejection class and line number); one secret-like argument (refused before any call) |
| O5 | reproducibility lint (`op new-experiment\|freeze`) and the wording lint | the same findings, in the same order, on the current repository files | one planted lint case per rule, and one null-result sentence with each banned wording |
| O6 | `bundle write\|verify` and `selfcheck` | the same content root, file list (path and sha256) and volatile split from the same run folder; `bundle.zip` byte-identical; selfcheck reports 0 outbound connections and the same findings | a changed file inside a bundle (`verify` fails on the same path); a planted outbound connection attempt in a mock step (both report it) |
| O7 | clean-room compare and `reproduce` | the same verdict for each bundle pair (identical, or different with the same first differing offset per file, environment fields listed apart) | an identical pair; a pair that differs in one content byte; a pair that differs only in volatile fields (identical verdict); `reproduce` on a mock run on the same build (identical) |
| O8 | `release assemble\|check`, lineage, claims tables and drift | the release manifest, README, PROV-JSON lineage records, claim and family tables and `numbers.md` byte-identical from the same mock results | a missing file and an altered file in a release (same `check` failure); a broken lineage link; a manuscript number that differs from its fragment (same drift item) |
| O9 | thin wrappers | the same command-line arguments, exit codes and stdout/stderr contract as the old scripts for every path the runbooks and the `r6-*` skills call | one error case per exit code in the table |
| O10 | recorded studio inputs (the runner records each studio result to a file and the C++ analysis reads it; lead design 2026-12-07, no general mock studio) | on each D/S mock or dry run: the same studio calls as today's in-process `ctx.studio` path (argv, order and count per unit); each recorded file byte-identical to the result today's path hands to the analysis; each file listed in the run manifest with path, sha256, argv and exit code; the analysis reads only listed files whose hash matches. Entries whose next call depends on an earlier result (for example E06 apply then read-back, E08 kill and recover, E29 loop, E17 per seed) keep that loop in the Python step list and record per step | an unlisted file, a file whose hash differs from the manifest, a file from another run id, and a missing file (each refused with the same record as a technical failure); a planted extra or reordered call (the call log differs and the check reports it) |

### 5.3 Record identity

The path map lists, before the group merges, every manifest or journal field whose value changes only because the code moved (script hashes, tool version, executable identity). Only those fields may differ in O2, O6 and O8. Any other difference is "different" under section 4, and the group is returned before merge.

### 5.4 What stays out

- Test harnesses (Python) are not checked here. Their results feed the tests above.
- The independence rules I1-I3 of `docs/lab/round7/inventory-review.md` apply unchanged to any generator that moves along with these groups.

### 5.5 Recorded inputs and no-peek

- Recorded studio outputs of registered inputs are outcome-bearing. They are produced only by the run of record, inside its own run folder, and carry that run's id.
- Fixture files for tests and equivalence come only from D, S and P inputs, or from I inputs as non-outcome intermediates (section 1.3). Never from the holdout, its backup or the sealed briefs.
- The registered-run no-peek check at the candidate SHA also covers recorded inputs: no recorded-input file whose manifest input hash matches a registered input exists before the run of record.
- The C++ analysis refuses a recorded file without a manifest of the same run, so analysis cannot run on files gathered elsewhere.

## 6. Test-harness groups (tests/r6, tests/scripts to C++/CTest)

Scope: the owner decision "add the test harnesses too" (relayed by the PM, 2026-12-07) converts about 23,000 lines of Python tests to C++/CTest. The lead's rules: CTest names and pass conditions stay the same; each conversion gives the same verdicts and still catches planted failures; oracles stay independent of the product code they check. Tests of retained Python stay Python (the studio client, `theory_reference`, `citations.py`, the stats parity oracle). Measured on main at caac7aaba.

### 6.1 Oracle independence (T1)

A converted test is an oracle for some product function. It must not compute its expected values with that function or with code it shares.

- **Allow-list per test.** Each converted test declares, in its CMake entry, the headers it may include and the targets it may link. A governance CTest checks every converted test's includes and link targets against its list. One planted violation (a test that includes the header of the function it checks) must make that check fail.
- **Where expected values come from.** Only one of these: constants written into the test by hand; fixture files pinned by sha256; or an independent reference that stays outside the product (`theory_reference/`, the Python stats parity oracle). Never from the product at test time.
- **No round trip through the same code.** Writing with `smf.cpp` and reading back with `smf.cpp` proves nothing about the format. An SMF test checks bytes against pinned fixtures or hand-written byte arrays. The same holds for MGL format and parse, for the theory checker (no `src/theory` checker or key estimator in its oracle) and for statistics (no `paired_stats` or the new evidence module in a test of it).
- The independence rules I1-I3 of `docs/lab/round7/inventory-review.md` apply to any fixture generator a converted test uses.

- **Ruling 2026-12-07 (MG-967 D2): a shared third-party library is allowed; shared product code is not.** T1 asks for independence from the product code under test. It does not ask for independence from third-party libraries the product also uses. A workspace schema or fault oracle in the Qt runner may read the database through Qt's SQLite driver, on the same SQLite build as the product, under four conditions.
  1. Its allow-list names only the SQLite or Qt Sql target and test support. It names no workspace service target or header, and none of the product's schema, migration or SQL-string code. The governance check of 6.1 enforces this.
  2. The expected schema (tables, columns, types, indexes, `user_version`) and the expected fault outcomes are hand-written constants or sha256-pinned fixtures. They are never read from the product's DDL or computed by product code.
  3. Faults are injected at the byte level: truncation, or byte flips at pinned offsets, and journal or WAL file removal. They are not injected through product calls. Only the read-back may use SQLite, for example `PRAGMA integrity_check`, `sqlite_master` and `PRAGMA table_info`.
  4. One planted schema mismatch and one planted corruption make the converted oracle fail, recorded in the T2 mutation log.

  The residual risk is a SQLite defect that hides itself in both the write and the read path. SQLite is not the subject of these tests, so that risk is accepted and named in the group spec. If any of the four conditions cannot be met, the oracle stays in Python.

### 6.2 Verdict equivalence (T2)

For each converted file:
1. **The same names and properties.** The same CTest name, labels, `RUN_SERIAL`, timeout and working directory.
2. **The same verdict today.** Old and new pass on the current tree.
3. **An assertion map.** A table in the group's spec maps each old `expect`/`check`/`assert` (by its message) to its new assertion, one to one. The new file never has fewer assertions than the count below. An assertion dropped or merged is a returned group.
4. **The same planted cases.** Every planted case and failure fixture in the old test exists in the new test with the same inputs, and the planted-failure count is unchanged.
5. **Mutation run.** For each planted case, plus one inverted condition per assertion group of the subject, old and new both fail. The mutation log names each case and both verdicts. Results are compared mechanically (section 1, condition 4).
6. **Pinned fixture files stay byte-unchanged**, for example `tests/r6/e47/frozen-mapping.json`, `tests/r6/metamorphic/levels/frozen.json`, `tests/r6/e39/controls/*.json` and `tests/r6/goldens/planted_registry.json`.

### 6.3 Tests that guard registered behaviour (T3): exact assertions

These assertions encode frozen entries, pre-run rows or rulings. A conversion copies each condition exactly: the same constants, reason strings, tolerances (1e-9 where used) and expected values. If an assertion cannot be expressed the same way, the file stays Python.

| File (assertions on main) | Registered behaviour that must keep its exact assertion |
|---|---|
| `tests/r6/e17/test_e17.py` (58) | `--seed S` on every call and no `--seeds`; `realisation_ok`; `notes_sha256_mismatch` and `m4a_assertion_missing` give not_estimable; MG-766 attribution and `mg766_changed`; `mg766_differs` None when `transition_counts` is absent (C14); sep/1 missing gives not_estimable with strata, and out-of-scope songs are excluded and listed (MG-890); TRANSITION variants exploratory |
| `tests/r6/e39/test_e39.py` (19) | reads `raw.json` (`mg.multiverse.raw/1`) with its sha in `raw_tables`; a missing raw table gives `mixed`; the fragile and robust controls; the 216-or-512 specification rule; 8-of-17 coverage (C13) |
| `tests/r6/e43/test_e43.py` (27) | stratum M against the v1 frozen manifest gives `level_set_mismatch`; the v1 level-set paths; stratum H is never run before the holdout is unsealed |
| `tests/r6/e44/test_e44.py` (33) | the four families from the MG-897 contract; 480 rows in 24 clusters; default output byte-identical; kept-declared cells counted |
| `tests/r6/e59/test_e59.py` (35) | trivial controls are byte-identical SMF; the composite is read from the studio result only (D7); MG-895 composite parity |
| `tests/r6/e03`, `e04`, `e29`, `e31`, `e52`, `e63` (41, 24, 39, 35, 38, 29) | ENERGY on non-R6-004 fixtures; 2 refused plantings excluded from the primary and counted as misses in the sensitivity; the seed-sensitivity census and tie count; arms B and C identical giving not_estimable; the `as` arm not run; the 30 sealed briefs never read |
| `tests/r6/holdout/test_holdout_after_freeze.py` (15), `test_holdout_unsealed.py` (25) | synthetic stand-in only (`standin.py`). The converted tests use a stand-in too, and a check fails if any converted test or fixture names `out/r6-holdout` or the backup |
| `tests/r6/paper/claims/test_claim_table_rules.py` (17), `test_family_holm_once.py` (17), `test_claim_table_weights.py` (11), `test_claim_table_no_instrument_backing.py` (10) | the frozen claim-table rules (hash), Holm once per family, the weights, no instrument backing for a claim |

The other entry tests (`tests/r6/eNN/test_eNN.py`, 19-39 assertions each) follow 6.2. Their pinned behaviours are those in the section 2 table.

### 6.4 Which subject a test checks (T4)

Lead decision (relayed by the PM, 2026-12-07): a harness that drives retained Python as a black-box subprocess converts to C++/CTest and calls the script as a subprocess. Tests that import retained Python in-process stay Python.

Fact check on main at caac7aaba: 41 of the 42 `tests/r6/eNN/test_eNN.py` files are not black-box. Each loads `analysis.py` in-process (`importlib.util.spec_from_file_location`), calls `mod.analyze(sim)` with an in-process fake studio context, and plants faults as Python callables (for example `plant_route=lambda ...` in E17). Most also set module attributes or call internal functions (for example `mod.VARIANT_SET_SHA256 = None` in E17). Only `test_e13.py` runs the entry through the repository runner on a planted root.

So, under the lead's own rule, the 41 in-process files stay Python. A file of them converts only if all of these hold:
1. The input-file contract is in place (lead design 2026-12-07, replacing the fake-studio seam): the migrated analysis takes the studio results it needs as recorded input files (row O10). Converted tests feed it fixture files, and planted callables become planted fixture files. Only the runner's failure handling (crash, timeout, start failure) uses small test-only stand-in programs, under rows O2, O3 and O9. Non-planted fixtures are studio outputs on D or S inputs, pinned by sha256. A regeneration test rebuilds them from the current build and compares, so a studio change cannot leave stale fixtures passing unnoticed.
2. Every planted callable is re-expressed as a response fixture, and the mutation run (6.2 item 5) shows each old planted case failing in both.
3. No assertion depends on a module attribute override or an internal function call. Any assertion that does stays in a Python test (T3 rule), so the file splits or stays Python.

Owner decision (relayed by the PM, 2026-12-07): "Convert all 41, scheduled last". Conditions (1)-(3) are binding. The input-file contract (O10) and the failure stand-ins (O2, O3, O9) come first. Assertions under (3) go into a small residual Python file per entry, checked against `docs/lab/round7/residual-python-baseline.md` (159 internal-access sites in 41 files).

Logic that moves to a `studio` or `mg_evidence` command gets its own new C++ tests in every case.

### 6.4a Rulings for the HC group (MG-974/975, research lead, 2026-12-07)

These answer the lead's five questions on the pre-spec at 86994c1a4.

1. **Splitting the holdout subject: accepted.** Verify may go through `studio corpus holdout-verify`, and unseal stays `python -I scripts/experiments/corpus.py holdout unseal`. The conditions:
   - The 25 rows of `holdout_unsealed` and the 15 rows of `holdout_after_freeze` are copied exactly (T3), against the synthetic stand-in only.
   - Before the Python verify is removed, old and new verify give the same verdict on every planted stand-in case (M-4): a changed byte, a missing file, an extra file, a malformed `sealed.sha256` line, and the order of the verdict and the refusal.
   - One cross test seals or unseals with the Python path and verifies with `studio` on the stand-in, so the two share the `sealed.sha256` format.
   - The new C++ verify has its own C++ tests.
   - The existing check still fails if any converted test or fixture names `out/r6-holdout` or its backup.
   - The fallback (`corpus.py verify`) is not needed unless one of these conditions fails.
2. **Untracked `out/experiments` run folders: not in the CTest check, but required in the certificate check.**
   - The CTest no-peek check stays as it is: tracked files plus `--scan` roots under `tests/` or `specs/`. It never walks `out/`.
   - The registered-run no-peek check at the candidate SHA (section 5.5, certificate B) must also hash the files under `out/experiments`. That check starts at the explicit root `out/experiments`, never at `out/`. It refuses any path that resolves under `out/r6-holdout` or the backup, links and junctions included. It hashes file bytes only and prints only paths and hashes.
   - A mode flag gates this, so a development CTest run never reaches `out/`.
3. **Sources of registered hashes: accepted, with one addition and fail-closed behaviour.**
   - The list: `tests/fixtures/r6/holdout/sealed.sha256`; every file in `tests/fixtures/r6/manifest.json` except its schema file; the recorded-source hashes in `docs/lab/engineering/rounds/round6/results/corpus-census.json`. Add any registered-input sha256 that `scripts/experiments/frozen.json` declares for an entry, if that field exists.
   - Only these list files are read, and no registered file is opened.
   - If a list source is missing or cannot be parsed, or the hash count falls below the count recorded in the spec, the check fails. It never passes on an empty list.
4. **Committed I-class intermediates are always checked. The allow-list covers only copies of D fixtures.**
   - A match with `sealed.sha256` or with a recorded-source hash is always a violation, whatever the allow-list says.
   - A match with a fixture-manifest hash passes only if `tests/r6/r7/no-peek-intermediates.json` lists the file with its entry id, a reason and the manifest path it equals. Such a file is a byte-identical copy of a development fixture, which is not secret.
   - The allow-list starts empty, and each addition is a separate reviewed commit.
5. **Census and critique tests on real local recorded data: acceptable as an optional test.**
   - Every verdict must still be reached by the S/P synthetic corpus, which always runs.
   - The real-data part is its own CTest name. It is skipped when the data is absent (as `governance.r6_corpus_census` and `governance.r6_critique_stored_corpus` are skipped today), so a missing folder never turns a pass into a fail.
   - On real data it compares only what the E13 ruling allows: the number of calls loaded per source, provider and call class, plus file manifest hashes. There is no stop-reason, cap-hit, refusal or malformed tally, and no loader refusal reason.
   - It prints counts and hashes only, never recorded prompt or answer text.
   - It never writes into the recorded folders and never reads the holdout.

### 6.5 Inputs and timing

Converted tests use D, S and P inputs only (section 1.3), never registered mode and never the holdout. Conversions land before the freeze. `freeze --check` and the seal checks pass at the candidate SHA, and every T3 file listed above passes in its converted or retained form.
