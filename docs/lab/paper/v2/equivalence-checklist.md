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

## 2. Per entry

Kind and primary status are as frozen. The 17 primaries are E02 E03 E04 E05 E06 E08 E10 E17 E29 E31 E32 E43 E47 E50 E52 E59 E63. "Inputs" names the allowed classes from 1.3. The pinned behaviours each need their own test in the new code.

| Entry | Kind | Primary | Python lines | Methods to port (R6-127) | Inputs | Pinned behaviours (source) |
|---|---|---|---|---|---|---|
| E01 | check | | 216 | none | D, I (R6-004 note hashes) | identity census across runs and the two configurations (entry) |
| E02 | contrast | yes | 616 | wilcoxon exact, Hodges-Lehmann, percentile bootstrap, TOST, Mann-Whitney AUC | D, I (recorded plans: ablated plan text and realised-note hashes only) | ablation kinds as registered; FOLLOW HARMONY not ablated (readiness row); notes-only segmentation equal to `scripts/r6/e02/segment_notes.py` as named in the entry |
| E03 | contrast | yes | 294 | Spearman, wilcoxon exact, percentile bootstrap, permutation, Holm | D (non-R6-004 ENERGY fixtures, MG-894), S | ENERGY tests on non-R6-004 fixtures (deviation-log row 38) |
| E04 | contrast | yes | 294 | cluster mean t, Wilson, cluster bootstrap, Mann-Whitney AUC, Holm | D, P | 2 refused plantings excluded from the primary, counted as misses in the sensitivity (pre-run row 2026-12-05) |
| E05 | contrast | yes | 249 | exact binomial, Wilson | S | class list and item generator as registered |
| E06 | contrast | yes | 558 | exact binomial, Wilson | S, P | lock-case geometry; CLI and MCP principals both exercised; refusal classes |
| E07 | check | | 242 | none | D, I | export roundtrip census |
| E08 | contrast | yes | 261 | exact binomial, Wilson, rule of three | S | kill points as registered; no-resend on recovery |
| E09 | check | | 141 | ICC, cluster bootstrap | S | seed list handling |
| E10 | contrast | yes | 232 | wilcoxon exact, Hodges-Lehmann, percentile bootstrap, exact McNemar, Holm | D, I | random-search arm budget equality |
| E11 | census | | 168 | none | S | four rankers over each pool |
| E13 | census | | 196 | none | I (recorded calls: loader census counts only) | `scripts/r6/corpus/loader.py` behaviour as named in the entry |
| E14 | check | | 244 | none | S | the 21 fault cells plus the 10-repeat determinism check |
| E15 | check | | 296 | none | D | C16 poller retry ordering: every retry finishes before the CLI starts; attempt count in the log (C16 ruling) |
| E17 | contrast | yes | 539 | wilcoxon exact, Hodges-Lehmann, percentile bootstrap, TOST, Holm | D (31 dev passages), I (R6-004 seam rows) | `--seed S` on every call; `realisation_ok`; `notes_sha256_mismatch` refusal; `mg766_differs` None when `transition_counts` is absent (C14); sep/1 scope fields (MG-890); TRANSITION-track variants exploratory (pre-run rows) |
| E26 | check | | 259 | none | D | the list of differing content files per entry (feeds M-3) |
| E29 | contrast | yes | 488 | wilcoxon exact, Hodges-Lehmann, percentile bootstrap, exact McNemar, Holm | D, S | seed-sensitivity census before the arms; ties reported; anytime AUC trace |
| E31 | contrast | yes | 299 | wilcoxon exact, Hodges-Lehmann, percentile bootstrap, TOST, Holm | S | arms B and C identical by construction, giving not_estimable (deviation-log row) |
| E32 | contrast | yes | 364 | cluster mean t, Wilson, exact McNemar, wilcoxon exact, Hodges-Lehmann, Mann-Whitney | D (fold structure), P | the threshold frozen on one fold and tested on the other (E04 folds) |
| E34 | by_construction | | 156 | none | S | 240 planted cases plus benign twins per mock arm |
| E35 | by_construction | | 153 | Wilson, rule of three | S | 200 inputs per tool from the seeded generator, both paths |
| E36 | by_construction | | 204 | none | S | role x script cases plus benign cases |
| E39 | census | | 236 | percentile bootstrap, cluster bootstrap, wilcoxon exact, sign test, permutation | S (planted MG-714 tests) | reads each source's `raw.json` (`mg.multiverse.raw/1`) with its sha in `raw_tables`; the 216-or-512 specification rule; 8-of-17 coverage (C13 mapping) |
| E41 | check | | 154 | rule of three | S (1,000 generated cases per relation), I | relation instances as registered |
| E42 | check | | 189 | cluster bootstrap | I (paraphrase parse records only) | agreement unit = brief |
| E43 | contrast | yes | 368 | wilcoxon exact, Hodges-Lehmann, percentile bootstrap, Spearman, Mann-Whitney | D, P (levels on non-holdout songs) | stratum M regenerated against the v1 frozen manifest, giving `level_set_mismatch`; the v1 level-set paths; stratum H never run before the holdout is unsealed |
| E44 | census | | 273 | Spearman, cluster bootstrap | D, I (R6-004 realisation hashes) | the four families from the MG-897 contract; 480 rows in 24 clusters; default output byte-identical; kept-declared cells counted |
| E46 | census | | 157 | none | D | timing grid structure (timings themselves are not compared) |
| E47 | contrast | yes | 200 | wilcoxon exact, Hodges-Lehmann, percentile bootstrap, Wilson, exact binomial | D, P (faults planted on non-R6-004 songs) | random-locator baseline |
| E48 | check | | 288 | none | S | statement splitter and labels |
| E49 | check | | 208 | none | S (reduced n) | mutant classes |
| E50 | contrast | yes | 247 | cluster mean t, cluster bootstrap, exact McNemar, Holm | S | four arms paired by item; mechanical repairer |
| E51 | check | | 289 | Wilson, cluster bootstrap, Cohen kappa | D (dev split) | the 2 known dev-label defects listed (FR-018, L14) |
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

### 5.3 Record identity

The path map lists, before the group merges, every manifest or journal field whose value changes only because the code moved (script hashes, tool version, executable identity). Only those fields may differ in O2, O6 and O8. Any other difference is "different" under section 4, and the group is returned before merge.

### 5.4 What stays out

- Test harnesses (Python) are not checked here. Their results feed the tests above.
- The independence rules I1-I3 of `docs/lab/round7/inventory-review.md` apply unchanged to any generator that moves along with these groups.
