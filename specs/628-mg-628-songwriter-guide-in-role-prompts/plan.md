# Implementation Plan: Songwriter guide in role prompts

**Branch**: `feat/mg-628-songwriter-guide-prompts` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/628-mg-628-songwriter-guide-in-role-prompts/spec.md`

## Summary

The MG-625 prompt catalogue (`midigenesis/orchestration/prompt_kit.h`, the single prompt store) gains new versioned,
SHA-256-pinned entries adapted from the research songwriter guide (docs/lab/songwriter-guide.md, EP-18):
`songwriter.guide` v1 (role-agnostic craft rules), `mgl.reference.songwriting` v1 (model-reference additions: theme
length rule, whole-mix register layout with range minimums, avoid list), five part excerpts `songwriter.role.<role>` v1
(form, melody, bass, rhythm, orchestrator), the historical commentary prompt `role.commentary.system` v1 (byte-identical
to the inline MG-206 text used since by every specialist) and `role.commentary.system` v2 (v1 plus the part excerpt), and `plan.system` v3 (the
v2 rules plus a pointer to the guide). The AI song flow's specialist stage consults the five generation specialists
with role prompt v2; every other commentary caller keeps v1. The planner composes v3 (`plan.system` v3 + guide + MGL
model reference + songwriting rules) only when `PlanPromptOptions::version == 3`; the default stays v2. A plan-quality
A/B protocol (v2 control vs v3 guide) is a contract document checked by `scripts/songwriter_guide_ab_check.py`
(CTest `docs.songwriter_guide_ab_mg628` plus a negative self-test); it lists owner-capped real runs separately.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX, CMake presets; Python 3 for the protocol checker

**Primary Dependencies**: none new; mg_core (orchestration prompt kit, mgl examples)

**Storage**: none. No persisted format changes; plan prompt options are not serialized (verified: `llm_song_plan.cpp`
does not write `PlanPromptOptions`)

**Testing**: new core standalone `songwriter_guide_check` (composed planner prompt pins v1/v2/v3, historical role
prompt equivalence, excerpts, avoid-list agreement, size budgets, planner v3 request through a mock provider, specialist
stage requests through a recording mock provider); `prompt_kit_check` gains the new pins (old pins untouched); Python
checker for the protocol. Regressions: `core.prompt_kit*`, `core.llm_song_plan`, `core.refused_plan`, specialist, role,
orchestration, provider, audit tests, `governance.*`/`docs.*`.

**Target Platform**: Windows x64 **Project Type**: desktop app + Qt-free core library

**Performance Goals**: none beyond NFR-002/003 (prompt sizes); prompt composition is string concatenation

**Constraints**: core Qt/network-free; no real provider calls; old prompt versions byte for byte

**Scale/Scope**: 10 new catalogue entries; 3 product call sites (planner composition, specialist stage, commentary)

## Constitution Check

- I Native toolchain: C++20/MSVC/CMake only. PASS
- II Offline deterministic core: pure text in mg_core; nothing contacts a provider. PASS
- III Safe optional integrations: provider path, consent and budget unchanged; only request text differs. PASS
- IV MIDI correctness: no generation change. PASS
- V Test-first: red-phase log `.autonomy/evidence/MG-628/red-phase.log` before implementation. PASS
- VI No unsupported claims: A/B defined, not run; planner default unchanged; no benefit wording. PASS
- VII Provenance/licence: guide is project-authored (MIT); each entry names its source; no artist names. PASS
- Studio 2.0: no workspace data touched; proposals path unchanged; locks unchanged. PASS

Post-design re-check: PASS (no new storage, no network, no new UI).

## Interfaces

```cpp
// prompt_kit.h (additions)
inline constexpr int kRolePromptVersionHistorical = 1;  // role.commentary.system v1
inline constexpr int kRolePromptVersionGuide = 2;       // v1 + songwriter.role.<role>
const std::vector<std::string>& songwriterGuideRoles();   // form_specialist, melody_specialist, bass_specialist,
                                                          // rhythm_specialist, orchestrator
const PromptEntry* songwriterRoleExcerpt(std::string_view role);  // newest songwriter.role.<role>; nullptr otherwise
// v2 + excerpt when `guideRole` has one, else v1; falls back to v1 text if rendering fails.
std::string roleCommentarySystem(std::string_view roleTitle, std::string_view guideRole = {});
// The planner system prompt of a version: v1/v2 = plan.system + "\n\n" + mgl::modelReference() (unchanged);
// v3 = plan.system v3 + "\n\n" + songwriter.guide + "\n\n" + mgl::modelReference() + "\n\n" + mgl.reference.songwriting.
// Unknown versions -> v2.
std::string composedPlanSystemPrompt(int version);

// llm_song_plan.h
inline constexpr int kPlanPromptVersionGuide = 3;  // MG-628 arm B; opt-in, default stays kPlanPromptVersionKit

// specialist_util.h (detail)
std::string providerCommentary(const RoleContext&, const std::string& roleTitle, const Json& brief, Provenance&,
                               std::string_view guideRole = {});
```

Thread/transaction boundaries: none new; the catalogue is a function-local static built once (thread-safe init).
Data migration: none (recorded request digests of old runs stay valid; new specialist requests have new digests).

## Fixture / oracle

- Oracle for byte-for-byte reproduction: SHA-256 of `composedPlanSystemPrompt(1)` / `(2)` and of the v1 role prompt for
  a fixed title, captured from main (ee966d21) in the red phase before any source change, plus the unchanged
  `mgl::kModelReferenceSha256` and all 19 MG-625 pins.
- Specialist fixture: the MG-614 four-track MGL plan pattern, recording mock provider (no network).

## Negative / security / accessibility tests

- Pin mismatch prints id, version, actual hash. Unknown plan version -> v2. Unknown role -> v1. No rendered request
  contains `{{`. Texts contain no URLs, user paths, key-shaped text or imitation wording. Protocol checker mutations:
  drop a brief, drop an arm, change a pin, add a results section, add a benefit claim, drop the owner-capped section,
  mark a capped run approved. Accessibility: no UI change (not applicable).

## Project Structure

### Documentation (this feature)

```text
specs/628-mg-628-songwriter-guide-in-role-prompts/
├── plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/songwriter-prompts.md   (catalogue additions and composition contract)
├── contracts/ab-protocol.md          (plan-quality A/B, defined not run, owner-capped runs listed)
└── checklists/requirements.md, checklists/prompts.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/prompt_kit.h       new entries API (above)
src/orchestration/prompt_kit.cpp                      texts + composition
include/midigenesis/orchestration/llm_song_plan.h     kPlanPromptVersionGuide
src/orchestration/llm_song_plan.cpp                   use composedPlanSystemPrompt; accept version 3
src/orchestration/specialist_util.h / .cpp            providerCommentary(guideRole) via catalogue
src/orchestration/specialist_stage.cpp                pass the role as guideRole
tests/core_standalone/songwriter_guide_check.cpp      (new)
tests/core_standalone/prompt_kit_check.cpp            new pins (minimal edit to an MG-625 file)
tests/round5_songwriter_guide.cmake                   (new, included from tests/CMakeLists.txt)
scripts/songwriter_guide_ab_check.py                  (new)
.autonomy/evidence/MG-628/                            red phase, logs, hash record
```

**Structure Decision**: extend the MG-625 catalogue module; no second prompt store.

## Complexity Tracking

None.
