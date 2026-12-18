# Tasks: Per-song lead-lane map for the industrial titles (MG-3684)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/lead-map.md, quickstart.md
**Tests**: the spec's success criteria need them (SC-001..004), so test tasks are included.

## Phase 1: Setup

- [x] T001 Derive resources/factory/industrial/lead-lanes.tsv from Music's proposed table (read only, sha256 418f6e01…) and the O charts' sha256: header `title<TAB>lane<TAB>source_sha256<TAB>reason`, 200 rows sorted by title, LEAD for the 196 with a `SOUND LEAD` line, `unknown` for 009, 049, 070, 170; LF ends, final LF; no chart text
- [x] T002 Add kind `factory.leadmap` to cmake/MidiGenesisResources.cmake (allowed kinds; embed rows routed to the embedded text table with factory.guide/factory.harness; header comment) and the row `factory.leadmap.industrial` (consumer mg_core, mode embed, sha256) to resources/MANIFEST.json

## Phase 2: Foundational

- [x] T003 Declare LeadEntry, LeadMap, readLeadMap (error code `lead_map.format`), findLead and industrialLeadMap in include/midigenesis/analysis/lead_map.h
- [x] T004 Implement them in src/analysis/lead_map.cpp ("title: three digits, unique"; "lane: letters/digits or `unknown`"; "source_sha256: 64 lower-case hex"; "reason: non-empty, no tabs"; header exact) and add it to the mg_core sources (src/CMakeLists.txt or the analysis source list)

## Phase 3: User Story 1 - score a title on its pinned lead (P1)

**Independent test**: a synthetic chart analyzed with `--lead-title` equals the `--lead-lane` report plus `lead_map`.

- [x] T005 [US1] Option `lead_title` in chart::analyzeChart (src/analysis/chart_analysis.cpp): industrial only, exclusive with lead_lane (`chart.analysis.lead_title`), resolve via the embedded map, mapped -> the lane path as for lead_lane, add the `lead_map` section (title, lane, state, source_sha256, map_sha256, source_matches); the output schema allows `lead_map`
- [x] T006 [US1] `--lead-title` param (lead_title, pattern three digits) in src/cli/studio/studio_chart.cpp analyze catalog and pass-through; CLI refusal of title+lane and funk as studio.usage.chart
- [x] T007 [P] [US1] Core test tests/analysis/lead_map_check.cpp (planted maps: every refusal; embedded map 200 rows, 196 LEAD, 4 unknown, sha256 equals the manifest row) registered in tests/analysis/CMakeLists.txt as analysis.lead_map
- [x] T008 [US1] CLI test tests/cli/chart_lead_title.cmake: synthetic industrial chart, `--lead-title 001` vs `--lead-lane LEAD` equal metrics and composite, lead_map mapped, source_matches false; a mapped title on a chart whose LEAD lane is silent is refused (chart.analysis.lead, US1 scenario 3)

## Phase 4: User Story 2 - unknown titles unscored (P1)

- [x] T009 [US2] unknown/absent titles in src/analysis/chart_analysis.cpp: leads empty, melody metrics unknown, state unknown|absent, lane null (no fallback lane)
- [x] T010 [US2] Extend tests/cli/chart_lead_title.cmake: 009 unknown, 999 absent (melody unknown, leads []), funk refused exit 2, title+lane refused exit 2, `1` refused exit 2; report without a title unchanged

## Phase 5: User Story 3 - accept.py reads the same map (P2)

- [x] T011 [US3] scripts/experiments/review/accept.py: contract lead `map` resolved from the manifest row's path after a sha256 check; errors per contracts/lead-map.md; verdict `lead_map`; docstring
- [x] T012 [US3] Cases in scripts/experiments/review/tests/accept_test.py: mapped, unknown, absent, stale (temp manifest copy), funk, bad title

## Phase 6: Polish

- [x] T013 Regenerate the CLI catalog and reference docs (tests/resources/generated/reference/cli/*.md, studio.py api block) and docs/cli/README.md note
- [x] T014 Local check on Music's charts (not committed): 196 `--lead-title` reports equal the `--lead-lane LEAD` reports; record counts in quickstart.md
- [x] T015 Targeted tests (analysis.lead_map, cli chart tests, accept tests, resources/governance catalog tests) pass

## Dependencies

T001-T002 -> T003-T004 -> US1 (T005-T008) -> US2 (T009-T010); US3 (T011-T012) needs only T001-T002. Polish last.

## Parallel examples

T007 beside T005-T006; US3 beside US1/US2.

## Implementation strategy

MVP = US1 + US2 (the product side); US3 then gives accept.py the same file.
