# Removal of the duplicated experiment Python: equivalence log (MG-965)

Status: partial (2026-12-08, feat/mg-963-965-wrappers). Done: T001 and T002 (this page), T003-T006
(`governance.r7_experiment_scripts`), T010 (corpus.py retained, unchanged), T016 (scripts/experiments/README.md layout
section). Open, with the reason: T007 (smf.py), T008 (validity.py sections) and T011 (`realise` bodies) need the
importers in tests/r6/eNN converted in the same commit, which is the slot-5 entry agent's area; T009 (freeze.py) is
parked for a lead decision because freeze.py is in the registration diff of MG-963/964 (left byte-identical) and its
`check`/`write` importers include tests/r6/eNN files; T012 (thin_wrappers enforce) waits on T007-T009, since the
remaining smf.py, validity.py and freeze.py logic sites would fail in enforce mode; T013-T015 and T017 follow the
deletions (T014 and T017 are test runs: the lead's batch gate).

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

MG-905 (stats re-binding) is pass; whether `governance.r6_stats_parity` covers every method id of
validated_methods.json is read from the batch gate's log (no agent test run).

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
