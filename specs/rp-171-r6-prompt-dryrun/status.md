# RP-171 status: Round 6 prompt dry-run

Status: done (lead commits). Baseline: origin/main fc24fa1b (after `git fetch`). Spec Kit: specify, clarify, plan, checklist (+review), tasks, analyze (0 CRITICAL/HIGH), implement and converge (converged) all ran.

Sampled sections: R6-230 (evidence build freeze), R6-245 (sealed holdout authoring), R6-066 (a0 studio CLI: plan edit and MGL apply), R6-196 (T30 Python studio client), R6-221 (experiment E57), R6-090 (release pack).

## Findings and fixes

Class S is feature-specific, T is template-wide (each T finding got a validator check).

| ID | Section | Finding | Fix (generator) | Validator check |
|----|---------|---------|-----------------|-----------------|
| F1 | R6-230 | `fix/r5-prompt-key-parser` (0770f7e8) is not merged into origin/main and no feature owns the merge, so the freeze would wait for a person | New feature **R6-246** merges the branch (named tests core.prompt_key, cli.prompt_key_bare/default/flat from the branch), records the tempo branch 16d16a5c (red phase only) as `excluded` in parser-inputs.json; R6-230 copies it (blocks/a10_recorded_llm.py, r6_features.KEY_PARSER) | S: owner present, precedes R6-230, names the branch |
| F2 | R6-230, R6-002, P6 | Runner checks "each binary's `--version --json`", but R6-003 only adds it to `midigenesis` and prints no source commit | R6-003 also prints the source commit (configure time, `-dirty`) and the Qt flag; the runner and freeze identify each configuration tree by its `midigenesis --version --json` (TREE_CHECK) | S: R6-003 acceptance names the source commit |
| F3 | R6-230 | release and fp-fast-probe share configure preset windows-msvc (binaryDir build/windows-msvc); build presets cannot write to out/r6-evidence | CONFIGS: `cmake --preset <configure> -B <tree>`, `cmake --build <tree> --config Release`; fp-fast-probe via CXXFLAGS=/fp:fast at first configure | none (S) |
| F4 | R6-230/235/245, P6, all experiments | `out/r6-evidence/<commit>` and `out/r6-holdout/` were relative, so each slot would resolve its own copy; R6-245 writing to the main checkout contradicted P1 ("work only in {slot}") | P1 `{main}` placeholder plus the one exception for the two shared gitignored dirs; EVIDENCE_ROOT and HOLDOUT_DIR use `{main}/` | T: every such path carries `{main}/` |
| F5 | R6-221, all 42 experiment prompts | Implement prompt ran `run_experiment.py Exx` without `--bin-root` (P6 requires it) | implement template adds `--bin-root {main}/out/r6-evidence/<commit>` | T: run line must carry `--bin-root` |
| F6 | R6-230 | The failure "build-changing feature merges after the freeze" mapped to no test | governance.r6_evidence_build_record also fails on build-input changes (src/, include/, cmake/, CMakeLists.txt outside tests/, CMakePresets.json) after the freeze commit; freeze commit defined | none (S) |
| F7 | R6-245 | "24 file hashes" but 12 briefs + 12 sidecars + 12 songs = 36 | 36 hashes; hash-file format defined (SEAL_FORMAT) | none (S) |
| F8 | R6-245 | "the brief schema" did not exist; R6-004 writes sidecars later and may not be read | R6-245 commits tests/fixtures/r6/brief-targets.schema.json; R6-004 sidecars must validate against it | none (S) |
| F9 | R6-245 | "MGL language documentation" unnamed; no build for a research-only feature | names docs/mgl/README.md, docs/mgl/mgl-1.schema.json, docs/samples/*.mgl; R6-235 checks the songs with `midigenesis mgl check` at unseal | none (S) |
| F10 | R6-245 | write outside `{slot}` | covered by F4 | (F4 check) |
| F11 | R6-245 | "the agent read an instrument file" was not detectable; "prompts.md beyond its own section" excluded the preamble | the authoring record lists every file read and the test fails on an instrument path (INSTRUMENT_PATHS); the preamble is allowed | none (S) |
| F12 | R6-066 and 24 more | the Data and fixtures field names R6-004 outside the predecessor closure | `finalize_fixtures` adds producer edges (build_proposal.py) | T: Data and fixtures references are in the closure |
| F13 | R6-196 and 13 more (20 files) | engineering files under docs/lab/round6/ (contracts/, operator/, metric-cards/, ...), which is research-owned under CLAUDE.md and is also the generator output dir | moved to docs/lab/engineering/rounds/round6/ (65 references) | T: feature files under docs/lab/ only in engineering/; rendered docs/lab/round6/ paths only for research inputs |
| F14 | R6-196, R6-181 | "16-field form" and a 14-item list, but entries have 23 fields | ENTRY_FIELD_LABELS in r6_features.py (build_proposal asserts FIELDS equal); text rendered from it | T: every "N-field" / "all N fields" equals 23 |
| F15 | R6-196 | uses the studio cookbook families (R6-072), not in the closure | R6-072 added as predecessor | none (S) |
| F16 | R6-196 | adds `--entry` to scripts/r6/run_experiment.py but its files omitted it, so batch file-disjointness could not see the overlap | file added | none (S) |
| F17 | R6-090 | "Optional entries (the operator-authored arm) appear with not_run", but no optional entry exists | text: no optional entry is registered; optional extensions never enter the manifest | none (S) |

No finding for R6-066 file and command names (plan_bridge.cpp, mgl_compile_guard.cpp, `midigenesis mgl compile`, `midigenesis_ws import`, MemoryWorkspaceStore, R6-061 exit codes 4/5/7) or for the R6-221 commands (`studio reproduce/lab arm/adherence`, KeyEvidence::NotesOnly, the R6-166 grammar). All of them exist on main or come from a predecessor.

## Validator checks added (validate_round6.py)

Six checks: SHARED_OUT `{main}/` prefix (F4); `--bin-root` on experiment runs (F5); fixture-closure check (F12); docs/lab ownership for feature files and rendered paths (F13); FIELD_COUNT (F14); the R6-246 owner check and the R6-003 source-commit check (F1, F2). I verified each one on a scratch copy with a planted defect: every check reported an error.

## Counts

Before: 178 features, 34 batches, 42 experiments. After: **179 features** (+R6-246, batch 15), **34 batches**, **42 experiments**. `validate_round6.py`: errors 0. Experiment entry texts are unchanged; only the conventions block of experiments-r6.md changed.

## Checklists

checklists/requirements.md 16/16 and checklists/research.md 17/17: 0 unticked.

## git status --short (RP-171 part)

```
 M docs/lab/round6/experiments-r6.md
 M docs/lab/round6/ledger-proposal.json
 M docs/lab/round6/prompts.md
 M docs/lab/round6/round6-plan.md
 M docs/lab/round6/tools/blocks/a10_recorded_llm.py
 M docs/lab/round6/tools/blocks/a1_evidence_pipeline.py
 M docs/lab/round6/tools/blocks/a2_autonomous_production.py
 M docs/lab/round6/tools/blocks/a5_metamorphic_validity.py
 M docs/lab/round6/tools/blocks/a6_cost_critique.py
 M docs/lab/round6/tools/blocks/a8_mgl_theory.py
 M docs/lab/round6/tools/blocks/a9_agent_session_harness.py
 M docs/lab/round6/tools/build_proposal.py
 M docs/lab/round6/tools/r6_features.py
 M docs/lab/round6/tools/validate_round6.py
?? specs/rp-171-r6-prompt-dryrun/
```

Other untracked files (docs/lab/eng-support/, specs/rp-167-*, specs/rp-170-*) belong to other research agents and were not touched.

## Known issues

- The dry-run was done on paper. The three evidence-tree builds of R6-230 and the R6-246 merge conflicts (115 main commits since the branch's merge base) were not executed.
