# Implementation Plan: a campaign job's seed is named as having no effect, or refused (MG-4138)

**Branch**: `fix/album-job-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Version 1 campaign files keep every byte they produce today (campaign.json, checkpoint.json, best.mid, result.json); when a
job gives `seed`, the run prints one "campaign note: " line per such job on standard error and campaign_report.json gains a
`notes` list. Version 2 files refuse a job's `seed` (shorthand or `request.seed`) with `campaign.seed_ignored` (exit 5),
before any file is written, and their copy campaign.json and result.json hold no request seed. build.md describes both.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang presets)
**Primary Dependencies**: mg_core only (src/evolution is Qt-free); the `midigenesis` CLI
**Storage**: the campaign folder (campaign.json, checkpoint.json, jobs/<id>/{best.mid,result.json}, campaign_report.json)
**Testing**: CTest, one `cmake -P` script on the real `midigenesis campaign` command (tests/cli/campaign_seed.cmake)
**Target Platform**: Windows x64 (record), Linux and macOS (development)
**Project Type**: library plus command line
**Performance Goals**: the test runs small synthetic campaigns (population 4, generations 1), well under 300 s
**Constraints**: the MG-986 pins (core.r7_campaign_identity) and tests/fixtures/campaign_small.json stay unchanged; the
checkpoint and report schemas keep version 1; no MGL schema or grammar change
**Scale/Scope**: about 50 lines in src/evolution/campaign.cpp and campaign.h, 5 lines in src/cli/main.cpp, one test, build.md

## Code places read for the spec

Moved here from spec.md on 2026-12-25 (Input and Assumptions), read at fb5dd0b012:

- src/evolution/campaign.cpp:153: the campaign runner gives each job's `evolutionSeed` to the evolution.
- src/evolution/evolution.cpp:35: the evolution replaces the job's request seed by its own seed for every candidate.
- src/evolution/campaign.cpp:250: any version other than 1 is refused with `campaign.bad_version`, exit 4.
- docs/guides/build.md:454-461: the guide shows `seed` and `evolutionSeed` without saying which counts.
- tests/core/CMakeLists.txt (core.r7_campaign_identity, MG-986) and cmake/campaign.cmake (the fixed list of report keys).
- src/evolution/staged_campaign.cpp: staged campaigns with their own `seed`, out of scope.

## Constitution Check

- Qt-free core: the change is in src/evolution (mg_core) and src/cli; no Qt include. PASS
- Offline default: no provider, no network; the test runs the offline CLI. PASS
- Preserve historical fixture hashes: version 1 output bytes are unchanged except campaign_report.json, which no pin covers
  (core.r7_campaign_identity pins campaign.json, checkpoint.json~timing, best.mid and result.json~timing). PASS
- Every requirement has a test on the user's way with a planted fault. PASS (contract C-3)
- No silent fallback: version 2 refuses instead of ignoring; version 1 announces. PASS

Re-checked after design: unchanged.

## Project Structure

```text
include/midigenesis/evolution/campaign.h   CampaignConfig.version, CampaignConfig.seedNotes, CampaignReport.notes
src/evolution/campaign.cpp                 campaignFromJson (versions 1 and 2, notes, refusal), campaignToJson, execute, reportToJson
src/cli/main.cpp                           cmdCampaign prints the report's notes on standard error
tests/cli/campaign_seed.cmake              the acceptance script (four parts, two planted faults)
tests/cli/CMakeLists.txt                   registers cli.campaign_seed
docs/guides/build.md                       the campaign file section
```

**Structure Decision**: existing files only, plus one test script.

## Complexity Tracking

None. Version 2 is in proportion: it reuses the same parser with one version branch (research R-1).
