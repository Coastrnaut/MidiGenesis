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
