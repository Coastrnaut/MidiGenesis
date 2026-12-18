# Quickstart: verify MG-3611

From a Release build (agent-ninja presets, through the build token):

1. `ctest --preset agent-ninja-release -R "^catalog\.(f04_census|f10_metadata_negative)$"` passes.
2. From a copy of mg_core_tests.exe outside any slot or gate tree:
   `mg_core_tests catalog_metadata_tool census-check <repo>` prints
   `census: 292 historical, 292 registered, added -, removed -, duplicates -, disabled -`,
   `census classes: profile 175, action 3, selector 11, other 103`,
   `census: 292 ids reconciled one-to-one, 0 duplicates`.
3. `mg_core_tests catalog_metadata_tool census-report <repo> <scratch>/census.tsv` prints `census report: 292 rows`;
   the status column holds only `registered` at the audit revision.
4. `mg_core_tests catalog_metadata_tool metadata-selftest` ends with `metadata selftest: all N checks passed`
   (includes duplicate historical ID, duplicate registration, missing registration, addition and disabled row).

## Re-verification (2026-12-18, slot-6, feat/mg-3611-3680a)

Base: proto/1217 04e217e1b, Release build. `/speckit-converge` found no gaps, and tasks.md is unchanged (T001-T012 hold).

Results:
- `catalog.f04_census` passes: 293 historical, 293 registered, 0 added, 0 removed, 0 duplicates, 0 disabled.
- `catalog.f10_metadata_negative` passes (25 checks).
- `census-report` writes 293 rows, all "registered".

The registry has grown from 292 to 293 ids: seq_recurrence was added by MG-3643, and fixtures.json was regenerated in
8ed8996b1.

Class counts are now profile 204, action 2, selector 1, other 86 (SC-002 recorded 175/3/11/103). Twenty-nine ids
gained MG-3645 re-pitch adapters. The class rule puts "profile" first, so those ids are now classed as profile. The
rule is unchanged, and the counts still sum to the registered count.

That reclassification was written into tests/catalog/metadata.json without rows in metadata-migrations.json. MG-3617
FR-4 asks for such rows. This is reported to the lead and is not an MG-3611 gap.
