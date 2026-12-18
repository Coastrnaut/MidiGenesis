# Tasks: MG-3614 (F07) catalogue overlap and gaps

Table: `tests/catalog/overlap.tsv`, one row per registered id (292), joined from the F04 census, the F05 source review,
the F06 profile runs and the semantic-diversity pair report.

- [x] T001 Classify every id: distinct function 220, shared code with distinct parameters 48, defect fixed in F05 14,
  distinct with a corrected claim 10. Equivalent behaviour: 0.
- [x] T002 Differential check: no two profiles produce byte-identical output on all four synthetic lanes; no consolidation
  is recommended and legacy names stay.
- [x] T003 Keep filters (11 policy selectors) separate from direct edits (175 profiles, 3 policy actions).

## Findings (open, for later items)

- F07-1: 13 profiles change nothing on the four synthetic lanes, so their effect is unverified by F06/F09:
  `at_sparse_comping_response`, `at_stride`, `ax_phase_shift`, `bi_call_response`, `bi_chromatic_walk`, `clave_son`, `gv_ghost_variation`, `motif_metric_displacement`, `motif_rational_augmentation`, `ornamented_phrase`, `ot_octave_doubling`, `pc_call_response`, `rg_metric_displacement`.
  Each needs a supplied fixture with a matching event or pulse.
- F07-2: 97 ids carry a claim that no test exercises (gap "untested claim" in the table, from the F05 review).

## Spec Kit tasks added 2026-12-17 (after the gated T001-T003 and findings, which stay as gated)

Design documents: spec.md, plan.md, research.md, data-model.md, quickstart.md. Retrospective: tasks are ticked only
after verification against the table and its inputs.

### Phase 1: Setup

- [X] T004 Join the F04 census, the F05 review slices, the F06 profile table and the MG-253 pair report (tests/resources/generated/catalog/semantic-diversity.md) in C:/GIT/MidiGenesis-tmp/f-programme/F07/overlap.py (outside git)

### Phase 2: User Story 1 - One classified row per ID (Priority: P1)

- [X] T005 [US1] Write one row per census ID with the columns "id, class, primary_category, flags, shared_code_with, close_output_pairs(<0.75), same_profile_effect_on_4_lanes, gaps, recommendation" to tests/catalog/overlap.tsv (292 rows)
- [X] T006 [US1] Set independent flags (generator, direct-edit profile, direct-edit profile (attack motion), filter (policy selector), direct edit (policy action)) so all 47 attack-motion IDs are class profile, in tests/catalog/overlap.tsv

### Phase 3: User Story 2 - No consolidation without proof (Priority: P1)

- [X] T007 [US2] Set recommendation "keep" or "consolidate: no (no differential proof)" for every row with close or identical-effect peers, in tests/catalog/overlap.tsv

### Phase 4: User Story 3 - Every gap named (Priority: P1)

- [X] T008 [US3] Name "profile changes nothing on the four synthetic lanes" for every F06 profile with no changed run and "untested claim" for every ID whose F05 untested_claims value is not empty, "none" or "-", in tests/catalog/overlap.tsv

### Phase 5: Polish

- [X] T009 Confirm the committed table equals the private twin C:/GIT/MidiGenesis-tmp/f-programme/F07/overlap.tsv and that no private input is tracked in git, per quickstart.md

### Dependencies

T004 → T005 → T006/T007/T008 → T009. T001-T003 (gated) describe the same table's classification results.

### Verification notes (2026-12-17)

- T004: the private join reproduces the gated table byte for byte (d5c9964f..., equal to 40cb389c5) from the current
  inputs.
- T005/T006/T007: 292 rows, IDs unique; categories 220/48/14/10; flags 11 filters, 3 actions, 47 attack-motion (all
  class profile); recommendations keep 266, "consolidate: no (no differential proof)" 26.
- T008: failed first. The join skipped F05 untested_claims values containing the word "untested", so 6 IDs had no gap
  (cnf_fugal_exposition, lsys_algae_rhythm, pell_rhythm, poisson_onsets, thue_morse_rhythm, tintinnabuli). Fixed in the
  private join (overlap.py now 83327439face4e84805a3b09ef1407424957865fbf72ee74e991377776d56bcc; the old script and table
  are kept beside it as *.bak-3dfe8f526) and the table regenerated: 103 "untested claim" gaps and 13 no-change profiles.
  The gated finding F07-2 above (97) is kept as written; the current count is 103.
- T009: tests/catalog/overlap.tsv now equals the private twin
  (9d77c9246e58f861380267d1ad58809209294079d402cfac1995fcae7cecd8d2); no reader of the table exists in the repository;
  no private input is tracked in git.
