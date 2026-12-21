# Implementation Plan: Served and pinned model shown and recorded everywhere

**Branch**: `feat/g-privacy` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/3798-mg-3798-served-and-pinned-model-everywhere/spec.md`

## Summary

The session audit and the factory run record already carry both names. Three writers name only one of them: the table of
calls (served only), the factory cell record (served only) and the direct call record (pinned only). Each gains the
missing field. One Qt-free check reads any of the five outputs and reports an entry with only one name. The studio's
connection check text names both. A draft records the pinned name today and the
served one nowhere: the reply of a provider now hands it on, the draft keeps it when it differs, and the comparison shows
it.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: the core JSON type; Qt 6 for the studio text only

**Storage**: existing JSON records; new fields are additions, no migration

**Testing**: CTest programs, one in the studio runner and two in the core runner

**Target Platform**: Windows x64 (record); Linux and macOS development

**Project Type**: desktop application with command line tools

**Performance Goals**: none

**Constraints**: older records stay readable; records whose names are equal keep their bytes where the spec says so; no
provider contact

**Scale/Scope**: 3 record writers, 1 check, 1 text, 1 provenance field, 3 reply types

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Pass: C++ and CMake only |
| II Offline, deterministic core | Pass: the check is Qt-free; the core does not link Qt |
| III Optional integrations | Pass: no new contact, consent unchanged |
| V Honest verification | Pass: planted answers and planted faults, named as such |
| VI No unsupported claims | Pass: "not reported" is said when no name came back |
| VII Provenance and privacy | Pass: this is the aim; no key, hint or request text is added |

After Phase 1: unchanged.

## Project Structure

```text
specs/3798-mg-3798-served-and-pinned-model-everywhere/
  spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, analysis.md
  contracts/model-names.md, checklists/requirements.md, checklists/records.md
include/midigenesis/ai/model_names.h, src/ai/consent/model_names.cpp   the check and the shared wording
include/midigenesis/ai/audit.h, src/ai/consent/audit.cpp               "not reported" mark; table of calls
src/cli/studio/studio_audit.cpp                                        the table's published schema
src/ai/factory/factory_run.cpp                                         cell record: pinned name
src/ai/api_verb_route.cpp                                              direct call: both names on the closing line
include/midigenesis/orchestration/candidate_store.h                    served name of a draft
src/orchestration/candidates/candidate_store.cpp, src/orchestration/compare_metrics.cpp
include/midigenesis/orchestration/{variant_jobs,contextual_actions,revision_request}.h   served name in a reply
src/orchestration/{variants/variant_jobs,contextual_actions,revision_request}.cpp         handed to the stored draft
src/gui/ai_connection.cpp                                              the studio's reply names the served model
src/gui/provider_studio.cpp                                            connection check text
tests/core_standalone/model_names_check.cpp                            backlog.r8_347.ac03, ac04
tests/gui/test_served_model_text.cpp                                   backlog.r8_347.ac02
tests/privacy_provider.cmake, tests/qt/CMakeLists.txt                  registrations
```

**Structure Decision**: the check lives beside the audit, because the audit defines what served and pinned mean.

## Complexity Tracking

None.
