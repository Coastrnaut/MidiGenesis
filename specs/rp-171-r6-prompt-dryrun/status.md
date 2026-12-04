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

## Extra scope from the lead (after d74af13b)

Sources: docs/lab/eng-support/cli-scriptability.md (RP-169), claims-code-delta.md (RP-168), golden-churn.md (RP-170) and process-friction.md (RP-167). Round 5 was frozen on 2026-12-03, so its open engineering items move into Round 6.

### RP-169 studio CLI gaps U1-U7 and runner items

| Item | Owner | Change |
|------|-------|--------|
| U2 plant, U3 detect, U4 rank | R6-011 | `studio lab plant|detect|rank` with the R6-061 JSON envelope and exit table; predecessors R6-010, R6-016, R6-018, R6-019 and R6-145 added; test cli.r6_studio_lab_plant_detect_rank |
| U5 guarded campaign arm | R6-012 | `midigenesis campaign ... --guard on|off`, JSON {selected, ceiling, flagged[]}; test cli.r6_campaign_guard_flag |
| U6 engine mode and seams | R6-200, R6-201, R6-014 | `--engine-mode default|boundary-aware` on `studio reproduce` and `midigenesis mgl compile` (R6-200 adds the flag, R6-201 adds transitions, R6-201 depends on R6-200); seam ids in `analyze --all`/`studio analyze` (R6-014) |
| U7 audit export | R6-043 | `studio audit export --out F`, content-free, sorted; predecessor R6-061 |
| U1 MusicXML re-import | R6-028 / E07 | no reader is added; the E07 MusicXML note F1 secondary is dropped and the design re-imports SMF only; R6-028 logs it as a pre-freeze deviation in results/E-07/deviations.md (RP-169 U1) |
| `--version --json` on every CLI | R6-003, R6-061 | midigenesis, midigenesis_ws, midigenesis_ws_mcp (R6-003, one helper) and midigenesis_studio_core (R6-061, which now depends on R6-003); TREE_CHECK checks every CLI the runner calls |
| byte-stable workspace JSON | R6-061 | byte-identical workspace JSON under `--clock`/`--seed` |
| unified exit table | R6-061 | one table for legacy 0, 2-6 and workspace 0, 2-7; test core.r6_exit_table_unified |
| Qt on PATH | R6-061, preamble P5, R6-182 | release build deploys the Qt runtime next to midigenesis_ws (windeployqt), or prints a message naming the missing folder (cli.r6_ws_starts_without_qt_path); P5 says how to put the Qt bin folder on PATH; op.py sets it for child processes |

STUDIO_STEPS (r6_features.py) lists the experiment steps RP-169 found without a command. The plan prompt of each affected experiment renders them as "Studio steps (owning feature)": E04, E07, E10, E11, E13, E17, E31, E32, E43, E47, E51.

### RP-168 claims-code alignment (new theme T32)

- New **R6-247** (research-only): README status paragraph plus governance.r6_readme_status against the ledger (N6); README loopback wording matches probeAllowed (N8); engines.md "platform-independent" scoped to the same build, with a pointer to E01 and mismatch item 16 (N5); spec 215 soft-tempo amendment (item 5).
- New **R6-248** (build): `album metrics` in the ws_cli usage (N9); the analysis.h:50 comment states the tested catalogue size (N10).
- Folded into existing features: item 1 into R6-056 (palette and signature checked, more than one arc template); item 3 into R6-044 (unpinned default announced, `selection: newest`); item 8 into R6-008 (screenOriginality gets its product caller); item 9 into R6-047 (consent_policy checks the bind address).
- Premises moved to the "fixed in Round 5" state: R6-005 (no longer the 39-metric list; item 13), R6-007 (adherence already reachable from CLI and MCP, ae422378, item 11), R6-011 (critique loop reachable through the compose route, ae422378, item 12), the R6-017 failure line and theme T4 (TEMPO divergence announced, ae422378), theme T2, and the a6 benchmark wording ("default metric set"). Items 10, 11, 12, 13, 15 and 23 get no feature. No experiment entry stated these premises.

### RP-170 stable goldens: new R6-249 (batch 2, depends only on R6-001)

- P1: structural MCP interop oracle (exact protocol shape, one line per tool with a schema digest, hashes masked as `@MODEL_REF_SHA@`/`@SCHEMA_SHA@`).
- P2: `scripts/update_goldens.py` with a mandatory `--reason` and a diff report.
- P3: pins-manifest.json with determinism and behaviour classes.
- P4: re-pin cause check.
- P5: derived files read kModelReferenceSha256 at test time.
- These pins stay exact: cli.mgl_compile_deterministic_midi/_project, cli.mgl_corpus_reproduce, cli.reproduce, core.regression_library, the corpus midi_sha256 pins and the exact.mgl oracle (named tests and acceptance).
- `finalize_goldens` makes every later build feature that edits tests/ depend on it.

### RP-167 process tooling: new R6-250 (batch 2, depends only on R6-001)

- P1: premerge_check.py refuses an edited gated spec or an unticked checklist and runs from `agent_slot.ps1 -Release`.
- P2: `ledger.py lint` (reopen reason, attempts) and `started_utc` written at bind.
- P4: per-area tests/<area>/CMakeLists.txt (same `ctest -N` name list), generated files regenerated, golden branches merged last.
- P5: specs frozen at the gate, amendments in specs/<f>/amendments/NNN.md.
- P3 is excluded.
- Every later build feature that edits tests/ depends on it as well.

### New validator checks (extra scope)

- Every experiment CLI step (STUDIO_STEPS plus every backticked `studio <group> <verb>` in the entry or the feature text) names a command owned by a build feature in the experiment's predecessor closure.
- R6-249 and R6-250 depend only on R6-001, are in batch 2, and precede every other build feature that edits tests/.

I verified both checks with planted defects: an unowned `studio lab rank` and R6-248 without R6-249 each raised an error.

### Counts after the extra scope

**183 features** (+R6-247, R6-248, R6-249, R6-250 since the 179 of d74af13b), **34 batches**, **42 experiments**. Batch 2: R6-003 R6-006 R6-010 R6-027 R6-245 R6-247 R6-249 R6-250. validate_round6.py: errors 0.
