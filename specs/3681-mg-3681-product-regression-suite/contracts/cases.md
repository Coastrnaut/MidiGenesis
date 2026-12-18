# MG-3681 case table

There are three statuses:

- **guarded**: every named ctest is unlabeled for the gate, so test-product runs it, and `regress.labels` checks
  that.
- **covered by**: another feature delivers the guard.
- **blocked**: no product guard exists yet, and the owning feature is named.

The guarded list in tests/cli/regress_cases.txt is the machine-readable copy of the guarded column.

| Case | Status | Guard (ctest) | Product guard |
|---|---|---|---|
| silent_140 | guarded | regress.silent_140, analysis.must_sound_silent | MG-3678 core silentNew (`studio sound check`, analysis/must_sound.h) |
| 141 | guarded | regress.length_141, analysis.must_sound_lengths | MG-3678 core lengthCheck (`studio sound check`, analysis/must_sound.h) |
| term set | guarded (invariance and lead refusal) | regress.term_set, mgl.chart_headroom | `terms_equal_O` pass with nothing missing after edits; a silent lead refused (`chart.analysis.lead`). The fail branch cannot be planted from a chart edit (the term set is fixed per dialect and weights); accept.py's own term-set check stays Python |
| CRLF lineage | blocked | none | needs a C++ rule-hash byte-form check (owner: the accept port, MG-3678 line) |
| mixed add/remove, net zero | guarded (Python-backed) | cli.experiment_atomic_bundles | review category 181 |
| R8-5 boundary list | gap (Python-only) | core.experiment_witness, cli.score_audit (windows_only) | review_evidence and accept thresholds |
| warm-cache overwrite, overwritten cold receipt | blocked on MG-3650 | none | cache_state and an immutable cold receipt are not built |
| credit hash, 134 credit-only | guarded | regress.credit_only, cli.factory_binding | `binding.midi_mismatch` |
| 102-style hand edit | guarded | cli.factory_record, core.factory_record | `factory.record_mismatch`, `factory.record_unrecorded` |
| unrecorded override | guarded | cli.factory_post, cli.factory_rebuild | post reads overrides only from record events (an override without an event never counts); `factory.rebuild_builder` |
| silent fallback | guarded | test_simple_mode | `ai.verb.not_connected` |
| 006 ties | gap (Python-only) | cli.term_explanation (windows_only), core.experiment_controller | term_explanations tie |
| 058 order | guarded | core.chart_lossless | `chart.write.order` |
| 124 linked controls | guarded | core.experiment_controller, core.replay_cache | experiment controller |
| 147 lost term | gap (Python-only) | cli.term_explanation (windows_only) | term_explanations refusal |
| 511/512/513 and 4096/4097 bundles | gap (Python-only split) | cli.experiment_atomic_bundles | chart_review parts and groups |
| interrupted writes | guarded | core.revision_store_recovery, export.bundle_safety | revision store recovery, atomic bundle writes |
| stale parent, pointer races | guarded | core.experiment_controller, core.revision_store_lease | `experiment.stale_parent`, `experiment.stale_plan` |
| missing or short evidence | guarded | regress.short_evidence, cli.factory_binding, core.factory_record | `binding.receipt_missing`, `binding.receipt_mismatch`, `factory.record_chain` |
| alias migration | blocked | none | no mg.gen.cell/1 reader and no `factory migrate` yet |
| route fallback | guarded | regress.route_fallback, core.factory_run | `factory.route_mismatch`: a real route other than the arm's is refused before any send (follow-up fix) |
| join counted as first pass | guarded | regress.join_first_pass | post `first_pass` false and `joined_reply` (MG-3657 amendment 001) |
| 112 title refusal | guarded | core.factory_run | `refused_by_model` gives held |
| 148 repair | guarded | cli.factory_post | `factory.repair.no_owner_order` |
| timeout | guarded | core.factory_run, core.experiment_controller | class timeout, state uncertain; `limit.wall_seconds` |
| rebuild provenance | guarded | cli.factory_rebuild, core.factory_rebuild | `factory.rebuild_builder`, `factory.record_unrecorded` |
| mixed arm | guarded | core.factory_run, core.experiment_arm | `factory.mixed` |
| uncertain retry | guarded | core.factory_run, core.factory_watch | `factory.uncertain`, `factory.runner_gone` |
| historical and private replays | rule | none in the suite | the suite reads dev fixtures and planted files only (FR-004) |
