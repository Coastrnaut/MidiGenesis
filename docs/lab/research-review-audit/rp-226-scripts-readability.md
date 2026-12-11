# RP-226 Readability audit of scripts/experiments (findings for MG-1170, B14)

Research, 2026-12-10 (EST). Audit commit: `research/paper` f0f2188cb. Findings only: research edited nothing under
`scripts/`, `tools/`, `src/` or `tests/`. Spec: `specs/rp-226-readability-audit-scripts-experiments/spec.md`.

**Ledger acceptance (verbatim)**: "Findings table per file with line refs, proposed change and an equivalence test;
handed to engineering as input to MG-1170 (B14)".

**Owner basis** (O-18:11, PM relay 2026-12-10): "the repo needs to be easier to read and understand, it shouldnt expect
an understanding of regex to understand, it should only require english and basic programming skills".

## 1. Method

- **Files**: every file listed by `git ls-files scripts/experiments` that ends in `.py`: **53 files, 18,142 lines**
  (lines counted as newline characters, the same as `wc -l`). The 11 JSON files and the README are out of scope.
- **Scan**: each file was parsed into its Python syntax tree (read only, with `python -I`, from a throwaway script kept
  outside the repository, as CLAUDE.md allows no new repository Python here). Counted per file:
  - **regex sites**: every call to Python's regular-expression module (compile, search, match, fullmatch, sub,
    findall, finditer, escape), with its line;
  - **long functions**: functions longer than 50 lines (about one screen);
  - **branchy functions**: functions with 15 or more decision points (each if, loop, try, and/or, conditional
    expression and comprehension clause counts one);
  - **hidden logic**: things a reader cannot see from the file itself: imports of sibling modules for their logic,
    dynamic imports (`importlib`), calls into native code (`ctypes`), child processes, process pools, optional imports of
    files that are not in the repository, and catch-all `except` blocks.
- **Reading**: every flagged site in the non-step files was read and described below in words. Patterns are not
  reproduced; each is described by what it looks for.
- **"No importer"** (dead code): a fixed-string search (`git grep -F`) of tracked files outside `docs/` and `specs/`
  finds no `import <module>` or `from <module>` and no command line naming the file.
- **Retention rules** come from `tests/governance/r7/thin_wrappers_retained.txt` (MG-961) and the CLAUDE.md Python
  exceptions at the audit commit. A rule decides when a change can land, not whether the finding is listed.

## 2. Legend

**Retention rule (column "Retention")**

| Id | Rule (source) | Ends when |
|---|---|---|
| R1 | Per-entry step scripts `eNN/analysis.py` stay Python (thin_wrappers_retained line 5; CLAUDE.md: each experiment a short plain script of steps) | never as a file; their logic moves per entry in migration groups |
| R2 | `theory_reference/` is the independent theory reference (CLAUDE.md; inventory review I2) | stays Python by design (independence from the C++ it checks) |
| R3 | `citations.py` stays Python (owner Q5, CLAUDE.md) | owner decision |
| R4 | `stats.py` is the parity oracle (owner Q1 option A, MG-965 FR-006) | `governance.r6_stats_parity` covers every method and a separate owner decision |
| R5 | `studio.py` MG-965 named residual: the generated client and its recording helpers | the post-runs Round 8 feature (MG-965 amendment 003) |
| R6 | `evidence.py` kept region (lines 210-1863): build-freeze without `--check-only`, release pins, results self-test and test, validity test, and names imported by e26 and its tests | those forms and importers move (MG-965 or Round 8) |
| R7 | `corpus.py` byte-identical (E48 pin, MG-965 FR-011) | the E48 pin is released |
| R8 | `freeze.py` protected file (FR-011; old side of the MG-976..982 mutation runs) | the lead lifts the park on T009 |
| R9 | `validity.py` MG-965 residual (T008 open): theory, critique, paraphrase and robustness registrations, e51/e52 and old harnesses still run it | those registrations are converted and MG-976..982 old-side runs are done |
| R10 | `run_experiment.py` runner run as a subprocess (MG-972 comment) | the post-runs Round 8 feature (MG-965 amendment 003) |
| none | no rule names the file | now |

**Change kind (column "Change")**

| Id | Change | Equivalence test kind |
|---|---|---|
| A | Remove code no one runs | Removal: no importer (section 1) on the removal commit; `governance.r7_thin_wrappers` and the governance/docs suite give the same results before and after |
| B | Replace a regex with plain string steps (split, strip, startswith, character checks) | Plain-string rewrite: the file's existing CTest, plus a planted-string table (normal, edge and malformed inputs) giving the same results with old and new code |
| C | Move logic to an existing C++ command (`studio ...` or `mg_evidence ...`) and call it | Move to C++: outputs byte-identical on dev, synthetic and planted inputs; the old side loaded from a git export of the old revision (as `tests/r6/runner/oracle_runner.py` does), never from the slimmed file |
| D | Split a branchy step function into named steps, or move its counting into `mg_evidence entry analyze` | Move to C++ (when moved) or the entry's own `research.r6_eNN` test with byte-identical `steps.json` and result files on dev inputs |
| E | Replace an optional hidden import with an explicit input file named on the command line | The entry's test with the input file present and absent; `steps.json` byte-identical to the old run in both cases |
| F | No move (the file is kept in Python on purpose); only optional readability notes | none needed unless a note is taken up; then B |

## 3. Findings table (one row per file)

Line numbers are at f0f2188cb. "0" means nothing found of that kind.

| File | Lines | Regex sites | Long functions (lines) | Branchy functions (points) | Hidden logic | Retention | Change |
|---|---:|---|---|---|---|---|---|
| `scripts/experiments/citations.py` | 493 | 11 calls (l. 212, 235, 273, 274, 276, 277, 278, 282, 288, 293, 294) | recount l.165 (65); keys_check l.310 (61) | recount l.165 (34); cache_hashes l.242 (18); keys_check l.310 (40); write_md l.379 (19); run l.431 (15) | see detail | R3 | see detail |
| `scripts/experiments/corpus.py` | 1126 | 18 calls (l. 432, 433, 458, 489, 543, 571, 572, 573, 760, 761, 762, 808, 826, 840, 842, 848, 886) | taxonomy l.920 (81); census l.338 (56) | holdout_verify l.692 (18); p1_records l.823 (24); attempts_of l.859 (19); taxonomy l.920 (28); read_calls l.148 (18); read_mg642_song l.232 (16); read l.285 (18); census l.338 (18) | see detail | R7 | see detail |
| `scripts/experiments/e01/analysis.py` | 113 | 0 | 0 | 0 | none | R1 | none |
| `scripts/experiments/e02/analysis.py` | 119 | 2 calls (l. 25, 53) | 0 | 0 | imports corpus.py | R1 | C, B |
| `scripts/experiments/e03/analysis.py` | 107 | 0 | 0 | 0 | none | R1 | none |
| `scripts/experiments/e04/analysis.py` | 90 | 0 | 0 | 0 | imports corpus.py | R1 | C |
| `scripts/experiments/e05/analysis.py` | 70 | 0 | 0 | 0 | none | R1 | none |
| `scripts/experiments/e06/analysis.py` | 118 | 0 | 0 | 0 | none | R1 | none |
| `scripts/experiments/e07/analysis.py` | 106 | 0 | 0 | 0 | imports corpus.py | R1 | C |
| `scripts/experiments/e08/analysis.py` | 119 | 0 | 0 | 0 | none | R1 | none |
| `scripts/experiments/e09/analysis.py` | 63 | 0 | 0 | 0 | none | R1 | none |
| `scripts/experiments/e10/analysis.py` | 78 | 0 | 0 | analyze l.41 (20) | none | R1 | D |
| `scripts/experiments/e11/analysis.py` | 69 | 0 | 0 | 0 | optional untracked paper_figures import (l.18-21) | R1 | E |
| `scripts/experiments/e13/analysis.py` | 58 | 0 | 0 | 0 | imports corpus.py; optional untracked paper_figures import (l.21-24) | R1 | C, E |
| `scripts/experiments/e14/analysis.py` | 68 | 0 | 0 | 0 | none | R1 | none |
| `scripts/experiments/e15/analysis.py` | 55 | 0 | 0 | 0 | none | R1 | none |
| `scripts/experiments/e17/analysis.py` | 69 | 0 | 0 | 0 | none | R1 | none |
| `scripts/experiments/e26/analysis.py` | 99 | 0 | 0 | 0 | imports evidence.py internals | R1 | C |
| `scripts/experiments/e29/analysis.py` | 120 | 0 | 0 | run_arm l.14 (19); analyze l.83 (17) | imports corpus.py | R1 | C, D |
| `scripts/experiments/e31/analysis.py` | 119 | 2 calls (l. 26, 27) | 0 | 0 | none | R1 | B |
| `scripts/experiments/e32/analysis.py` | 105 | 0 | 0 | 0 | none | R1 | none |
| `scripts/experiments/e34/analysis.py` | 50 | 0 | 0 | 0 | none | R1 | none |
| `scripts/experiments/e35/analysis.py` | 50 | 0 | 0 | 0 | none | R1 | none |
| `scripts/experiments/e36/analysis.py` | 50 | 0 | 0 | 0 | none | R1 | none |
| `scripts/experiments/e39/analysis.py` | 50 | 0 | 0 | 0 | none | R1 | none |
| `scripts/experiments/e41/analysis.py` | 55 | 0 | 0 | 0 | none | R1 | none |
| `scripts/experiments/e42/analysis.py` | 95 | 0 | 0 | 0 | none | R1 | none |
| `scripts/experiments/e43/analysis.py` | 81 | 0 | 0 | 0 | imports corpus.py | R1 | C |
| `scripts/experiments/e44/analysis.py` | 88 | 0 | 0 | 0 | imports corpus.py | R1 | C |
| `scripts/experiments/e46/analysis.py` | 56 | 0 | 0 | 0 | none | R1 | none |
| `scripts/experiments/e47/analysis.py` | 58 | 0 | 0 | 0 | none | R1 | none |
| `scripts/experiments/e48/analysis.py` | 95 | 0 | 0 | 0 | path insert, imports corpus.py and an untracked stored_subset, catch-all except (l.38-46) | R1 | C, E |
| `scripts/experiments/e49/analysis.py` | 92 | 0 | 0 | 0 | none | R1 | none |
| `scripts/experiments/e50/analysis.py` | 87 | 0 | 0 | 0 | none | R1 | none |
| `scripts/experiments/e51/analysis.py` | 103 | 0 | 0 | 0 | imports validity.py; dynamic import of theory_reference (l.27-29) | R1 | C |
| `scripts/experiments/e52/analysis.py` | 108 | 0 | 0 | analyze l.72 (16) | imports validity.py internals; dynamic import of theory_reference (l.33-35) | R1 | C, D |
| `scripts/experiments/e56/analysis.py` | 74 | 0 | 0 | 0 | imports corpus.py | R1 | C |
| `scripts/experiments/e57/analysis.py` | 119 | 0 | 0 | analyze l.74 (16) | imports corpus.py | R1 | C, D |
| `scripts/experiments/e58/analysis.py` | 76 | 0 | 0 | 0 | imports corpus.py | R1 | C |
| `scripts/experiments/e59/analysis.py` | 110 | 0 | 0 | 0 | imports corpus.py | R1 | C |
| `scripts/experiments/e60/analysis.py` | 82 | 0 | 0 | 0 | none | R1 | none |
| `scripts/experiments/e63/analysis.py` | 120 | 1 calls (l. 14) | 0 | 0 | imports corpus.py | R1 | C, B |
| `scripts/experiments/e64/analysis.py` | 106 | 0 | 0 | 0 | none | R1 | none |
| `scripts/experiments/e65/analysis.py` | 73 | 0 | 0 | 0 | none | R1 | none |
| `scripts/experiments/evidence.py` | 1867 | 8 calls (l. 63, 282, 283, 288, 328, 329, 380, 382) | kept_main l.143 (64); results_self_test l.659 (75); validity_fold l.1057 (64); validity_summary_md l.1145 (57); validity_self_test l.1294 (98); freeze_build l.1694 (62) | route l.104 (16); kept_main l.143 (25); results_build l.533 (21); results_self_test l.659 (21); cleanroom_build l.853 (20); fold_e43 l.1004 (21); validity_fold l.1057 (39); validity_summary_md l.1145 (29); validity_check l.1230 (24); validity_self_test l.1294 (21); freeze_build l.1694 (21) | see detail | R6 | see detail |
| `scripts/experiments/freeze.py` | 383 | 13 calls (l. 52, 53, 54, 59, 60, 61, 62, 66, 69, 70, 86, 121) | 0 | result_p_problems l.247 (21); write_registry l.328 (21) | see detail | R8 | see detail |
| `scripts/experiments/run_experiment.py` | 1315 | 7 calls (l. 503, 980, 981, 982, 983, 984, 1307) | endpoint_rows l.199 (55); poll_process l.365 (80); find_evidence l.1198 (51); studio l.563 (59) | endpoint_rows l.199 (17); lsof_rows l.297 (16); bound_rows l.329 (16); poll_process l.365 (20); call_log_difference l.958 (16); wording_problems l.988 (15); find_evidence l.1198 (21); studio l.563 (28); evidence l.661 (25); mcp l.767 (23) | see detail | R10 | see detail |
| `scripts/experiments/smf.py` | 149 | 0 | 0 | read l.23 (18) | see detail | none | see detail |
| `scripts/experiments/stats.py` | 2348 | 2 calls (l. 1032, 1260) | size_entry l.1036 (65); validate_multiverse l.1254 (51); analyse_specification l.1345 (62); multiverse_main l.1552 (69); mtmm l.1843 (62) | wilcoxon_signed_rank l.167 (16); bca_ci l.454 (20); size_entry l.1036 (20); validate_multiverse l.1254 (39); analyse_specification l.1345 (26); specification_curve l.1465 (19); multiverse_main l.1552 (24); monotonicity l.1671 (17); correlation_matrix l.1709 (27); jacobi_eigenvalues l.1742 (16); mtmm l.1843 (35) | see detail | R4 | see detail |
| `scripts/experiments/studio.py` | 1468 | 17 calls (l. 48, 54, 55, 56, 57, 368, 379, 499, 552, 554, 563, 607, 689) | 0 | run_child l.256 (18); check_value l.364 (17); studio_request l.471 (15); call l.591 (20) | see detail | R5 | see detail |
| `scripts/experiments/theory_reference/test_theory_reference.py` | 739 | 5 calls (l. 600, 632, 636, 637) | v2_cases l.315 (87); selftest l.434 (65); dev_passage l.557 (64) | schema_problems l.184 (17); v2_cases l.315 (21); selftest l.434 (19); dev_passage l.557 (20) | dynamic import of theory_reference.py; child process | R2 | F |
| `scripts/experiments/theory_reference/theory_reference.py` | 785 | 0 | load_passage l.118 (65) | load_passage l.118 (24); check_tendency_tones_v2 l.458 (21); check_tendency_tones l.503 (24); classify_cadence l.555 (20); version_2_result l.717 (18) | none | R2 | F |
| `scripts/experiments/validity.py` | 3846 | 35 calls (l. 2567, 2572, 2586, 2596, 2598, 2609, 2614, 2622, 2623, 2627, 2639, 2641, 2646, 2672, 2680, 2683, 2685, 2702, 2835, 2838, 2959, 2965, 2981, 2993, 3126, 3334, 3441, 3450) | detect l.210 (111); step_events l.403 (78); make_plant l.691 (340); build_key_passage l.1202 (87); make_item l.1449 (58); worked_examples l.1562 (105); self_test_check l.1902 (73); v2_problems l.2413 (54); crit_capture l.2947 (76); crit_statement_problems l.3205 (64); main l.3787 (56) | detect l.210 (82); step_events l.403 (54); voicings l.486 (19); candidates l.525 (23); base_passage l.611 (16); make_plant l.691 (142); build_key_passage l.1202 (32); mgl_text l.1340 (15); plan_split l.1395 (27); make_item l.1449 (15); worked_examples l.1562 (19); count_problems l.1688 (15); label_problems l.1720 (22); key_label_problems l.1761 (31); check l.1864 (19); definitions_problems l.1982 (15); relabelled l.2156 (16); v2_problems l.2413 (36); check_v2 l.2469 (19); paraphrase_main l.2867 (17); crit_capture l.2947 (30); crit_generate l.3042 (15); crit_one l.3089 (16); crit_statement_problems l.3205 (52); crit_check l.3320 (15); robust_run l.3660 (17) | see detail | R9 | see detail |
| **Total (53 files)** | **18142** | | | | | | |

## 4. Detail per flagged file

### 4.1 Files outside the step scripts

**`smf.py`** (150 lines; retention none; change **A**)
- Finding: no importer. A fixed-string search for `import smf` and `from smf` over `scripts/` and `tests/` finds
  nothing; MIDI reading and writing moved to `studio smf dump|diff|write` (MG-917, `docs/cli/README.md` rows 399-401).
  `read` (l.23, 18 decision points) is the only branchy part.
- Proposed change: delete the file; update the two prose readers (`scripts/experiments/README.md` row "smf.py" and its
  mention in the e02 row; `docs/cli/README.md` says "as smf.py reads them").
- Equivalence test: removal kind (A). Readers listed above re-pointed in the same change.

**`freeze.py`** (384 lines; R8; change **C** after the park is lifted)
- Regex sites (13 calls, l.52-121): reading the experiments index rows (entry id plus a 64-hex hash), the bold "field:
  value" lines, the shapes of entry ids and claim-family ids, words that name a p-value or an adjusted value, the
  catalog arm label, the registered p-value keys, the margin number after the word "margin", "n/a" or "not applicable",
  the "## Exx" headings, and a whole-word search of a configuration name in the build field.
- Branchy: `result_p_problems` l.247 (21), `write_registry` l.328 (21).
- Hidden logic: `no_error_dialogs` (l.30-38) changes the Windows error mode **at import**, so every module that imports
  `freeze` (runner, evidence, studio, corpus, validity, test helpers) gets it silently.
- Proposed change: the parser, check, write and registry are already in `mg_evidence freeze` (MG-914); once R8 ends,
  callers use it and `freeze.py` keeps only the byte-identical constants. The import-time error mode moves to an
  explicit call in each entry point (or to the C++ launchers, which already set it).
- Equivalence test: C, with `frozen.json` and `multiplicity_registry.json` written byte-identical by old and new on dev
  and planted entry lists (the existing freeze governance tests plus planted index rows).

**`corpus.py`** (1,127 lines; R7; change **C** after the E48 pin)
- Regex sites (18 calls): key and metre phrases in brief text (l.432-433), a whole-word hint search (l.458), a key
  label shape (l.489), evidence-folder path detection (l.543), holdout list lines (l.571-572; hash and file shape only),
  diagnostic codes in lint and compiler output (l.573, 760-762, 808), dates and repair counts in P1 result headings
  (l.826-848), and refused-turn file names (l.886).
- Long or branchy: `census` l.338 (56 lines), `taxonomy` l.920 (81 lines, 28 points), `p1_records` l.823 (24 points),
  `read_calls` l.148, `read_mg642_song` l.232, `read` l.285, `holdout_verify` l.692, `attempts_of` l.859.
- Hidden logic: git and `mgl validate` child processes (l.629, 674); 12 step scripts import it for `load`,
  `iter_records`, `brief_targets`, `missing_local_sources` and `TUNING_SIDECAR` (section 4.2).
- Proposed change: census, read and taxonomy are already `studio corpus` (MG-913). Add the four helper forms the step
  scripts still use as `studio corpus` subcommands (new), switch the 12 step scripts to them, then delete `corpus.py`
  when the E48 pin is released.
- Equivalence test: C, byte-identical `steps.json` and result files of the 12 entries on dev inputs, plus planted
  brief texts for the key and metre readers.

**`stats.py`** (2,349 lines; R4; change **F** now, **A** later)
- Regex sites (2): `_num` l.1031-1033 reads a number from an entry's "Units, sample size and power" text; l.1260 checks
  a declaration field is a plain identifier.
- Long or branchy: 5 long, 11 branchy (table), largest `multiverse_main` l.1552 (69 lines), `mtmm` l.1843 (62 lines,
  35 points), `validate_multiverse` l.1254 (39 points).
- Hidden logic: imports `freeze` inside `size_entry` (l.1130, so the import-time error mode applies); a process pool
  in `run_simulation` (l.2209-2215).
- Proposed change: none while it is the parity oracle. When `governance.r6_stats_parity` covers every method and the
  owner decides, delete it (`studio stats`, MG-903/909, already does the work).
- Equivalence test: `governance.r6_stats_parity` over every method (the parity test is the equivalence test).

**`validity.py`** (3,847 lines; R9; change **A** for moved sections, **C** for the rest)
- Regex sites (35 calls): almost all in the paraphrase block l.2567-2702 (number words, key names, tempo phrases in
  BPM, bar-length phrases, sentence openers, synonym swaps, token counts), plus README line checks (l.2835-2838), the
  Qt folder in a CMake cache (l.2959), drive-letter paths (l.2965), "N bars measured" (l.2981), statement ids in a diff
  line (l.3334), key labels (l.3441) and label normalising (l.3450).
- Long or branchy: 11 long and 26 branchy functions; the largest are `make_plant` l.691 (340 lines, 142 points) and
  `detect` l.210 (111 lines, 82 points).
- Hidden logic: process pools (l.1524, 1555); child processes for `studio analyze` and git (l.2962-2973, 3291, 3595);
  imported by e51 and e52 for internals.
- Proposed change: generation and checks already exist as `studio theory` and `studio validity` (MG-924..928;
  paraphrase in `src/cli/studio_validity_sets.cpp`). Convert the remaining CTest registrations and e51/e52 to those
  commands, then delete the moved sections (A); any section with no C++ form gets one (C, new).
- Equivalence test: C, with `tests/r6/theory/fixtures/manifest.json`, the critique validation-set manifest and the
  paraphrase set written byte-identical by old and new.

**`evidence.py`** (1,868 lines; R6 for l.210-1863; change **C**)
- Regex sites (8): the experiments index row (l.63, outside the kept region, in the forwarding part), timestamp and
  absolute-path detection (l.282-288), the job-runner desktop messages (l.328-329), compiler runtime flags (l.380-382).
- Long or branchy: `kept_main` l.143, `results_self_test` l.659, `validity_fold` l.1057 (39 points),
  `validity_summary_md` l.1145, `validity_self_test` l.1294 (98 lines), `freeze_build` l.1694; 11 branchy in all.
- Hidden logic: imports `run_experiment` internals (l.55-57); native calls for OS and file versions (l.337-358,
  l.1453-1455); git and build child processes (l.826, 974, 1469, 1673); a thread pool (l.34).
- Proposed change: the forwarded forms already run in `mg_evidence` (MG-964). Move the kept forms to the existing
  `mg_evidence build`, `release`, `results` and `cards` commands, and the e26 helpers to `mg_evidence cleanroom`; then
  the file is only the forwarding table, and the index-row regex (l.63) goes with the forms that use it.
- Equivalence test: C, with `release-manifest.json`, the results registry and the cards written byte-identical by old
  and new; the e26 test with the same `steps.json`.

**`run_experiment.py`** (1,316 lines; R10; change **C**)
- Regex sites (7): a file-name cleaner (l.503), the null-result wording guard (l.980-984), the entry id shape (l.1307).
- Long or branchy: `endpoint_rows` l.199, `poll_process` l.365 (80 lines), `studio` l.563, `find_evidence` l.1198;
  10 branchy.
- Hidden logic: native network-table calls and `lsof` parsing for the zero-outbound check (l.199-364); 12 child-process
  sites; dynamic import of each entry's `analysis.py` (l.1158-1159, by design).
- Proposed change: the endpoint polling has a C++ home in `tools/evidence/poll`; the wording guard duplicates
  `mg_evidence result wording`; the runner core already forwards to `mg_evidence run` (MG-963). Move the remaining
  logic sites there and keep only the step-script loader.
- Equivalence test: C, with the runner's governance tests (`governance.r6_runner_*`) and byte-identical result folders
  on dev entries; planted result texts for the wording guard.

**`studio.py`** (1,469 lines; R5; change **C**)
- Regex sites (17 calls): session-name shape (l.48), secret-like text and options (l.54-57), integer and digit checks
  (l.368, 499), the catalog's own parameter patterns (l.379, data-driven), run-id shapes (l.552-554), the offline
  provider forms (l.563), an error-message field (l.607), a function-name cleaner for generated code (l.689).
- Branchy: `run_child` l.256, `check_value` l.364, `studio_request` l.471, `call` l.591.
- Hidden logic: child processes (l.274, 714, 1433); a generated code region (the api wrappers).
- Proposed change: the op verbs already run in `mg_evidence op` (MG-963) and secret detection exists in
  `tools/evidence/secret.cpp`. Let the client ask `mg_evidence op` for the request check and the secret check, and keep
  only the generated wrappers (which stay readable: one call per command).
- Equivalence test: C, with `cli.r6_studio_client_cli_parity`, `governance.r6_operator_transcript_redaction` and a
  planted secret-string table.

**`citations.py`** (494 lines; R3; change **F**, optional **B**)
- Regex sites (11): DOI and arXiv identifiers, citation groups and keys, LaTeX cite commands, BibTeX entries and fields,
  DOI and arXiv normalising, the "counted links" line, a drive-letter check.
- Long or branchy: `recount` l.165 (65 lines, 34 points), `keys_check` l.310 (61 lines, 40 points).
- Hidden logic: loads the paper's counting rule file by path and runs it (l.120-131).
- Proposed change: kept in Python by the owner. Optional: split `recount` and `keys_check` into named steps; replace
  the line and drive-letter checks (l.212, 235) with plain string steps. The identifier patterns are best left with a
  one-line English comment each.
- Equivalence test: B, with `governance.r6_citations*` and planted citation strings.

**`theory_reference/theory_reference.py`** (786 lines) and **`theory_reference/test_theory_reference.py`** (740 lines)
(R2; change **F**)
- Regex sites: none in the reference; 5 in the test (label number l.600, three source checks l.632-637 that no other
  experiment file is imported, no path escape, no network import).
- Long or branchy: `load_passage` l.118 (65 lines, 24 points); in the test `v2_cases` l.315 (87 lines), `selftest`
  l.434, `dev_passage` l.557.
- Hidden logic: the test loads the reference by path and runs it as a child (l.25-26, 214), on purpose.
- Proposed change: none. The reference must stay independent of the C++ it checks (oracle independence), so no C++
  move. Optional: the label-number read (l.600) as a plain split.
- Equivalence test: none needed; B if the optional change is taken.

### 4.2 Step scripts `eNN/analysis.py` (R1)

All 42 step scripts are 51-121 lines (the R1 target of about 50-120). 23 have no finding. The rest:

- **Regex (change B)**: `e02` l.25 strips trailing digits and spaces from section names, l.53 replaces unsafe file-name
  characters; `e31` l.26-27 reads the KEY and TEMPO lines of a song; `e63` l.14 reads a key value. Each is a plain
  split or a character loop.
- **corpus.py imports (change C)**: `e02` (l.38-52), `e04` (l.67), `e07` (l.56-61), `e13` (l.47), `e29` (l.60-73), `e43`
  (l.36-43), `e44` (l.40-45), `e56` (l.49), `e57` (l.44-84), `e58` (l.55), `e59` (l.49-58), `e63` (l.33-101). They call
  `corpus.load`, `iter_records`, `brief_targets` or `missing_local_sources`; switch to `studio corpus` forms (see
  `corpus.py`).
- **Branchy step functions (change D)**: `e10` `analyze` l.41 (20 points), `e29` `run_arm` l.14 (19) and `analyze` l.83
  (17), `e52` `analyze` l.72 (16), `e57` `analyze` l.74 (16). Split into named steps or move the counting into
  `mg_evidence entry analyze` (which already exists per entry).
- **Hidden imports (change E or C)**: `e11` l.18-21 and `e13` l.21-24 import an optional `paper_figures.py` that is not
  in the repository, so a reader cannot tell what figures were used (E: an explicit `--figures FILE`); `e48` l.38-46
  adds paths, imports `corpus` and an untracked `stored_subset`, and catches every error (E, and name the error kinds
  it expects); `e26` imports `evidence` internals (l.26-61; C: `mg_evidence cleanroom`); `e51` l.27-29 and `e52`
  l.33-35 load `theory_reference.py` by path and use `validity` internals (C: `studio theory`; the reference is still
  called as a separate program so it stays independent).

## 5. Hand-off to engineering: work packets for MG-1170 (B14)

Order (spec Clarifications): removals first, then plain-string rewrites, then moves to existing commands, then moves
needing a new command, then files waiting on a retention rule. Research sends this section through the research lead;
it proposes, engineering decides placement.

| Packet | Files | Change | Equivalence test | Can start |
|---|---|---|---|---|
| WP1 | `smf.py` (+ README rows, `docs/cli/README.md` l.399) | A: delete; re-point the two prose readers | Removal (A) | now |
| WP2 | `e02`, `e31`, `e63` step scripts | B: 5 regex sites to plain string steps | Entry tests `research.r6_e02`, `_e31`, `_e63` plus planted strings | now (R1 allows in-file edits) |
| WP3 | `e11`, `e13`, `e48` | E: explicit input files instead of untracked optional imports; name the expected errors in e48 | Entry tests with the input present and absent | now |
| WP4 | `e10`, `e29`, `e52`, `e57` | D: split branchy step functions or move counting into `mg_evidence entry analyze` | Entry tests, byte-identical `steps.json` and results | now |
| WP5 | `run_experiment.py` wording guard; `studio.py` request and secret checks | C: use `mg_evidence result wording`, `tools/evidence/poll`, `mg_evidence op` and `secret.cpp` | C, old side from a git export; planted texts | after R10 / R5 end (Round 8 feature) |
| WP6 | `evidence.py` kept region; `e26` | C: kept forms to `mg_evidence build`, `release`, `results`, `cards`, `cleanroom` | C, manifests byte-identical | after R6 ends |
| WP7 | 12 step scripts importing `corpus.py`; then `corpus.py` | C (new `studio corpus` helper forms), then A | C on the 12 entries; removal | new forms now; deletion after the E48 pin (R7) |
| WP8 | `validity.py`; `e51`, `e52` | A for moved sections, C for the rest (`studio theory`, `studio validity`) | C, fixture and set manifests byte-identical | after R9 ends |
| WP9 | `freeze.py` | C: callers to `mg_evidence freeze`; explicit error-mode call instead of import side effect | C, `frozen.json` and registry byte-identical | after R8 ends |
| WP10 | `stats.py` | A when parity covers every method | `governance.r6_stats_parity` (all methods) | after R4 ends (owner) |
| — | `citations.py`, `theory_reference/` | F: kept in Python; optional B notes in section 4.1 | B if taken | owner choice |

Totals at f0f2188cb: 53 files, 18,142 lines; 121 regex calls in 12 files; 34 long functions in 8 files; 92 branchy
functions in 15 files.
