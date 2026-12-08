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

## Round 7 consolidated rows (MG-962)

Engineering appends these rows (MG-962, as MG-950..MG-955 did above) from the Track C equivalence report
(docs/lab/engineering/rounds/round7/equivalence-report.md, section "Proposed path-map rows"); research confirms or
rewords them at merge. A row is valid evidence only together with its entry row in that report.

Note (MG-962 follow-up, research verification at 1467907d82f5): two old paths in these rows are names from frozen
experiment entries, not files that are or were in the repository. scripts/r6/e02/segment_notes.py (row of e02
`bar_vectors` .. `form_score`) is named in frozen entry E02 but was never created; its functions lived in
scripts/experiments/e02/analysis.py. scripts/r6/corpus/loader.py is named in frozen entries E56, E57, E58 and E59; the
loader is scripts/experiments/corpus.py. The entries stay unedited (frozen); the rows name both. Where a row here and
a row of an earlier section name different commands for the same old code, the row says which one the current code
calls (library called by command, or both kept).

| Old code | New command | Commit; tests | Source log |
|---|---|---|---|
| scripts/experiments/freeze.py --check | `mg_evidence freeze check` | c4cffbeea; evidence.r7_freeze, governance.r7_freeze_parity | orchestration.md |
| scripts/experiments/freeze.py --write | `mg_evidence freeze write` | c4cffbeea; evidence.r7_freeze, governance.r7_freeze_parity | orchestration.md |
| freeze.result_p_problems (used by run_experiment.validate) | `mg_evidence freeze result-p`, library resultPProblems (MG-915 result check) | c4cffbeea; evidence.r7_freeze | orchestration.md |
| scripts/experiments/run_experiment.py Run.check_freeze .. check_methods (row O3) | `mg_evidence preflight` (library called by command: `mg_evidence run --entry Exx` runs the same checks, tools/evidence/run.cpp, so the earlier MG-951 row and this one name one code path) | c4cffbeea; evidence.r7_preflight, governance.r7_runner_parity | orchestration.md |
| run_experiment.py validate, check_cluster_counts (row O3) | `mg_evidence result check` (library called by command: `mg_evidence run --entry Exx` calls the same validateResult, tools/evidence/runner_checks.cpp, as in the earlier MG-951 row) | c4cffbeea; evidence.r7_result_check, governance.r7_runner_parity | orchestration.md |
| evidence.py wording / run_experiment.wording_problems (row O5) | `mg_evidence result wording` | c4cffbeea; evidence.r7_result_check, governance.r7_runner_parity | orchestration.md |
| run_experiment.py deviation_report and the `deviation-summary` subcommand (deviation_main, render_summary; no function deviation_summary existed) | `mg_evidence deviations`, `mg_evidence deviation-summary` | c4cffbeea; evidence.r7_result_check, governance.r7_runner_parity | orchestration.md |
| run_experiment.py endpoint poller (E15) | `mg_evidence_poll run`, `mg_evidence_poll self-test` | c4cffbeea; evidence.r7_endpoint_poller | orchestration.md |
| scripts/experiments/evidence.py generate, load_registry, check, order, current_key, reuse_check | `mg_evidence registry check\|write\|order\|reuse-key` | 4b6e6d62c; evidence.r7_registry | orchestration.md |
| scripts/experiments/evidence.py preflight, postflight, selfcheck_doc, violates | `mg_evidence selfcheck` | 4b6e6d62c; evidence.r7_selfcheck | orchestration.md |
| scripts/experiments/studio.py canonical, op_verify chain and schema check, secret_like | `mg_evidence transcript verify` (library also used by `mg_evidence op verify`) | 4b6e6d62c; evidence.r7_transcript | orchestration.md |
| scripts/experiments/evidence.py canonical, bundle, verify, compare_bundles | `mg_evidence bundle write\|verify\|compare` | 2035bd370; evidence.r7_bundle | orchestration.md |
| scripts/experiments/evidence.py table_items, lineage_write, lineage_check, lineage_query | `mg_evidence lineage write\|check\|query` | 2035bd370; evidence.r7_bundle (lineage cases) | orchestration.md |
| scripts/experiments/evidence.py family_table, claim_table, claim_table_md, claims_main | `mg_evidence claims holm\|table` | 2035bd370; evidence.r7_claims | orchestration.md |
| scripts/experiments/evidence.py tables_main, drift_fragments, drift_check, drift_main | `mg_evidence tables render\|drift` | 2035bd370; evidence.r7_claims (tables and drift cases) | orchestration.md |
| `python -I scripts/experiments/studio.py op plan\|run\|studio\|status` | `mg_evidence op plan\|run\|studio\|status` | a4448821a; evidence.r7_op_plan | orchestration.md |
| studio.py `Session.append/create`, `run_child` records, `op verify` | `mg_evidence op ...` writer, `mg_evidence op verify` | a4448821a; evidence.r7_op_transcript | orchestration.md |
| `studio.py op replay\|report`, `studio.py replay <transcript>` | `mg_evidence op replay\|report`, `mg_evidence op replay` with `--session/--sessions` | a4448821a; evidence.r7_op_replay | orchestration.md |
| `studio.py op new-experiment\|freeze` | `mg_evidence op new-experiment\|freeze` | a4448821a; evidence.r7_op_new_experiment | orchestration.md |
| .claude/skills/r6-run-experiment/families/*.md, r6-plan-experiment, r6-replay-verify: `python -I scripts/experiments/studio.py op plan\|status\|run\|verify\|replay\|report ...` | `<evidence>/mg_evidence op plan\|status\|run\|verify\|replay\|report ...` (same options) | this branch (MG-961); governance.r7_skills_executables, governance.r6_operator_skills_commands | orchestration.md |
| .claude/skills/r6-new-experiment: `studio.py op new-experiment\|freeze`, `run_experiment.py --entry docs/lab/experiments/<name>/prereg.md --bin <bin>`, `studio.py op verify\|replay --session exp-<name>` | `<evidence>/mg_evidence op new-experiment\|freeze`, `<evidence>/mg_evidence run --entry ... --bin <bin>`, `<evidence>/mg_evidence op verify\|replay --session exp-<name>` | this branch (MG-961); governance.r7_skills_executables | orchestration.md |
| scripts/experiments/e01/analysis.py analysis functions | `mg_evidence entry analyze --entry E01`, `mg_evidence entry describe --entry E01` | f0b876384; research.r7_equiv_e01 (row derived from the log's opening paragraph) | e01.md |
| scripts/experiments/e02/analysis.py `statements`, `clauses`, `sections`, `flat`, `looped`, `no_theme`, `no_register` (REWRITES) | `studio mgl ablate --input P --kind full\|flat\|looped\|no-theme\|no-register --out F` (MG-918) | 99cea0db1; research.r7_equiv_e02 (class I, S plans) | e02.md |
| scripts/experiments/e02/analysis.py `bar_vectors`, `cosine`, `segment`, `form_score` (the frozen E02 entry names scripts/r6/e02/segment_notes.py, a planned path never created; the functions lived in e02/analysis.py, see the note above the table) | `studio analyze form-score --input F.mid --target T` (MG-920) | 99cea0db1; research.r7_equiv_e02 (class I) | e02.md |
| scripts/experiments/e02/analysis.py `swap_notes` | `studio lab perturb --kind swap --plan P --input F.mid --out G.mid` | 99cea0db1; research.r7_equiv_e02 (S redteam.json) | e02.md |
| scripts/experiments/e02/analysis.py `paired`, `one_sided`, `shift`, `mde_at`, `tost_row`, `offtarget`, `red_team_loop`, `red_team_swap`, `summarise`, `raw_table`, outcome | `mg_evidence entry analyze --entry E02` (tools/evidence/entries/e02.cpp; for `red_team_swap` the section swap itself is the step-list call `studio lab perturb --kind swap` of the earlier MG-919 row, and entry analyze tallies the recorded swap results: both rows hold) | 99cea0db1; research.r7_equiv_e02 (S identical, P records) | e02.md |
| scripts/experiments/e02/analysis.py constants, DEVIATIONS | `mg_evidence entry describe --entry E02` | 99cea0db1; research.r7_equiv_e02 (census) | e02.md |
| scripts/experiments/e03/analysis.py analysis functions | `mg_evidence entry analyze --entry E03`, `mg_evidence entry describe --entry E03` | f0b876384; research.r7_equiv_e03 (row derived from the log's opening paragraph) | e03.md |
| catalog check | e04.cpp `catalog` stage | 32609b617; research.r7_equiv_e04, research.r6_e04 (oracle) | e04.md |
| folds, negative_targets, mg286_plans (record filter), seeds | e04.cpp `plan` stage (plan.json) and the full replay | 32609b617; research.r7_equiv_e04, research.r6_e04 (oracle) | e04.md |
| call, detect, positive_result, screen (scoring) | e04.cpp full replay over steps.json | 32609b617; research.r7_equiv_e04, research.r6_e04 (oracle) | e04.md |
| screen (reference files) | step list (same bytes) | 32609b617; research.r7_equiv_e04, research.r6_e04 (oracle) | e04.md |
| recall_row, rate, auc_row, calibrate, primary_test, refused_listing, refusals_as_misses, outcome | e04.cpp full analysis | 32609b617; research.r7_equiv_e04, research.r6_e04 (oracle) | e04.md |
| tests | research.r7_equiv_e04, research.r6_e04 (oracle) | 32609b617; research.r7_equiv_e04, research.r6_e04 (oracle) | e04.md |
| scripts/experiments/e05/analysis.py `make_items` and the 18 rules | `mg_evidence entry step --entry E05 --step items` | f3fe6d5a5; research.r7_equiv_e05 (generator identity) | e05.md |
| scripts/experiments/e05/analysis.py `classify`, `rate_row`, `analyze` statistics | `mg_evidence entry analyze --entry E05` | f3fe6d5a5; research.r7_equiv_e05, research.r7_equiv_e05_failing_verdict | e05.md |
| constants | `mg_evidence entry describe --entry E05` | f3fe6d5a5; research.r7_equiv_e05 (census) | e05.md |
| scripts/experiments/e07/analysis.py analysis functions | `mg_evidence entry analyze --entry E07`, `mg_evidence entry describe --entry E07` | f0b876384; research.r7_equiv_e07 (row derived from the log's opening paragraph) | e07.md |
| scripts/experiments/e08/analysis.py `script`, `calibrate` medians, kill moments | `mg_evidence entry step --entry E08 --step calibration-scripts` and `--step history-scripts` | ec08b4ba8; research.r7_equiv_e08 | e08.md |
| scripts/experiments/e08/analysis.py `recover` classification, `analyze` statistics | `mg_evidence entry analyze --entry E08` | ec08b4ba8; research.r7_equiv_e08, research.r7_equiv_e08_failing_verdict | e08.md |
| constants | `mg_evidence entry describe --entry E08` | ec08b4ba8; research.r7_equiv_e08 (census) | e08.md |
| scripts/experiments/e09/analysis.py `composite_row`, `per_metric`, `icc_row`, `analyze` | `mg_evidence entry analyze --entry E09` | f3fe6d5a5; research.r7_equiv_e09, research.r7_equiv_e09_failing_verdict | e09.md |
| constants | `mg_evidence entry describe --entry E09` | f3fe6d5a5; research.r7_equiv_e09 (census) | e09.md |
| scripts/experiments/e10/analysis.py `request`, `campaign` | `mg_evidence entry step --entry E10 --step campaigns` | f3fe6d5a5; research.r7_equiv_e10 | e10.md |
| scripts/experiments/e10/analysis.py `pass_rate`, `events`, `shares`, `contrast`, `raw_table`, `analyze` | `mg_evidence entry analyze --entry E10` | f3fe6d5a5; research.r7_equiv_e10, research.r7_equiv_e10_failing_verdict | e10.md |
| constants and deviation notes | `mg_evidence entry describe --entry E10` | f3fe6d5a5; research.r7_equiv_e10 (census) | e10.md |
| scripts/experiments/e11/analysis.py `pools` | `mg_evidence entry step --entry E11 --step pools` | f3fe6d5a5; research.r7_equiv_e11 | e11.md |
| scripts/experiments/e11/analysis.py `rank_cell`, `pool_pass` classification, `census_pool`, `tau`, `non_dominated`, `analyze` | `mg_evidence entry analyze --entry E11` | f3fe6d5a5; research.r7_equiv_e11, research.r7_equiv_e11_failing_verdict | e11.md |
| constants | `mg_evidence entry describe --entry E11` | f3fe6d5a5; research.r7_equiv_e11 (census) | e11.md |
| scripts/experiments/e13/analysis.py classify, parity, cost_table, paper_comparison, share, call_class | mg_evidence entry analyze --entry E13 (tools/evidence/entries/e13.cpp) | 65c5c7493; MG-947 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e13, research.r6_e13, research.r6_e13_loader_parity | e13.md |
| missing_local_sources | stays in corpus.py (called by the step list) | 65c5c7493; MG-947 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e13, research.r6_e13, research.r6_e13_loader_parity | e13.md |
| scripts/r6/corpus/loader.py (the name in frozen entries E56, E57, E58 and E59; E13 says "R6-220 recorded-plan corpus loader"; see the note above the table) | studio corpus census\|read (MG-913) | 65c5c7493; MG-947 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e13, research.r6_e13, research.r6_e13_loader_parity | e13.md |
| scripts/experiments/e14/analysis.py discover, cell_args, mock_script | entry step --step grid | 7a2c44746; MG-947 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e14, research.r6_e14 | e14.md |
| observe, judge, classify, columns, outcome | mg_evidence entry analyze --entry E14 (tools/evidence/entries/e14.cpp) | 7a2c44746; MG-947 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e14, research.r6_e14 | e14.md |
| cell loop | step list | 7a2c44746; MG-947 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e14, research.r6_e14 | e14.md |
| scripts/experiments/e15/analysis.py pe_imports, import_diagnostic, run_unit (rows), analyze (census, outcome) | mg_evidence entry analyze --entry E15 | 346fe6c11; MG-948 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e15, research.r6_e15, research.r6_e15_entry_1..4 | e15.md |
| canary, find, discover, fill, canary_song, brief_text | entry step --step plan (tools/evidence/entries/e15.cpp) | 346fe6c11; MG-948 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e15, research.r6_e15, research.r6_e15_entry_1..4 | e15.md |
| file writes and polled calls | step list | 346fe6c11; MG-948 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e15, research.r6_e15, research.r6_e15_entry_1..4 | e15.md |
| scripts/experiments/e17/analysis.py `realise`, `boundary_rows`, `density`, `seed_values`, `song_table`, `overlap_block` | `mg_evidence entry analyze --entry E17` (e17.cpp) | b1f9ac790; research.r7_equiv_e17 (S raw table, P identical) | e17.md |
| scripts/experiments/e17/analysis.py `primary_block`, `grade`, `defined_only`, `bounds`, `secondaries`, `strata_block`, `raw_table`, outcome | `mg_evidence entry analyze --entry E17` | b1f9ac790; research.r7_equiv_e17 | e17.md |
| scripts/experiments/e17/analysis.py `plan_scan`, `transition_engines`, `plan_engines`, `variant_set`, `exploratory`, `manipulation_check` | `mg_evidence entry analyze --entry E17` | b1f9ac790; research.r7_equiv_e17 (exploratory, tampered, no_counts) | e17.md |
| scripts/experiments/e17/analysis.py `studio_route`, the scored-songs decision | `mg_evidence entry step --entry E17 --step route\|scored` | b1f9ac790; research.r7_equiv_e17 (route, P call sequences) | e17.md |
| scripts/experiments/e17/analysis.py constants | `mg_evidence entry describe --entry E17` | b1f9ac790; research.r7_equiv_e17 (census) | e17.md |
| scripts/experiments/e26/analysis.py classify, content, writers, compare_pair, release_problems, not_run_of, stage_times, control_check (verdict part), judge | mg_evidence entry analyze --entry E26 (tools/evidence/entries/e26.cpp) | 7a2c44746; MG-948 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e26, research.r6_e26 | e26.md |
| run_arm, control copies | step list (scripts/experiments/e26/analysis.py) | 7a2c44746; MG-948 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e26, research.r6_e26 | e26.md |
| scripts/experiments/e29/analysis.py `summary`, `best_trace`, `auc`, `first_full`, `stop_index`, RULES | `mg_evidence entry analyze --entry E29` (e29.cpp `Reader::summary`, trace and stop-rule code); cross-checked against `studio auto log --trace` | cf73d7a7c; research.r7_equiv_e29 (T016, S and P identical) | e29.md |
| scripts/experiments/e29/analysis.py `run_arm` reading, guards, faults, repair-vs-resample, McNemar, raw table, primary and secondaries, outcome | `mg_evidence entry analyze --entry E29` | cf73d7a7c; research.r7_equiv_e29 | e29.md |
| scripts/experiments/e29/analysis.py constants, DEVIATIONS | `mg_evidence entry describe --entry E29` | cf73d7a7c; research.r7_equiv_e29 (census) | e29.md |
| (new) tie count of the E29 primary | `mg_evidence tables render` numbers `E-29/ties_*` | cf73d7a7c; tools/evidence/tables.cpp; research.r7_equiv_e29, evidence.r7_claims (tables cases) | e29.md |
| scripts/experiments/e31/analysis.py | step list + tools/evidence/entries/e31.cpp | be00b2c31; research.r7_equiv_e31, research.r6_e31 (oracle) | e31.md |
| folds, related, catalog_commands, route_missing | e32.cpp route stage (`--stage route`) | 32609b617; research.r7_equiv_e32, research.r6_e32 (oracle) (tests row) | e32.md |
| call, album, pair_entry, ratios, scored, build_pairs, part2 | step list (calls) + e32.cpp replay over steps.json | 32609b617; research.r7_equiv_e32, research.r6_e32 (oracle) (tests row) | e32.md |
| calibrate, rate, t_interval, primary_p, part2_summary, not_estimable, grade | e32.cpp full stage | 32609b617; research.r7_equiv_e32, research.r6_e32 (oracle) (tests row) | e32.md |
| scripts/experiments/e34/analysis.py (arm_report, tally, analyze) | `mg_evidence entry analyze --entry E34` | bb4ffe063; research.r7_equiv_e34, research.r7_equiv_e34_failing_verdict, research.r6_e34 (oracle) | e34.md |
| scripts/experiments/e35/analysis.py (norm, interval, row, add, analyze) | `mg_evidence entry analyze --entry E35` | c9249abbb; research.r7_equiv_e35, research.r7_equiv_e35_failing_verdict, research.r6_e35 (oracle) | e35.md |
| scripts/experiments/e36/analysis.py (run_probes, message_count, cases_of, false_trips, content_sha, analyze) | `mg_evidence entry analyze --entry E36` | c1c244785; research.r7_equiv_e36, research.r7_equiv_e36_failing_verdict, research.r6_e36 (oracle) | e36.md |
| declaration, spec_class, summarise, zero_differences, analyse, primaries, source, analyze | tools/evidence/entries/e39.cpp (`entry analyze --entry E39`), MG-942 | d754d2101; research.r7_equiv_e39 | e39.md |
| stats.multiverse_dimensions / analyse_specification (zero_differences) | mg::xstats::multiversePreregistered, analyseSpecificationRow (src/analysis/experiment_stats_multiverse.cpp) | d754d2101; research.r7_equiv_e39 | e39.md |
| tests | research.r7_equiv_e39, research.r6_e39 (oracle) | d754d2101; research.r7_equiv_e39 | e39.md |
| scripts/experiments/e41/analysis.py (state, census_call, components, tally, analyze) | `mg_evidence entry analyze --entry E41` | aab571e1d; research.r7_equiv_e41, research.r7_equiv_e41_failing_verdict, research.r6_e41 (oracle) | e41.md |
| scripts/experiments/e42/analysis.py (set check, comparison, rates, mock summary, outcome) | `mg_evidence entry analyze --entry E42` (+ `entry step --step set/pair-fields`) | 32609b617; research.r7_equiv_e42, research.r7_equiv_e42_failing_verdict, research.r6_e42 (oracle) | e42.md |
| scripts/experiments/e43/analysis.py (analysis) | tools/evidence/entries/e43.cpp + include/midigenesis/analysis/level_summary.h | e78ff5677; research.r7_equiv_e43 | e43.md |
| scripts/experiments/e43/analysis.py (calls) | scripts/experiments/e43/analysis.py (step list) | e78ff5677; research.r7_equiv_e43 | e43.md |
| scripts/experiments/e44/analysis.py analysis functions | `mg_evidence entry analyze --entry E44`, `mg_evidence entry describe --entry E44`, helper step `mg_evidence entry step --entry E44 --step gate` | f0b876384; research.r7_equiv_e44 (row derived from the log's opening paragraph) | e44.md |
| scripts/experiments/e46/analysis.py (slope, void_reasons, analyze) | `mg_evidence entry analyze --entry E46` | fdb492417; research.r7_equiv_e46, research.r7_equiv_e46_failing_verdict, research.r6_e46 (oracle) | e46.md |
| scripts/experiments/e47/analysis.py (differences, tests, secondaries, raw table, outcome) | `mg_evidence entry analyze --entry E47` (+ `entry step --step notes`) | 32609b617; research.r7_equiv_e47, research.r7_equiv_e47_failing_verdict, research.r6_e47 (oracle) | e47.md |
| scripts/experiments/e48/analysis.py (verdicts, tallies, stage 2, consistency, outcome) | `mg_evidence entry analyze --entry E48` (+ `entry step --step set/stage1/texts/critic`) | 32609b617; research.r7_equiv_e48, research.r7_equiv_e48_failing_verdict, research.r6_e48 (oracle) | e48.md |
| scripts/experiments/e49/analysis.py (census, classes, summaries, outcome) | `mg_evidence entry analyze --entry E49` | 32609b617; research.r7_equiv_e49, research.r7_equiv_e49_failing_verdict, research.r6_e49 (oracle) | e49.md |
| catalog check | e50.cpp `catalog` stage | c237b0307; research.r7_equiv_e50 | e50.md |
| registry sort, build_items (seeding, first_error, apply_fix, safe) | e50.cpp `codes`, `seed`, `reachable`, `items` stages and the full replay | c237b0307; research.r7_equiv_e50 | e50.md |
| paired, raw_table, contrast, mcnemar, rates, outcome | e50.cpp full analysis | c237b0307; research.r7_equiv_e50 | e50.md |
| tests | research.r7_equiv_e50, research.r6_e50 (oracle) | c237b0307; research.r7_equiv_e50 | e50.md |
| scripts/experiments/e51/analysis.py (scoring, controls, kappa, disagreements, outcome) | `mg_evidence entry analyze --entry E51` (+ `entry step --step passages`) | 32609b617; research.r7_equiv_e51, research.r7_equiv_e51_failing_verdict, research.r6_e51 (oracle) | e51.md |
| the in-process exhaustive detector (validity / fixture generator import) | mg_core `detectV1` inside `entry analyze` | 32609b617; same | e51.md |
| scripts/experiments/e52/analysis.py | step list + tools/evidence/entries/e52.cpp | de64ad037; research.r7_equiv_e52, research.r6_e52 (oracle) | e52.md |
| loader filter, brief_targets | e56.cpp `plan` stage (cells with brief text, A4 cells) | 32609b617; research.r7_equiv_e56, research.r6_e56 (oracle) | e56.md |
| realise_and_score, a4_rows (calls) | step list (same argv) | 32609b617; research.r7_equiv_e56, research.r6_e56 (oracle) | e56.md |
| verdicts, passes, prompt_means, rate, pairing, a4_rows (rows), census, X8, outcome | e56.cpp full analysis | 32609b617; research.r7_equiv_e56, research.r6_e56 (oracle) | e56.md |
| tests | research.r7_equiv_e56, research.r6_e56 (oracle) | 32609b617; research.r7_equiv_e56, research.r6_e56 (oracle) | e56.md |
| scripts/experiments/e57/analysis.py `realised`, `judge`, rows, comparisons, shuffled control, key misses, genre, by-construction, X8, outcome | `mg_evidence entry analyze --entry E57` (e57.cpp, attributes_common.h) | 5059fac07; research.r7_equiv_e57 (P, S identical) | e57.md |
| scripts/experiments/e57/analysis.py `derangement` | attributes_common.h `derangement` (Sattolo over PyRandom) | 5059fac07; research.r7_equiv_e57 (shuffled control identical) | e57.md |
| scripts/experiments/e57/analysis.py constants, DEVIATIONS | `mg_evidence entry describe --entry E57` | 5059fac07; research.r7_equiv_e57 (census) | e57.md |
| scripts/experiments/e57/analysis.py `random_plan`, corpus loading, source check | unchanged in the step list (input preparation deciding the calls) | 5059fac07; research.r7_equiv_e57 (call log) | e57.md |
| loader filter, accepted cells, seeds | e58.cpp `plan` stage | 32609b617; research.r7_equiv_e58, research.r6_e58 (oracle) | e58.md |
| realise, metrics and adherence calls | step list (same argv) | 32609b617; research.r7_equiv_e58, research.r6_e58 (oracle) | e58.md |
| words, drift rows, causes, constructs, funnel, variance_split, outcome | e58.cpp full analysis | 32609b617; research.r7_equiv_e58, research.r6_e58 (oracle) | e58.md |
| tests | research.r7_equiv_e58, research.r6_e58 (oracle) | 32609b617; research.r7_equiv_e58, research.r6_e58 (oracle) | e58.md |
| scripts/experiments/e59/analysis.py `write_smf`, `make_control`, `triad`, `shape` | `studio lab control --kind constant\|arpeggio\|random --like REF.mid --seed S --out F.mid` (MG-919; library called by command: `lab control` writes the file with the same control-layout SMF writer, sd::writeControl, as `studio smf write --layout control` of the earlier MG-917 row; e59/analysis.py calls `lab control`) | f2c422deb; research.r7_equiv_e59 (pins S and I) | e59.md |
| scripts/experiments/e59/analysis.py `failed`, `realise`, `score`, `composite_of`, `directions` | `mg_evidence entry analyze --entry E59` (tools/evidence/entries/e59.cpp `Run`) | f2c422deb; research.r7_equiv_e59 (P failure records) | e59.md |
| scripts/experiments/e59/analysis.py `rank_auc`, `separation`, `table`, `analyze` outcome | `mg_evidence entry analyze --entry E59` (e59.cpp `rankAuc`, `Stats::separation`, `table`, `analyze`) | f2c422deb; research.r7_equiv_e59 (S identical) | e59.md |
| scripts/experiments/e59/analysis.py constants, DEVIATIONS, RAW_TABLE_NOT_REPRESENTABLE | `mg_evidence entry describe --entry E59` | f2c422deb; research.r7_equiv_e59 (census) | e59.md |
| scripts/experiments/e60/analysis.py case rows, rates, codes, per-workspace tables, outcome | `mg_evidence entry analyze --entry E60` | 7a2c44746; MG-947 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e60, research.r6_e60 | e60.md |
| case-set check and edit plan | `entry step --step cases\|plan` (tools/evidence/entries/e60.cpp; the case set comes from the `studio lab lock-cases` generator, analysis/lock_cases.cpp, in process; the earlier MG-929 row's `studio lab check-set --regenerate-from e60-cases`, analysis/case_sets.cpp, still exists but is not what the entry calls: annotated, not merged) | 7a2c44746; MG-947 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e60, research.r6_e60 | e60.md |
| per-case loop | step list | 7a2c44746; MG-947 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e60, research.r6_e60 | e60.md |
| scripts/experiments/e63/analysis.py `realise` (row part), `verdicts`, prompt rows, misses | `mg_evidence entry analyze --entry E63` (e63.cpp, attributes_common.h) | 9669cef1e; research.r7_equiv_e63 (P, S identical) | e63.md |
| scripts/experiments/e63/analysis.py derangement, secondaries, Holm, primary bootstrap, MDE, outcome | `mg_evidence entry analyze --entry E63` | 9669cef1e; research.r7_equiv_e63 | e63.md |
| scripts/experiments/e63/analysis.py constants, DEVIATIONS, RAW_TABLE_NOT_REPRESENTABLE | `mg_evidence entry describe --entry E63` | 9669cef1e; research.r7_equiv_e63 (census) | e63.md |
| scripts/experiments/e63/analysis.py holdout check, sealed lookup, `brief_attrs`, `text_attrs`, E57 recorded read | unchanged in the step list (input preparation deciding the calls) | 9669cef1e; research.r7_equiv_e63 (call log) | e63.md |
| scripts/experiments/e64/analysis.py analysis functions | `mg_evidence entry analyze --entry E64`, `mg_evidence entry describe --entry E64`, helper steps `mg_evidence entry step --entry E64 --step perturbations\|writer` | f0b876384; research.r7_equiv_e64 (row derived from the log's opening paragraph) | e64.md |
| scripts/experiments/e65/analysis.py (discover, retarget, realise, rate, analyze) | `mg_evidence entry analyze --entry E65`, `entry step --entry E65 --step presets` | 9902d664c; research.r7_equiv_e65, research.r7_equiv_e65_failing_verdict, research.r6_e65 (oracle) | e65.md |
| scripts/experiments/e06/analysis.py `bar_ticks`, `geometry`, `windows`, `lock_window`, `far`, `pick`, `concurrent_target`, `case_changes`, `rt_setup` | `mg_evidence entry step --entry E06 --step plan` (e06.cpp) | 2d27b35b2; research.r7_equiv_e06 (pinned geometry, P, S) | e06.md |
| scripts/experiments/e06/analysis.py `cli_apply`, `mcp_apply`, `run_pair`, `present`, `locked_material`, `lock_id_of`, `refusal_class` | `mg_evidence entry analyze --entry E06` | 2d27b35b2; research.r7_equiv_e06 (P scenarios, refusal classes) | e06.md |
| scripts/experiments/e06/analysis.py `rate`, `false_refusal`, `summarize`, outcome | `mg_evidence entry analyze --entry E06` | 2d27b35b2; research.r7_equiv_e06 (result identity) | e06.md |
| scripts/experiments/e06/analysis.py `make_cases`, cases.json check | `studio lab lock-cases --mode e06` + `entry step --step cases` (current code: e06/analysis.py and e06.cpp call `lab lock-cases`; the earlier MG-929 row's `studio lab check-set --manifest cases.json --regenerate-from e06-cases` still exists but is not what the entry calls: annotated, not merged) | 2d27b35b2; research.r7_equiv_e06 (lock-cases equals cases.json) | e06.md |
| scripts/experiments/e06/analysis.py constants | `mg_evidence entry describe --entry E06` | 2d27b35b2; research.r7_equiv_e06 (census) | e06.md |
