# Parity record: MG-873 (retire round6_bootstrap.py, speckit_feature.py, premerge_check.py, baseline_check.py)

This is the record the spec (User Story 3, SC-002, SC-003, SC-005) refers to. The logs it names are local evidence under
`.autonomy/evidence/MG-873/parity/` (gitignored since the owner's 2026-12-05 rule); their SHA-256 values are listed so a
copy can be checked.

## 1. Base

Branch `feat/mg-873-790-ledger-b-pipeline` at `af078bbb1` (main `5d11ef85` plus the merge of
`feat/mg-776-786-evidence-pipeline`). The differential runs below ran on that tree with the four scripts still present
and the slot's Release `mg_ledger` (MG-839/840 ports, unchanged since).

## 2. Differential run (both tools), then recording

| Driver | Cases | Result | Log (local) | SHA-256 of the log |
|---|---|---|---|---|
| tests/ledger_cpp/bind_diff.cmake (`mg_ledger bind` against `speckit_feature.py`) | 12 + cutover_docs | all SAME (exit, stdout, stderr, every written file) | bind_diff.log | `e59116b5db3048a009e42d4013d612c072d6b6a7bcb38e87ccdc9a5f5976571f` |
| tests/ledger_cpp/baseline_negative.cmake -DPARITY=ON (`mg_ledger baseline` against `baseline_check.py`) | 14 | all SAME (exit and defect lines) | baseline_negative.log | `9054c693ee4a3de5545ef8f37edd46bccf0d947e15bf0307bfaf041c7a07784c` |
| tests/r6/process/premerge_freshness.cmake (`mg_ledger premerge check`, slot hook, against `premerge_check.py`) | 26 | every compared case SAME; `replay_edited_gated_spec` skipped by both (no gated feature with a later spec edit on that tree); 4 slot-hook rows are mg_ledger-only checks | premerge_freshness.log | `29dc01f961f913ccc87124b51ff51b2c1c3318b711b2302080a475024eab756d` |
| tests/r6/process/merge_order.cmake (`mg_ledger premerge order`) | 5 | all SAME | merge_order.log | `105d8c6b2e4b487807522cfc1d41627a1bdb181dcf04d8fc27109c32b6524b73` |
| tests/r6/process/spec_frozen.cmake (`mg_ledger premerge frozen`) | 13 | every compared case SAME; `lint_reports_frozen_drift` is mg_ledger-only (lint) | spec_frozen.log | `89d1e3cb7a296c635970dac37d013f161dcb0a96f75357466b0e1e89610f6735` |
| tests/ledger_cpp/round_diff.cmake (`mg_ledger round`; no Python side since MG-870) | all | all CHECKED | round_diff.log | `ff23054828bfcd108af061c8f52bf807afe67430452075ebc924ef5f9ca8406a` |

Right after these runs, on the same tree, the fixtures were recorded with `-DRECORD=ON`:

| Fixture set | Files | Normalization (contracts/fixture-format.md) |
|---|---|---|
| tests/ledger_cpp/expected/bind/ | 12 (one per case; cutover_docs checks the docs and has no fixture) | @ROOT@ (plain, forward-slash and JSON-escaped), @NOW@ for a new start time; Spec Kit template outputs by name only |
| tests/r6/process/expected/premerge_freshness/ | 16 | @SCRATCH@, @REPO@, @REV@ for every lower-case hex token of 7+ characters, seconds as x.x |
| tests/r6/process/expected/merge_order/ | 5 | same |
| tests/r6/process/expected/spec_frozen/ | 11 | same |

Cases that run against the repository itself (CWD = REPO: `repository_head_fast`, `repository_slot_hook_args`,
`repository_round6_specs_frozen` and the slot rows) keep their expected exit codes and get no fixture, because their
output depends on the live tree. `baseline_negative` keeps expected exit codes and lines instead of fixtures: its
defect lines depend on which local evidence exists (owner 2026-12-05, `.autonomy/evidence/` is local only). The
premerge driver runs were repeated after recording and matched their fixtures both times (abbreviated commit ids, which differ per run, are masked as @REV@).

## 3. Perturbation check (SC-005)

One byte changed in `tests/ledger_cpp/expected/bind/ledger_hit.txt` (first line `exit 0` to `exit 90`) and in
`tests/r6/process/expected/premerge_freshness/bad_feature_id.txt` (`exit 2` to `exit 92`): `governance.r6_ledger_cpp_bind_diff`
and `governance.r6_premerge_freshness` both failed naming the case; both files were restored with `git checkout` and
both tests pass again.

## 4. Test names (ctest -N)

`ctest -N` before (base tree build, 1364 names) and after (1374 names): no name removed; the 10 added names
(`governance.r6_holdout_after_freeze`, `governance.r6_holdout_unsealed`, `governance.r6_pipeline_{not_run,order,plan,reuse}`,
`research.r6_e13`, `research.r6_e13_loader_parity`, `research.r6_e14`, `research.r6_e15`) come from the step-0 merge of
`feat/mg-776-786-evidence-pipeline`, not from this feature. The five premerge-family tests are now registered outside
the `if(Python3_FOUND)` block, so they also run on a machine without Python.

## 5. Deliberate behaviour changes

| Item | Before | After |
|---|---|---|
| baseline page header and STALE hint | named `python -I scripts/baseline_check.py report` | `mg_ledger baseline report` / `mg_ledger baseline check`; docs/lab/engineering/rounds/round2/baseline.md regenerated; the 12 report fixtures re-recorded (only the baseline page hash lines changed) |
| round amend hints (round.cpp, round_amend6.cpp) | named `round6_bootstrap.py amend-apply` | `mg_ledger round amend apply [--amendment X]`; extend/65 fixture re-recorded |
| premerge help | "C++ port of premerge_check.py" | states the script was retired by MG-873 |
| bind usage error | `speckit_feature.py: ...` | `mg_ledger: bind needs a feature id` (exit 1 kept) |
| guard (mg_repo_check no-python-tooling) | four temporary MG-873 entries | entries dropped; the four names join the deleted-script rule for guarded docs; self-test plants each |

## 6. Kept texts (grep audit, T018)

`git grep` for the four names over CMake files, tools/, cmake/, scripts/ and the guarded docs leaves only:

- C++ header comments naming the port origin (`tools/ledger/{baseline,bind,premerge,round}.{h,cpp}`,
  `commands.cpp`, `reports_cli.cpp`, `validate.cpp`): history of the port, kept so the code can be read beside the
  archived scripts;
- `tools/ledger/round.cpp` plan-section header ("Generated by `python -I scripts/round6_bootstrap.py ..."): it is part
  of the committed docs/lab/engineering/rounds/round6/round6-plan.md section that `round` regenerates byte for byte;
  changing it would rewrite a frozen plan text (clarification 2);
- the premerge message prefixes `premerge_check check: OK` and `premerge_check: ERROR` (clarification 3; slot scripts
  and gate logs match them);
- the guard's deleted-script list and its self-test plants (`tools/repo_check/checks/no_python_tooling.cpp`);
- driver header comments that say what each test replaced (tests/ledger_cpp/*.cmake, tests/r6/process/*.cmake,
  tests/governance/CMakeLists.txt, tests/ledger_cpp/CMakeLists.txt);
- scripts/README.md "Removed by MG-873" paragraph;
- historical records (ledger notes, archived round plans, earlier specs and reports), never edited.

## 7. Per-case tables (copied from the local parity reports)

### bind_diff

| Case | Expected exit | mg_ledger exit | python exit | Verdict | Files compared |
|---|---|---|---|---|---|
| ledger_hit | 0 | 0 | 0 | SAME | 25 |
| plan_fallback_emdash | 0 | 0 | 0 | SAME | 25 |
| plan_fallback_hyphen | 0 | 0 | 0 | SAME | 25 |
| nonascii_name | 0 | 0 | 0 | SAME | 25 |
| unknown_id | 2 | 2 | 2 | SAME | 21 |
| unknown_archived_only | 2 | 2 | 2 | SAME | 21 |
| started_kept | 0 | 0 | 0 | SAME | 25 |
| started_from_record | 0 | 0 | 0 | SAME | 25 |
| first_bind_wins | 0 | 0 | 0 | SAME | 25 |
| started_not_object | 0 | 0 | 0 | SAME | 25 |
| started_empty_value | 0 | 0 | 0 | SAME | 25 |
| started_bad_json | 0 | 0 | 0 | SAME | 25 |
| cutover_docs | 0 | 0 | - | ok | CLAUDE.md, CONTRIBUTING.md, docs/guides/build.md |

### baseline_negative

| Case | Expected exit | mg_ledger exit | baseline_check.py exit | mg_ledger defect lines | baseline_check.py defect lines | Verdict |
|---|---|---|---|---|---|---|
| clean_copy_passes | 0 | 0 | 0 |  |  | SAME |
| changed_state | 1 | 1 | 1 | HISTORY MG-050 record differs from frozen digest | HISTORY MG-050 record differs from frozen digest | SAME |
| changed_check | 1 | 1 | 1 | HISTORY MG-077 record differs from frozen digest | HISTORY MG-077 record differs from frozen digest | SAME |
| removed_record | 1 | 1 | 1 | HISTORY MG-012 missing<br>HISTORY order: MG-001..MG-136 must be the first 136 records | HISTORY MG-012 missing<br>HISTORY order: MG-001..MG-136 must be the first 136 records | SAME |
| inserted_record | 1 | 1 | 1 | HISTORY MG-020 duplicated<br>HISTORY order: MG-001..MG-136 must be the first 136 records | HISTORY MG-020 duplicated<br>HISTORY order: MG-001..MG-136 must be the first 136 records | SAME |
| altered_evidence_byte | 1 | 1 | 1 | EVIDENCE-HASH .autonomy/evidence/MG-097/20261130T035733Z/configure.log<br>EVIDENCE-HASH .autonomy/evidence/MG-097/20261130T035733Z/configure.log<br>EVIDENCE-HASH .autonomy/evidence/MG-097/20261130T035733Z/configure.log<br>EVIDENCE-HASH .autonomy/evidence/MG-097/20261130T035733Z/configure.log<br>EVIDENCE-HASH .autonomy/evidence/MG-097/20261130T035733Z/configure.log<br>EVIDENCE-HASH .autonomy/evidence/MG-097/20261130T035733Z/configure.log<br>EVIDENCE-HASH .autonomy/evidence/MG-097/20261130T035733Z/configure.log<br>EVIDENCE-HASH .autonomy/evidence/MG-097/20261130T035733Z/configure.log | EVIDENCE-HASH .autonomy/evidence/MG-097/20261130T035733Z/configure.log<br>EVIDENCE-HASH .autonomy/evidence/MG-097/20261130T035733Z/configure.log<br>EVIDENCE-HASH .autonomy/evidence/MG-097/20261130T035733Z/configure.log<br>EVIDENCE-HASH .autonomy/evidence/MG-097/20261130T035733Z/configure.log<br>EVIDENCE-HASH .autonomy/evidence/MG-097/20261130T035733Z/configure.log<br>EVIDENCE-HASH .autonomy/evidence/MG-097/20261130T035733Z/configure.log<br>EVIDENCE-HASH .autonomy/evidence/MG-097/20261130T035733Z/configure.log<br>EVIDENCE-HASH .autonomy/evidence/MG-097/20261130T035733Z/configure.log | SAME |
| truncated_evidence | 1 | 1 | 1 | EVIDENCE-HASH .autonomy/evidence/MG-123/20261130T043122Z/configure.log | EVIDENCE-HASH .autonomy/evidence/MG-123/20261130T043122Z/configure.log | SAME |
| absent_evidence_passes | 0 | 0 | 0 |  |  | SAME |
| digest_snapshot_mismatch | 1 | 1 | 1 | DIGEST snapshot 0000000000000000000000000000000000000000 != plan baseline 02681fa5ccf1978354631bf47395f907f1d179cc | DIGEST snapshot 0000000000000000000000000000000000000000 != plan baseline 02681fa5ccf1978354631bf47395f907f1d179cc | SAME |
| tampered_digest_value | 1 | 1 | 1 | HISTORY MG-007 record differs from frozen digest | HISTORY MG-007 record differs from frozen digest | SAME |
| report_written | 0 | 0 | 0 | wrote docs\lab\engineering\rounds\round2\baseline.md and .autonomy\baseline\reconciliation.json | wrote docs\lab\engineering\rounds\round2\baseline.md and .autonomy\baseline\reconciliation.json | SAME |
| report_current | 0 | 0 | 0 | reconciliation report current | reconciliation report current | SAME |
| stale_report_detected | 1 | 1 | 1 | STALE reconciliation report: run `python -I scripts/baseline_check.py report` | STALE reconciliation report: run `python -I scripts/baseline_check.py report` | SAME |
| freeze_refuses_overwrite | 2 | 2 | 2 | refusing to overwrite .autonomy\baseline\round1-records.json (use --force deliberately) | refusing to overwrite .autonomy\baseline\round1-records.json (use --force deliberately) | SAME |

### premerge_freshness

| Case | Expected exit | mg_ledger exit | python exit | mg_ledger defect lines | python defect lines | Verdict |
|---|---|---|---|---|---|---|
| replay_edited_gated_spec | 1 | skipped | skipped | - | - | skipped |
| repository_head_fast | 0 or 1 | 0 | 0 | 0 | 0 | SAME |
| repository_slot_hook_args | 0 or 1 | 0 | 0 | 0 | 0 | SAME |
| unknown_revision | 2 | 2 | 2 | 0 | 0 | SAME |
| clean_branch_passes_fast | 0 | 0 | 0 | 0 | 0 | SAME |
| edited_gated_spec_is_stale | 1 | 1 | 1 | 1 | 1 | SAME |
| edited_gated_spec_json | 1 | 1 | 1 | 0 | 0 | SAME |
| edited_checklist_and_removed_plan | 1 | 1 | 1 | 2 | 2 | SAME |
| unticked_checklist_item | 1 | 1 | 1 | 1 | 1 | SAME |
| unticked_after_merge_without_feature | 0 | 0 | 0 | 0 | 0 | SAME |
| unticked_after_merge_named_feature | 1 | 1 | 1 | 1 | 1 | SAME |
| round6_pass_feature_in_scope | 1 | 1 | 1 | 1 | 1 | SAME |
| round6_scope_from_900 | 0 | 0 | 0 | 0 | 0 | SAME |
| round6_scope_all | 1 | 1 | 1 | 1 | 1 | SAME |
| branch_predating_merged_feature | 0 | 0 | 0 | 0 | 0 | SAME |
| edit_after_merging_main_is_stale | 1 | 1 | 1 | 1 | 1 | SAME |
| wording_note_accepted | 0 | 0 | 0 | 0 | 0 | SAME |
| wording_note_ledger_ref_without_note | 1 | 1 | 1 | 1 | 1 | SAME |
| unreadable_ledger | 2 | 2 | 2 | 0 | 0 | SAME |
| bad_feature_id | 2 | 2 | 2 | 0 | 0 | SAME |
| slot_check_refuses_stale | nonzero | 1 | 1 | 1 | 1 | SAME |
| slot_release_refused | nonzero | 1 | 1 | 1 | 1 | SAME |
| slot_release_keeps_branch | feat/mg-701-x | feat/mg-701-x | - | - | - | - |
| slot_check_passes_after_revert | 0 | 0 | 0 | 0 | 0 | SAME |
| slot_release_detaches | 0 | 0 | - | 0 | - | - |
| slot_detached_after_release | HEAD | HEAD | - | - | - | - |

### merge_order

| Case | Expected exit | mg_ledger exit | python exit | mg_ledger defect lines | python defect lines | Verdict |
|---|---|---|---|---|---|---|
| golden_last_input_order | 0 | 0 | 0 | 0 | 0 | SAME |
| golden_last_reversed_input | 0 | 0 | 0 | 0 | 0 | SAME |
| options_before_branches | 0 | 0 | 0 | 0 | 0 | SAME |
| unknown_branch | 2 | 2 | 2 | 0 | 0 | SAME |
| no_branch | 2 | 2 | 2 | 0 | 0 | SAME |

### spec_frozen

| Case | Expected exit | mg_ledger exit | python exit | mg_ledger defect lines | python defect lines | Verdict |
|---|---|---|---|---|---|---|
| untouched_gated_spec | 0 | 0 | 0 | 0 | 0 | SAME |
| edit_of_gated_spec | 1 | 1 | 1 | 1 | 1 | SAME |
| edit_of_gated_spec_rev_before | 0 | 0 | 0 | 0 | 0 | SAME |
| edit_of_tasks_or_new_file | 1 | 1 | 1 | 2 | 2 | SAME |
| referenced_amendment | 0 | 0 | 0 | 0 | 0 | SAME |
| unreferenced_amendment | 1 | 1 | 1 | 1 | 1 | SAME |
| badly_named_amendment | 1 | 1 | 1 | 1 | 1 | SAME |
| pass_without_revision | 1 | 1 | 1 | 1 | 1 | SAME |
| default_range_is_round6 | 0 | 0 | 0 | 0 | 0 | SAME |
| all_reports_round5_drift | 1 | 1 | 1 | 1 | 1 | SAME |
| ledger_file_option | 1 | 1 | 1 | 1 | 1 | SAME |
| lint_reports_frozen_drift | 1 | 1 | - | 1 | - | - |
| repository_round6_specs_frozen | 0 | 0 | 0 | 0 | 0 | SAME |
