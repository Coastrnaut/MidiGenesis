# Removal of the duplicated experiment Python: equivalence log (MG-965)

Status: partial (2026-12-08, feat/mg-965-remove-python from main 7395f3fc7). Done: T001 and T002 (this page), T003-T006
(`governance.r7_experiment_scripts`), T010 (corpus.py retained, unchanged), T011 (no helper copy left; `realise`
variants kept, FR-003), T012 (`governance.r7_thin_wrappers` enforced with named residuals), T015 (hashes below,
`mg_evidence freeze check`: `frozen: OK`), T016 (scripts/experiments/README.md layout section). Parked (lead decision,
reversible, section "Why T007-T009 stay parked"): T007 (smf.py), T008 (validity.py sections), T009 (freeze.py); T013
follows them (MG-965 has deleted no Python yet, so no silent default or raise is mapped).

## Proof gate (T001, FR-004, FR-007)

Pre-removal revision: 89c029fc10dc247c39d55a331f91534296509451 (feat/mg-963-965-wrappers before any MG-965 deletion).
Equivalence report: `Report status: in-progress`, `Path-map commit: 1467907d82f5`; its `Removal gate:` line allows
removal now and records MG-963..965 `pass` only after `complete`.

| Deletion-map row (plan.md) | Owner (ledger) | Outcome here |
|---|---|---|
| smf.py | MG-917 pass | not deleted yet (T007: importers tests/r6/e02, e59, e64 in the slot-5 area) |
| validity.py theory fixtures, version 2, check/manifest/definitions | MG-924..926 pass | not deleted yet (T008: tests/r6/e41, e43, e44 importers) |
| validity.py critique set | MG-927 pass | not deleted yet (T008) |
| validity.py MG-713 paraphrases, MG-716 helpers | MG-928 pass | not deleted yet (T008); e52/analysis.py imports validity (named exemption) |
| freeze.py parser, check, write, registry | MG-914 pass | parked (T009, lead decision: registration-adjacent file) |
| corpus.py census, read, taxonomy | MG-913 pass | kept byte-identical (E48 pin), named exemption in thin_wrappers_retained.txt |
| `clean`, `mde_at`, `one_sided` copies | MG-909 pass | none left in scripts/experiments/eNN/analysis.py (the waves removed them; governance.r7_experiment_scripts guards it) |
| `write` copies | MG-909 pass | e15 (its own probe spec writer) and e48 (beside load_stored) remain as named exemptions |
| `realise` bodies | per-entry waves | not touched (T011, per-entry logs) |

MG-905 (stats re-binding) is pass. Coverage of every method id of validated_methods.json (T019, 2026-12-08): the
MG-963 batch gate 20261209T010437Z on 7f7f389af (.autonomy/evidence/MG-963/20261209T010437Z/test-release.log line 273)
has `governance.r6_stats_parity ... Passed 128.16 sec` (not Not Run: the pass expression `r6_stats_parity: OK`
matched). That test (tests/r6/runner/test_stats_parity.py, run with --studio-core) fails on any validated id without a
parity case (`coverage_report`: "no parity case for validated id ..."), and a planted run without fisher_exact must be
reported, so a pass means all 20 ids are covered: bh_fdr, cluster_bootstrap_ci, cluster_mean_t, cohen_kappa,
exact_binomial, exact_mcnemar, fisher_exact, hodges_lehmann, holm, icc_oneway, kendall_tau_b, mann_whitney_auc,
percentile_bootstrap_ci, permutation_test, rule_of_three, sign_test, spearman, tost, wilcoxon_signed_rank_exact,
wilson_ci. The ids of scripts/experiments/validated_methods.json (sha256
da0f63f09e746ed37dcdcacb4e3c912eb99171f8741ea89cc32e9ee3d3030e36, unchanged) equal stats.VALIDATED_METHODS, the set
the coverage check reads (checked by import, 20 = 20).

T007, T008, T009, T013 and T018 moved to the post-runs Round 8 feature (amendments 001-003; post-experiments sweep
item 6): MG-965 deleted no Python, so there is no silent default or raise to map here.

## Protected files before any edit (T002, FR-011)

Git blob id (line-end independent) and the sha256 of the working-copy bytes on Windows at 89c029fc1:

| File | git blob | sha256 (working copy) |
|---|---|---|
| scripts/experiments/frozen.json | b68ff0de6a85 | c27431acee82095805d8698fff683d438c400212e756379b399cc905e869b1a5 |
| scripts/experiments/multiplicity_registry.json | 85c9754d8aca | 99c3e76da23144a4c1158c10a52e08df09df1058331ff9bc91bb884b3fcad43c |
| scripts/experiments/evidence_registry.json | 41ef1dcaeb68 | 1e668944edc807bc9adf730fd0daf720876196d9a6cf0e004c5091a93b1fc8d8 |
| scripts/experiments/corpus.py | dd629ecf0cbc | 6c82b95877fb8512402597f62653e2211c2cc0792dabc4b1cc5904e9405a4ee6 |
| scripts/experiments/e48/analysis.py | 2ba2404f326f | 6a9721eca7dc3d12abff4439ed8a011176aabd832ab1c26ac268481d995d4c80 |
| e48/analysis.py `load_stored` source (the def through the next top-level def) | - | 59ec20b4b72cb700058b43a21595467aa0d98ea3d942de45cc8d0ad5382d4a55 |
| scripts/experiments/stats.py | 5428e8e36580 | c5d294af11d8e63fd26837daba9cb8c4317b6caf2d889add0c1d4a18de7c0165 |
| scripts/experiments/freeze.py | eac2a9ca5b73 | 3ddfe651b21af599715b6c3122354cc5cc8df2c0b9d911d7c7f48ecfb570a05e |
| scripts/experiments/citations.py | 54800f4d4f79 | 282b4af074430ae72e916c6ebbc3f7f27067182fbc17eba60931e96c9ce5811e |
| scripts/experiments/validated_methods.json | 90d1140dc093 | da0f63f09e746ed37dcdcacb4e3c912eb99171f8741ea89cc32e9ee3d3030e36 |
| docs/lab/round6/experiments-r6.md | 61a10561d499 | d77819aeb7f3e21d3aaa33f4347cc1c1b4532110e4f464f5be3d99eca85f9a4c |
| docs/lab/engineering/rounds/round6/claim-table-rules.md | 10fc857ae98b | 72bacfe03cf5185cfa9eb4af95e970616edb6fa84af9e54ee099ecbb5677086b |
| docs/lab/paper/deviations.md | cf69dd555abd | 92f952c2bac9ecab065fa45e0547ab8ff4585af71dc95294a3143d3b36aa4689 |

`stored_subset` is not a top-level function of e48/analysis.py at this revision (nothing to hash separately; it is
covered by the file hash). None of these files is edited by MG-965's commits so far (T015 recomputes them).

## Why T007-T009 stay parked (2026-12-08, after the MG-976..982 merge)

The entry-test conversions MG-976..982 are merged, but their old harnesses stay on disk (each feature's
evidence/kept-old-files.md, its T030-class deletion task open) until the lead's gate runs the old-side mutation
comparison, and specs/976-mg-976-convert-entry-tests-e02-e06-e17-e29-e59-e43/evidence/mutation-run.cmake copies
`<ROOT>/scripts/experiments` into each case and says "Run before the removal commit (the old .py files must exist)".
So the proof gate of these rows does not hold yet (FR-007: the code stays as a named exemption):

| Row | What still loads it at 7395f3fc7 | Unblocked by |
|---|---|---|
| smf.py (T007) | tests/r6/e02/test_e02.py and tests/r6/e64/test_e64.py (OLD_HARNESS, mutation old side), tests/r6/e02/test_e02_entry.py (`import smf`, registered `research.r7_equiv_e02`), tests/r6/e01/test_e01_entry.py (T031 old-behaviour print) | the MG-976/977/978 T030-class deletions after the old-side mutation runs; then test_e02_entry.py's one `smf.read` moves to `studio smf dump` or the wave-2 oracle export |
| validity.py sections (T008) | the registered `governance.r6_theory_definitions_frozen`, `r6_theory_fixtures_manifest`, `r6_theory_definitions_v2`, `r6_critique_validation_set`, `r6_paraphrase_set`, `r6_paraphrase_targets`, `r6_paraphrase_typology`, `r6_brief_robustness_selftest` (all `python -I validity.py ... --self-test`), e51/e52 analysis (named exemptions) and the kept old harnesses of e41, e43, e44 | converting those registrations to the `studio theory fixtures`/critique/paraphrase commands with the same names and pass lines, and the MG-978/982 old-side mutation runs |
| freeze.py (T009) | a protected file of FR-011 (hash below, must not change), imported by run_experiment.py, studio.py, evidence.py, corpus.py (byte-identical E48 pin) and about 35 test files, and the subprocess script of the converted runner harness (MG-972, lead rule T4) | a lead decision: the protected-file hash and the slimming cannot both hold |

`governance.r7_thin_wrappers` names freeze.py, validity.py, run_experiment.py and studio.py as residuals with these
reasons (tests/governance/r7/thin_wrappers_retained.txt); smf.py has no logic site of that check's categories.

## Protected files after the MG-965 changes (T015, FR-011, FR-012)

Recomputed at 00bc5ba85 (feat/mg-965-remove-python): every git blob id and working-copy sha256 of the T002 table is
equal, except docs/lab/paper/deviations.md (blob bd6cb0970e2e, sha256
db9316cc973f3f6202bf95a47d22f553cc80ff5d412b2c652bc7f73448f9286a), which main changed in eb617db13 (research, X38
funding source, owner-approved) after 89c029fc1; MG-965's diff against main touches 0 bytes of it or of any other
protected file. e48 `load_stored` (the def through the next top-level def, LF line ends) still hashes to
59ec20b4b72cb700058b43a21595467aa0d98ea3d942de45cc8d0ad5382d4a55. `mg_evidence freeze check --root .` (Release build of
this branch): exit 0, `frozen: OK`.
