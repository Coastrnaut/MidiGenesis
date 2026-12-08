# scripts/r6 → scripts/experiments path map (RP-182)

Date: 2026-12-05. Spec: `specs/rp-182-experiments-paths/`. Main 4a585afd5 renamed `scripts/r6` to `scripts/experiments`
with five flat modules (`run_experiment.py`, `corpus.py`, `citations.py`, `stats.py`, `freeze.py`) and flat data files.
This table gives the current or planned file for every `scripts/r6` path named in research-owned files (everything
under `docs/lab` except `docs/lab/engineering`) at research/paper ec3710900: 85 distinct paths. Engineering applies the
same table to its plan at the amendment window.

## Rules

- Existing module first: statistics `stats.py`, recorded data and its sidecars `corpus.py`, citations `citations.py`,
  freezing `freeze.py`, running entries `run_experiment.py`.
- Three new flat modules, for jobs none of the five covers (owner: brief, readable, as few files as reasonable):
  `evidence.py` (evidence pack, paper outputs, reproduce, bench report aggregation), `studio.py` (driving the studio CLI
  from Python) and `validity.py` (construct validity, critique statements, theory fixtures, trivial controls).
- Per-experiment scripts: `scripts/experiments/eNN/analysis.py`. Planned tests: `tests/r6/<area>/`. Data files sit flat
  beside their module, prefixed with the module name where the old folder name carried meaning.
- A planned repository check goes to C++ (owner C++-first rule): `grammar_diff.py` becomes an `mg_repo_check` check.
- Planned commands of a file merged into a module become a subcommand named after the old file:
  `python -I scripts/r6/pipeline/run_all.py` → `python -I scripts/experiments/evidence.py run-all`,
  `scripts/r6/reproduce.py` → `evidence.py reproduce`, `scripts/r6/operator/op.py` → `studio.py op`.
- Frozen experiment entries keep their `scripts/r6` paths (no refreeze; a rename is not a deviation). The Conventions
  section of `experiments-r6.md` points here.
- Kept on purpose by engineering: the manifest key `scripts_r6_sha256` (it hashes `scripts/experiments/**`) and the
  frozen sidecars' `written_by` strings.

## Map

| Old path | New path | Reason |
|---|---|---|
| `scripts/r6/stats/tests/multiverse_reference.json` | `tests/r6/stats/multiverse_reference.json` | planned test reference |
| `scripts/r6/stats/tests/sim_cluster_bootstrap.py` | `tests/r6/stats/sim_cluster_bootstrap.py` | planned test helper |
| `scripts/r6/stats/tests/test_reference_values.py` | `tests/r6/stats/test_reference_values.py` | planned test |
| `scripts/r6/critique_statements/templates.json` | `scripts/experiments/critique_templates.json` | flat data file beside validity.py |
| `scripts/r6/stats/tests/effects_reference.json` | `tests/r6/stats/effects_reference.json` | planned test reference |
| `scripts/r6/stats/registry/build_registry.py` | `scripts/experiments/stats.py` | statistics: existing module |
| `scripts/r6/stats/registry/multiplicity.json` | `scripts/experiments/multiplicity.json` | flat data file beside stats.py |
| `scripts/r6/stats/tests/power_reference.json` | `tests/r6/stats/power_reference.json` | planned test reference |
| `scripts/r6/stats/tests/test_multiplicity.py` | `tests/r6/stats/test_multiplicity.py` | planned test |
| `scripts/r6/critique_statements/generate.py` | `scripts/experiments/validity.py` | new module: validity, controls and fixtures (research D1) |
| `scripts/r6/stats/tests/planted_deviations/` | `tests/r6/stats/planted_deviations/` | planned test data; tests live under tests/r6 |
| `scripts/r6/stats/tests/tost_reference.json` | `tests/r6/stats/tost_reference.json` | planned test reference |
| `scripts/r6/corpus/holdout_attributes.json` | `scripts/experiments/holdout_attributes.json` | moved by main 4a585afd5 |
| `scripts/r6/stats/tests/test_multiverse.py` | `tests/r6/stats/test_multiverse.py` | planned test |
| `scripts/r6/validity/cards_from_results.py` | `scripts/experiments/validity.py` | validity |
| `scripts/r6/corpus/prompt_attributes.json` | `scripts/experiments/prompt_attributes.json` | moved by main 4a585afd5 |
| `scripts/r6/stats/tests/test_deviation.py` | `tests/r6/stats/test_deviation.py` | planned test |
| `scripts/r6/stats/validated_methods.json` | `scripts/experiments/validated_methods.json` | location fixed by main 4a585afd5 |
| `scripts/r6/validity/brief_robustness.py` | `scripts/experiments/validity.py` | validity |
| `scripts/r6/paper/citation_integrity.py` | `scripts/experiments/citations.py` | became citations.py (main 4a585afd5) |
| `scripts/r6/stats/tests/test_effects.py` | `tests/r6/stats/test_effects.py` | planned test |
| `scripts/r6/stats/tests/test_wording.py` | `tests/r6/stats/test_wording.py` | planned test |
| `scripts/r6/validity/construct_stats.py` | `scripts/experiments/validity.py` | validity |
| `scripts/r6/stats/tests/wording_cases/` | `tests/r6/stats/wording_cases/` | planned test data |
| `scripts/r6/stats/tests/test_power.py` | `tests/r6/stats/test_power.py` | planned test |
| `scripts/r6/corpus/unseal_holdout.py` | `scripts/experiments/corpus.py` | the single reader of recorded data keeps the holdout |
| `scripts/r6/stats/tests/test_tost.py` | `tests/r6/stats/test_tost.py` | planned test |
| `scripts/r6/mgl/mine_diagnostics.py` | `scripts/experiments/corpus.py` | reads recorded LLM data (research D2) |
| `scripts/r6/operator/script_lint.py` | `scripts/experiments/studio.py` | studio driver |
| `scripts/r6/theory/make_fixtures.py` | `scripts/experiments/validity.py` | fixture generator |
| `scripts/r6/corpus/random_plans.py` | `scripts/experiments/corpus.py` | recorded data and its controls: existing module |
| `scripts/r6/operator/transcript.py` | `scripts/experiments/studio.py` | studio driver |
| `scripts/r6/operator/volatile.json` | `scripts/experiments/studio_volatile.json` | flat data file beside studio.py |
| `scripts/r6/paper/cli_reference.py` | `scripts/experiments/evidence.py` | paper output |
| `scripts/r6/paper/render_tables.py` | `scripts/experiments/evidence.py` | paper output |
| `scripts/r6/pipeline/registry.json` | `scripts/experiments/evidence_registry.json` | flat data file beside evidence.py |
| `scripts/r6/validity/paraphrase.py` | `scripts/experiments/validity.py` | validity |
| `scripts/r6/pipeline/cleanroom.py` | `scripts/experiments/evidence.py` | evidence pack |
| `scripts/r6/pipeline/selfcheck.py` | `scripts/experiments/evidence.py` | evidence pack |
| `scripts/r6/e02/segment_notes.py` | `scripts/experiments/e02/analysis.py` | per-experiment analysis (main 4a585afd5 layout) |
| `scripts/r6/operator/commands.py` | `scripts/experiments/studio.py` | new module: driving the studio CLI (research D1) |
| `scripts/r6/operator/scaffold.py` | `scripts/experiments/studio.py` | studio driver |
| `scripts/r6/paper/claim_table.py` | `scripts/experiments/evidence.py` | new module: evidence pack and paper outputs (research D1) |
| `scripts/r6/paper/drift_check.py` | `scripts/experiments/evidence.py` | paper output check |
| `scripts/r6/paper/family_holm.py` | `scripts/experiments/stats.py` | Holm is statistics |
| `scripts/r6/controls/trivial.py` | `scripts/experiments/validity.py` | trivial control generators |
| `scripts/r6/corpus/sources.json` | `scripts/experiments/corpus_sources.json` | renamed by main 4a585afd5 |
| `scripts/r6/mgl/grammar_diff.py` | `tools/repo_check/checks/mgl_grammar_diff.cpp` | a repository check behind CTest governance.r6_mgl_grammar_diff, so C++ under the owner's C++-first rule (an mg_repo_check check; research D2) |
| `scripts/r6/operator/templates/` | `scripts/experiments/studio_templates/` | data folder beside studio.py |
| `scripts/r6/pipeline/journal.py` | `scripts/experiments/evidence.py` | evidence pack |
| `scripts/r6/pipeline/release.py` | `scripts/experiments/evidence.py` | evidence pack |
| `scripts/r6/pipeline/run_all.py` | `scripts/experiments/evidence.py` | evidence pack entry point |
| `scripts/r6/results_registry.py` | `scripts/experiments/evidence.py` | evidence pack |
| `scripts/r6/stats/multiverse.py` | `scripts/experiments/stats.py` | statistics: existing module |
| `scripts/r6/stats/size_entry.py` | `scripts/experiments/stats.py` | statistics: existing module |
| `scripts/r6/operator/replay.py` | `scripts/experiments/studio.py` | studio driver |
| `scripts/r6/pipeline/bundle.py` | `scripts/experiments/evidence.py` | evidence pack |
| `scripts/r6/stats/deviation.py` | `scripts/experiments/stats.py` | statistics: existing module |
| `scripts/r6/evidence_build.py` | `scripts/experiments/evidence.py` | evidence pack |
| `scripts/r6/run_experiment.py` | `scripts/experiments/run_experiment.py` | moved by main 4a585afd5 |
| `scripts/r6/corpus/loader.py` | `scripts/experiments/corpus.py` | became corpus.py (main 4a585afd5) |
| `scripts/r6/paper/lineage.py` | `scripts/experiments/evidence.py` | paper output |
| `scripts/r6/stats/effects.py` | `scripts/experiments/stats.py` | statistics: existing module |
| `scripts/r6/stats/wording.py` | `scripts/experiments/stats.py` | statistics: existing module |
| `scripts/r6/studio_client.py` | `scripts/experiments/studio.py` | studio driver |
| `scripts/r6/validity/mtmm.py` | `scripts/experiments/validity.py` | validity |
| `scripts/r6/stats/README.md` | `scripts/experiments/README.md` | one README for the folder (main 4a585afd5) |
| `scripts/r6/stats/validate/` | `tests/r6/stats/validate/` | method validation fixtures are tests |
| `scripts/r6/operator/op.py` | `scripts/experiments/studio.py` | studio driver |
| `scripts/r6/stats/power.py` | `scripts/experiments/stats.py` | statistics: existing module |
| `scripts/r6/pipeline/rele` | kept: record | truncated name inside a dated inventory table (docs/lab/process/cleanup-2026-12/docs-inventory.md) |
| `scripts/r6/stats/tost.py` | `scripts/experiments/stats.py` | statistics: existing module |
| `scripts/r6/studio_api.py` | `scripts/experiments/studio.py` | studio driver |
| `scripts/r6/reproduce.py` | `scripts/experiments/evidence.py` | evidence pack; run as `evidence.py reproduce`; the generator finds its owner by feature id R6-243 |
| `scripts/r6/stats/fdr.py` | `scripts/experiments/stats.py` | statistics: existing module |
| `scripts/r6/validity/` | `scripts/experiments/validity.py` | validity package became one module |
| `scripts/r6/stats.py` | `scripts/experiments/stats.py` | existing module |
| `scripts/r6/corpus/` | `scripts/experiments/corpus.py` | the corpus package became one module |
| `scripts/r6/theory/` | `scripts/experiments/validity.py` | fixture generator |
| `scripts/r6/bench/` | `scripts/experiments/evidence.py` | the bench is src/cli/studio_bench.cpp; its Python only validates and aggregates bench reports, an evidence job (research D2) |
| `scripts/r6/stats/` | `scripts/experiments/stats.py` | the stats package became one module |
| `scripts/r6/mgl/` | `scripts/experiments/corpus.py` | only mine_diagnostics stays Python (research D2) |
| `scripts/r6/pip` | kept: record | truncated name inside a dated inventory table |
| `scripts/r6/` | `scripts/experiments/` | folder renamed by main 4a585afd5 |
| `scripts/r6` | `scripts/experiments` | folder renamed by main 4a585afd5 |

## Round 7: code moved into studio commands (2026-12-07)

Rows proposed in each feature's `equivalence.md` and accepted by research. A row is valid evidence only together with that feature's equivalence report (M-4 conditions, `docs/lab/paper/v2/equivalence-checklist.md`). None of these old paths is named in a frozen entry, except through the chain in the note below the table.

| Old code | New command | Feature; tests |
|---|---|---|
| `scripts/experiments/smf.py` read, notes, tempo_map, metre_map | `studio smf dump [--notes] [--maps]` | MG-917; core.r7_smf_dump, cli.r7_smf |
| `scripts/experiments/smf.py` first_difference; `e07/analysis.py` compare | `studio smf diff --what events\|notes\|maps [--drop-report]` | MG-917; core.r7_smf_dump, cli.r7_smf |
| `scripts/experiments/smf.py` write; `e64/analysis.py` rebuild | `studio smf write [--like SONG]` | MG-917; core.r7_smf_write, cli.r7_smf_write |
| `scripts/experiments/validity.py` vlq, smf_bytes | `studio smf write --layout voices` | MG-917; core.r7_smf_write, cli.r7_smf_write |
| `scripts/experiments/e59/analysis.py` write_smf | `studio smf write --layout control` | MG-917; core.r7_smf_write, cli.r7_smf_write |
| `scripts/experiments/e02/analysis.py` statements, clauses, track, sections, flat, looped, no_theme, no_register, REWRITES, plan write of the ablation step | `studio mgl ablate --kind full\|flat\|looped\|no-theme\|no-register` | MG-918; core.r7_mgl_ablate, cli.r7_mgl_ablate |
| `scripts/experiments/e03/analysis.py` num, set_section_item, first_item, edit_plan, SWING_PROBE, DRUM_PROBE | `studio plan set --param ... --value ... [--energy] --probe` | MG-918; core.r7_plan_set, cli.r7_plan_set |
| `scripts/experiments/e59/analysis.py` shape, triad, make_control | `studio lab control --kind constant\|arpeggio\|random --like SONG --seed S` | MG-919; core.r7_lab_control, cli.r7_lab_control |
| `scripts/experiments/e64/analysis.py` perturb, KINDS strengths, random.Random(SEED + number), rebuild | `studio lab perturb --kind displace\|transpose-top\|jitter --strength 1..3 --seed S` | MG-919; core.r7_lab_perturb, cli.r7_lab_control |
| `scripts/experiments/e02/analysis.py` swap_notes, bar_ticks, red_team_swap pair rule | `studio lab perturb --kind swap --plan PLAN` | MG-919; core.r7_lab_perturb, cli.r7_lab_control |
| `scripts/experiments/validity.py` crit_generate, crit_one, crit_readme, crit_outputs | `studio validity critique-set write` | MG-927; core.r7_critique_set, cli.r7_critique_set |
| `scripts/experiments/validity.py` crit_statement_problems, crit_check, crit_self_test | `studio validity critique-set check` | MG-927; core.r7_critique_set_check, cli.r7_critique_set, governance.r7_generator_independence |
| `scripts/experiments/validity.py` number_words, mentions, audit_paraphrase, brief_text, para_target_problems, para_set_problems (hash rule) | `studio validity paraphrase-audit` | MG-928; core.r7_paraphrase_audit, cli.r7_paraphrase_audit |
| `scripts/experiments/validity.py` key_parts, section_name, plan_fields, target_fields, same, compare | `studio validity plan-fields` | MG-928; core.r7_plan_fields, cli.r7_paraphrase_audit |
| `scripts/experiments/e52/analysis.py` per-passage key calls and `correct` (product side only; the reference key finder stays in `theory_reference/`, inventory review I2) | `studio theory key --batch --estimator kk\|temperley` | MG-928; core.r7_key_batch, cli.r7_key_batch |
| `scripts/experiments/e43/analysis.py` level_manifest, freeze_check (keeps the version 1 manifest hash ae6a5591... and the `level_set_mismatch` refusal, deviation-log E43 row) | `studio lab check-set --manifest M --recorded LIST` (or `--regenerate-from levels:DIR`) | MG-929; core.r7_check_set, core.r7_check_set_level_mismatch, cli.r7_check_set |
| `scripts/experiments/e06/analysis.py` make_cases and `frozen != make_cases()` | `studio lab check-set --manifest cases.json --regenerate-from e06-cases` | MG-929; core.r7_check_set, cli.r7_check_set |
| `scripts/experiments/e60/analysis.py` make_cases and comparison | `studio lab check-set --manifest cases.json --regenerate-from e60-cases` | MG-929; core.r7_check_set, cli.r7_check_set |
| `scripts/experiments/e43/analysis.py` control_value, stratum_songs (raw table), signed_rho, song_rows, verdict, cluster_rows, metric_rows | `studio validity levels --summary rho --recorded LIST` | MG-929; core.r7_levels_summary, cli.r7_levels_summary |
| `scripts/experiments/evidence.py` run_all, plan, run_entry, summarize_status, main's run-all rules | `mg_evidence run-all [--dry-run] [--only Exx] [--resume DIR] --dev-bin\|--bin-root DIR` (each entry through `mg_evidence run --entry`) | MG-950; evidence.r7_run_all, governance.r6_journal_resume, governance.r6_journal_kill_points (both tools) |
| `scripts/experiments/evidence.py` Journal, checksum, stage_inputs, outputs_of, atomic_write, point | `mg_evidence run-all` journal.jsonl, resume.json and the test-only kill points (`--test-pause-file`, `--test-pause-at`) | MG-950; evidence.r7_run_all, governance.r6_journal_resume, governance.r6_journal_kill_points |
| `scripts/experiments/run_experiment.py` main, Run.__init__, the seven checks, check_cluster_counts, validate call, manifest | `mg_evidence run --entry Exx` (the analysis stays Python: `run_experiment.py analysis-step`) | MG-951; evidence.r7_run_entry |
| `scripts/experiments/run_experiment.py` Context.studio, _record, _keep_outputs, keep_song, song_path, workspace_import, mcp, legacy, evidence, recorded, check, exclude, log | `mg_evidence run step studio\|setup\|mcp\|legacy\|evidence\|keep-song\|song-path\|recorded\|check\|exclude\|note\|declare\|call-log` (called by the forwarding context) | MG-951; evidence.r7_run_entry, research.r7_runner_context |
| `scripts/experiments/run_experiment.py` entry_main (`--entry docs/lab/experiments/<name>/prereg.md`) | `mg_evidence run --entry docs/lab/experiments/<name>/prereg.md` | MG-951; evidence.r7_run_entry |
| `scripts/experiments/run_experiment.py` render_md, fmt, the wording guard call, Run.finish (deviations.md, manifest write, `--evidence-dir` copy, outcome line) | the `mg_evidence run` finish | MG-952; evidence.r7_run_rendering, evidence.r7_run_entry |
| `scripts/experiments/evidence.py` cleanroom_main, compare mode (`--reference A --candidate B`) | `mg_evidence cleanroom --reference A --candidate B` | MG-953; evidence.r7_cleanroom, governance.r6_cleanroom_compare, governance.r6_cleanroom_planted_diff (both tools) |
| `scripts/experiments/evidence.py` cleanroom, cleanroom_presets, cleanroom_build, checkout_state, step, rel_to | `mg_evidence cleanroom --reference A --commit REV [--dev-bin DIR]` (volatile: the run-id timestamp in `worktree`; code identity: the driver `mg_evidence run-all`, `mg_evidence` built in the clean room) | MG-953; evidence.r7_cleanroom, governance.r6_cleanroom_planted_diff |
| `scripts/experiments/evidence.py` Compare, shadow_root, reproduce, reproduce_main | `mg_evidence reproduce --build-dir DIR [--root DIR] [--out DIR]` (volatile: the output folder name `run`; code identity: the re-run `mg_evidence run-all --rerun-all`) | MG-954; evidence.r7_reproduce, governance.r6_reproduce_rebuilds, governance.r6_reproduce_planted_difference, governance.r6_reproduce_timing_tolerated, governance.r6_reproduce_wrong_build (both tools) |
| (new, no evidence.py counterpart) reproduction-rules.md tracks and causes | `mg_evidence reproduce ... --track A\|B\|C [--causes FILE]` (writes reproduce-track.json; reproduce-report.json and stdout unchanged) | MG-954 Part 2; evidence.r7_reproduce_tracks |
| `scripts/experiments/evidence.py` captured, studio_program, table_list, release_rows, readme_md, release_assemble, release_check, release_main (and studio_catalog, render_cli_reference for the cli-reference step) | `mg_evidence release assemble\|check` (volatile: the work-folder stamp in `run.folder`, `bundle.path` and step errors; `out` in stdout; code identity: run-all as a child `mg_evidence run-all`, citations.py from the root) | MG-955; evidence.r7_release, governance.r6_release_complete, governance.r6_release_verify, governance.r6_release_reuse (both tools) |

Chain for the frozen E59 path: the E59 entry names `scripts/r6/controls/trivial.py`. RP-182 maps it to `scripts/experiments/validity.py` (row above in the Map). E59's own control generation (`e59/analysis.py` make_control) moves to `studio lab control` (MG-919). Both rows hold; the E59 equivalence report must show identical control SMF bytes, old against new, for every song length and tempo of the run.

### Variant map (old labels in stored outputs and ids)

| Entry | Old label (stored) | New flag value | Note |
|---|---|---|---|
| E02 | ablation `theme` (secondary ids `E02.secondary.*`) | `--kind no-theme` | secondary ids keep the old label |
| E02 | ablation `register` | `--kind no-register` | secondary ids keep the old label |
| E02 | status `not_ablatable` in ablations.json | `not_applicable` from the command | result and ablations.json keep `not_ablatable` |
| E59 | control `chord` | `--kind constant` | result keeps `chord` |
| E64 | perturbation `transpose`, strengths `[1, 3, 6]` | `--kind transpose-top --strength 1..3` | strength level i stands for the old i-th strength (1, 3, 6); the MG-919 equivalence report must show this mapping on every planted song; result keeps `transpose` and the old strength values |

Stored outputs (result.json, raw tables, secondary ids) keep the old labels, so results stay byte-identical; only the command-line value changes.

## Plan generator changes

- Every feature's plan text names the new paths; a feature's file list names a merged module once.
- File conflicts for batching ignore the five shared modules (`stats.py`, `corpus.py`, `evidence.py`, `studio.py`,
  `validity.py`): features add separate functions to them, as they would have added separate files. With this rule the
  56 batches and the MG order are unchanged; engineering merges features that share a module one after another.
- The owner of the reproduce step is found by feature id (R6-243) instead of by the file `scripts/r6/reproduce.py`.

## Batch report

No feature changed batch or position: 56 batches before and after, `mg_order` identical (FR-010).

## Kept occurrences

Every `scripts/r6` string left in `docs/lab/round6` and `docs/lab/eng-support` after the change:

- `docs/lab/eng-support/cli-scriptability.md:140`: names the planned file once, next to the current one
- `docs/lab/eng-support/tools/rp169_report.py:112`: names the planned file once, next to the current one
- `docs/lab/round6/experiments-r6.md:8`: frozen entry text, or the Conventions note pointing here
- `docs/lab/round6/experiments-r6.md:115`: frozen entry text, or the Conventions note pointing here
- `docs/lab/round6/experiments-r6.md:1036`: frozen entry text, or the Conventions note pointing here
- `docs/lab/round6/experiments-r6.md:1064`: frozen entry text, or the Conventions note pointing here
- `docs/lab/round6/experiments-r6.md:1092`: frozen entry text, or the Conventions note pointing here
- `docs/lab/round6/experiments-r6.md:1120`: frozen entry text, or the Conventions note pointing here
- `docs/lab/round6/experiments-r6.md:1176`: frozen entry text, or the Conventions note pointing here
- `docs/lab/round6/tools/blocks/a10_recorded_llm.py:432`: source of frozen entry text (E56-E59, E63) and its RP-182 note
- `docs/lab/round6/tools/blocks/a10_recorded_llm.py:434`: source of frozen entry text (E56-E59, E63) and its RP-182 note
- `docs/lab/round6/tools/blocks/a10_recorded_llm.py:435`: source of frozen entry text (E56-E59, E63) and its RP-182 note
- `docs/lab/round6/tools/blocks/a10_recorded_llm.py:605`: source of frozen entry text (E56-E59, E63) and its RP-182 note
- `docs/lab/round6/tools/build_proposal.py:123`: RP-182 notes (reproduce owner, Conventions note)
- `docs/lab/round6/tools/build_proposal.py:426`: RP-182 notes (reproduce owner, Conventions note)
- `docs/lab/round6/tools/build_proposal.py:429`: RP-182 notes (reproduce owner, Conventions note)
- `docs/lab/round6/tools/r6_experiments.py:143`: source of frozen entry E02
- `docs/lab/round6/tools/validate_round6.py:86`: RP-182 comment

Dated records elsewhere (the RP-181 report, process inventories, the paper ledger) keep their names as written.

## Commit ids in frozen text (RP-187, 2026-12-05)

Engineering rewrote the repository history on 2026-12-05; content is identical at the new commit ids (except the
`.autonomy` evidence, checkpoint and log folders, now local only). RP-187 re-pointed research-owned commit ids to the
new ids. Later the same day the owner directed that the remaining ids be re-pointed too and the map deleted: the
generator sources, `experiments-r6.md` (two ids in its Conventions preamble; all 42 entry hashes in
`scripts/experiments/frozen.json` unchanged), `ledger-proposal.json`, `prompts.md` and `round6-plan.md` changed only in
their commit ids (map-substituted old bytes equal the new bytes); engineering updates `id-map.json` and its rendered
plan in the same merge. Counts:
`specs/rp-187-commit-repoint/status.md`.
