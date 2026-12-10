# Data model: MG-1013

## Option set
| Option | Default | Effect | Constraint |
|---|---|---|---|
| MIDIGENESIS_BUILD_TOOLS | ON | adds tools/ (repo_check, ledger, musicxml_xsd, job_run) | required when tests ON |
| MIDIGENESIS_BUILD_RESEARCH_TOOLS | ON | adds tools/evidence (mg_evidence_lib, mg_evidence, mg_evidence_poll) | only with tools ON; required when tests ON |
| MIDIGENESIS_BUILD_TESTS | ON | existing | needs both above |
| MIDIGENESIS_BUILD_QT | ON | existing | - |
| MIDIGENESIS_WARNINGS_AS_ERRORS | ON | existing; now also for oracles | - |

## Pending documentation list (core-only check)
- docs/lab/engineering/rounds/round3/design/tokens.json
- docs/lab/engineering/rounds/round3/design/icons/ (prefix)
- docs/lab/engineering/rounds/round4/ux/ia-catalogue.json (found by the test-first run)
Owner MG-1018; emptied when the resources move lands.

## Planted projects (in WORK)
- incremental: leaf.cpp -> libleaf; shared.h included by leaf.cpp and app_a.cpp; app_a links libleaf; app_b links
  libleaf; app_c independent.
- oracle warnings: oracle_warn.cpp (unused local), oracle_clean.cpp.
- FP trees: copy of scanned CMake files with one planted flag each.
