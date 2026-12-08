# Data model: MG-913

- **SourceList**: schema `midigenesis.r6.corpus_sources.v1`; sources [{id, kind ∈ six kinds, path, provider?, date?}];
  scan_roots [dir]; prompt_sets {holdout, preregistration}?; frozen {sidecar name: sha256}; default_output_caps
  {provider: {tokens, source}}.
- **Record**: id (`cell:MG-286:arm:prompt:seed`, `call:ID`, `stage:MG-642:campaign:stem`, `session:ID`), kind, source,
  file, provider, model, date, label (`recorded <model|unrecorded-model|offline> <date>`), arm, prompt, seed, status,
  mgl_sha256, midi_sha256, plan_file, plan_sha256_ok, requests, repairs, input/output/reasoning tokens, millis,
  stop_reasons, max_tokens, usd, grade (bindable|unbindable), reason, shares_plan_with, duplicate_files (sorted).
  Validation: identity unique; an equal later copy is collapsed; a differing one refuses the load.
- **Census**: schema `midigenesis.r6.corpus_census.v1` as corpus.py census().
- **Sidecar**: schema `midigenesis.r6.prompt_attributes.v1`, rule r6-attr-1, prompts [{id, tempo, key_tonic, mode,
  metre, genre}]; check outcome equal|differs with reasons.
- **Taxonomy**: schema `midigenesis.r6.mgl_error_taxonomy.v1`; attempts (id, source, kind, provider, label, grade,
  turn first|repair, next, diagnostics [{code, locator, field}], class, uncoded) folded into codes, unregistered,
  families and records.
- **HoldoutCheck**: schema `midigenesis.r6.holdout_check.v1`; outcome ∈ sealed, holdout_files_unexpected,
  holdout_files_missing, holdout_hash_mismatch, unseal_not_after_freeze, unseal_not_committed, verified; files,
  set_sha256, problems (sorted), not_estimable (missing/mismatch), unseal_commit, evidence_source_commit, excluded.
  Errors: io (exit 3), malformed (exit 5).
