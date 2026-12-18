# Statistics Rules Checklist: Per-genre and all-genre metric statistics from the Lakh scores

**Purpose**: Unit tests for the requirements of MG-3705 (corpus hand-off, tiers, thresholds, statistics, determinism,
privacy, attribution, refusals)
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is implemented.

## Corpus hand-off from MG-3704

- [x] CHK001 - Is it stated which feature applies each corpus rule of rules sections 1 and 8, so no rule is applied twice? [Completeness, Spec §FR-005]
- [x] CHK002 - Is the source of the artist key and the fold specified, with an explicit ban on recomputing them? [Clarity, Spec §FR-006, Clarifications]
- [x] CHK003 - Is the join between corpus.tsv and the score table defined (key, both directions, duplicates)? [Clarity, Spec §FR-007, Contract lakh-stats-command]
- [x] CHK004 - Are the required corpus.tsv and table columns named, with what happens when MG-3704's final names differ? [Completeness, Contract lakh-score-table, Assumption]
- [x] CHK005 - Is the handling of files whose score row failed defined, including where they are counted? [Coverage, Spec §FR-008]
- [x] CHK006 - Is it specified how selection.json's counts reach the output (copied unchanged or recomputed)? [Clarity, Spec §FR-009]

## Label tiers

- [x] CHK007 - Are T1, T2 and T3 defined with their precedence, so each file has exactly one tier? [Clarity, Spec §FR-011]
- [x] CHK008 - Is the T3 counting base (which files' labels count toward an artist's majority) stated? [Clarity, Spec §FR-011]
- [x] CHK009 - Are the T3 thresholds (at least 3 labelled tracks, at least 70%) stated with their inclusive bounds? [Measurability, Spec §FR-011]
- [x] CHK010 - Is the treatment of CD2 lines with a minority label specified (kept in T2 and counted)? [Completeness, Spec §FR-011]
- [x] CHK011 - Is it required that the genre list is read from the CD2C file and not assumed? [Completeness, Spec §FR-012]
- [x] CHK012 - Is the shared-artist-name error source addressed with a reported count or proxy? [Coverage, Edge Cases]

## Status thresholds and tiers

- [x] CHK013 - Are the 200 and 100 boundaries inclusive and unambiguous for all three statuses? [Clarity, Spec §FR-013]
- [x] CHK014 - Is the tier set chosen for a descriptive genre defined, not only for a profile genre? [Completeness, Spec §FR-013, Clarifications]
- [x] CHK015 - Is the thin flag defined as a function of status, consistently with AC-2? [Consistency, Spec §FR-014]
- [x] CHK016 - Is the condition for T1-only quantiles beside a wider tier set stated? [Clarity, Spec §FR-015]
- [x] CHK017 - Is the Last.fm n rule stated, and is the conflict with rules 7's wording resolved and recorded? [Conflict, Spec §FR-020, Clarifications]
- [x] CHK018 - Is it explicit that Last.fm sets never carry a profile status? [Completeness, Spec §FR-020]

## Statistics definitions

- [x] CHK019 - Is the quantile definition (type 7, known values only) specified? [Clarity, Spec §FR-016]
- [x] CHK020 - Is the bootstrap fully specified (unit, resamples, interval, level, seed)? [Clarity, Spec §FR-017]
- [x] CHK021 - Are fold rows defined (fit set, held-out counts below P5 and above P95)? [Completeness, Spec §FR-018]
- [x] CHK022 - Is the case of too few known values (all unknown, fewer than 2) defined for quantiles and fold rows? [Edge Case, Edge Cases]
- [x] CHK023 - Is a fold-fit set falling under 100 files handled without breaking the privacy floor? [Edge Case, Contract file, research R11]
- [x] CHK024 - Is the all-genre population defined (labelled and unlabelled), and is the optional all-Lakh block kept apart with its bootstrap unit stated? [Clarity, Spec §FR-019]

## Determinism and versioning

- [x] CHK025 - Is byte identity defined by concrete formatting rules (key order, rounding, number form, null, no timestamps)? [Measurability, Spec §FR-023]
- [x] CHK026 - Is versioning of the statistics file defined (schema version, file name, no rewrite of v1)? [Completeness, Spec §FR-024]
- [x] CHK027 - Is the rules file pinned by sha256, with the route for a later amendment? [Traceability, Spec §FR-002, Input]

## Privacy and dataset boundary

- [x] CHK028 - Is the list of identifiers that must never appear in the output complete (path, name, MD5, track, song id, title, artist name and key)? [Completeness, Spec §FR-022, Contract file]
- [x] CHK029 - Is a minimum population size for any non-count statistic stated? [Clarity, Spec §FR-022]
- [x] CHK030 - Is it required that the build, tests and gates never read the dataset, with tests on synthetic inputs? [Completeness, Spec §FR-003]
- [x] CHK031 - Do error messages avoid leaking input paths or identifiers? [Coverage, Contract lakh-stats-command]

## Attribution and claims

- [x] CHK032 - Are S1261-S1264 named with licence and citation, and is S1264's research-only, non-commercial licence carried into the Last.fm block? [Completeness, Spec §FR-021, §FR-020]
- [x] CHK033 - Is the interpretation ("not a quality measure") required in the file? [Coverage, Contract file, Constitution VI]

## Refusals and acceptance

- [x] CHK034 - Is every refusal named with its exit code and the no-partial-output rule? [Completeness, Spec §FR-025, Contract lakh-stats-command]
- [x] CHK035 - Are AC-1..AC-4 each traced to a measurable success criterion? [Traceability, Spec §SC-001..SC-003]
- [x] CHK036 - Is the expected-tier comparison defined so that a difference is reported, never corrected by a rule change? [Clarity, Spec §SC-005, Edge Cases]
- [x] CHK037 - Is "no metric value change" stated in a verifiable form? [Measurability, Spec §FR-004, §SC-006]

## MG-3706 hand-off (added 2026-12-18)

- [x] CHK038 - Is every field MG-3706's FR-002 consumes specified, under its name, with its population (rotation 0 fit files)? [Completeness, Spec §FR-016..FR-018, §FR-026..FR-028, §SC-007]
- [x] CHK039 - Are all five rotations required with the held-out counts MG-3707's coverage report needs, and is the joint coverage split stated? [Coverage, Spec §FR-018, wording note]
- [x] CHK040 - Is the computed time defined without breaking byte identity? [Consistency, Spec §FR-023, §FR-028]
- [x] CHK041 - Is the source of the lead median pitch and of the lead rule named, with the behaviour when absent? [Clarity, Spec §FR-027, Contract lakh-score-table]

## Notes

- Review 2026-12-18 (agent, against spec, plan and contracts): 31 items met as written; 6 fixed in the spec first:
  CHK003 (duplicate paths in FR-007), CHK022 (fewer than 2 known values in any population), CHK023 (`fit_too_small`
  in FR-018), CHK028/CHK031 (artist key and error messages in FR-022), CHK033 (interpretation sentence in FR-021),
  CHK034 (full refusal list with codes in FR-025).

- `/speckit-implement` reads checklist state but does not change markers.
