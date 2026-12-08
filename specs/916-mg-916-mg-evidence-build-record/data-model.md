# Data model: MG-916

- **CheckVerdict** (schema mg.evidence.build_check/1 in the envelope; fields as evidence.py): check
  record|after-products|configurations, outcome ok|pre_freeze|record_incomplete|history_missing|build_input_after_freeze|
  predecessor_open|checked_list_differs|absolute_path_in_record|fp_split_wrong|qt_split_wrong|compiler_differs|
  built_outside_bin_root|parser_inputs_undecided|runner_check_failed, problems [text].
- **FreezeVerdict** (schema midigenesis.r6.evidence_build_freeze.v1): commit (40 hex), outcome
  preconditions_ok|refused_commit_not_on_main|refused_preconditions|refused_parser_inputs, problems [text], checked
  [{id, state, revision|null}] and parser_inputs {prompt_key_parser_fix, prompt_tempo_parser_fix: {decision,
  merge_commit, commit_checked}} when ok.
- **Record** (read only): RECORD_FIELDS and CONFIG_FIELDS of evidence.py; configurations exactly release,
  core-release, fp-fast-probe.
