# Converge record: MG-2701 (group 15 builder, first look; the converge that counts is run by another agent)

Date 2026-12-24. Commit: the group 15 branch tip named in the report. Outcome: PART. Built: US1 (grouping, ac01, ac02),
US2 (suppression, ac03), US4 (similar sections and the verse-repeat flag, ac05, ac06). Not built: US3 (the MGL copies of
the 24 frozen R6-004 songs and the flag-rate table, ac04) and US5 (per-representation goldens, ac07): they read frozen
fixtures and add golden files, and were left for a later part. No user PATH: the spec names no CLI or MCP route.

Entry points (no binary entry point): src/analysis/near_duplicates.cpp `groupIdenticalCandidates` :50,
`suppressNearDuplicates` :88, `similarSections` :144, `similarSectionsText` :182.

| Item | Code | Registered test (labels) | Status |
|------|------|--------------------------|--------|
| FR-001 identical notes grouped, ties apart | :50-71 | backlog.r8_428.ac01, ac02 (tier_gate) | met |
| FR-002 suppression walk, top kept | :88-123 | backlog.r8_428.ac03 | met |
| FR-003 copies and flag-rate table | not built | none | open |
| FR-004 section pairs, unknown, never "copy" | :144-180, text :182 | backlog.r8_428.ac05 | met |
| FR-005 verse-repeat flag with threshold | :176 | backlog.r8_428.ac06 | met |
| FR-006 per-representation goldens | not built | none | open |
| FR-007 read-only; MG-743 functions unchanged | module apart | core.r6_simrepr_* green (test-b1.log) | met |
| FR-008 no registry row | none added | (by reading) | met |
| SC-007 240 candidates under 1 s | timed in ac03 | backlog.r8_428.ac03 | met |

```
PATH   none (no CLI or MCP route in the spec); the checks run the library through mg_core_tests
INPUT  made-up ranked pools and a four-section song built in the check
SEES   (JSON/text) one group of six named 039; shortlist {1, 3} with 2 near 1 at 1.0; "verse 1 (bar 1) ~ verse 2 (bar 9): interval 1.000 ... -- verse repeat (threshold 0.8)"
STORED nothing
KILL   not applicable
NOT    the word "copy" never appears; thresholds outside (0, 1] are refused with originality.bad_options
TEST   backlog.r8_428.ac01, ac02, ac03, ac05, ac06 (gate tier)
```
Planted faults: planted-mg2701-grouping-disabled, -suppression-never-drops, -empty-section-reads-zero,
-verse-repeat-never-flagged.
