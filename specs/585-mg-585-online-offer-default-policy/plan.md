# Implementation Plan: MG-585 Online-offer default policy

**Branch**: `585-mg-585-online-offer-default-policy` (agent worktree branch) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/585-mg-585-online-offer-default-policy/spec.md`

## Summary

Replace the "offline only by default" rule with the owner's online-offer default: the studio offers AI first, contacts
nothing before the person accepts (and gives the consent the MG-486 rule requires), announces every move to offline and
never switches providers automatically. Deliverables: a Qt-free policy object in `mg_core` (`mg::ai::OnlineOfferPolicy`),
a per-user choice store in the GUI layer, a studio smoke flag that holds the window with the offer pending, an offline
probe `pre-acceptance` command registered in CTest, the constitution amendment (2.1.0 -> 2.2.0) and updated privacy,
provider operations and AI composer guides with a docs checker.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX), Python 3 standard library for probes and checkers

**Primary Dependencies**: `mg_core` only for the policy (no Qt, no network); Qt 6 Core/Widgets for the settings store and
the smoke flag; existing `mg::ai::consentRequired` (MG-486)

**Storage**: per-user QSettings key `ai/onlineOffer/choice` (`undecided` | `ai` | `offline`); no workspace data, no
secrets

**Testing**: Qt-free `core_standalone` check (runs in the core-only preset), Python docs checker, offline probe
`pre-acceptance` CTest on the built studio, extended `tests/scripts/test_offline_probe.py`

**Target Platform**: Windows x64 desktop

**Project Type**: desktop application (native Qt Widgets studio + Qt-free core)

**Performance Goals**: none beyond existing (policy calls are constant time); no timing benchmarks (lead rule)

**Constraints**: zero outbound connections before acceptance; announcements free of secrets, e-mail addresses and prompt
text; core stays Qt/network free

**Scale/Scope**: one policy object per studio window; 6 fallback reasons; 5 modes

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: MSVC/CMake presets only. |
| II Local-first, offline core | Pass: the core still works fully offline; the policy is pure C++ with no I/O. Offline composing stays one action away. |
| III Safe optional integrations | **Amended** (MINOR, 2.2.0): "Offline is default" becomes "AI is offered first; nothing is contacted before the person accepts; consent recorded; offline fallback always announced; no automatic provider switch; no automatic resend of uncertain requests". Owner amendment 2026-12-01 is the rationale. |
| IV MIDI correctness | Not affected. |
| V Test-first evidence | Pass: red logs before implementation under `.autonomy/evidence/MG-585/`. |
| VI Honest claims | Pass: the probe is a polling observer with a stated blind spot; no real provider is contacted; mocks labelled. |
| VII Privacy | Pass: no secrets in stored choice or announcements; checked by the core test. |
| Studio 2.0 rules | Pass: reopening cannot trigger requests (each session starts with contact refused). |

Post-design re-check: unchanged (no violations; no complexity tracking needed).

## Project Structure

### Documentation (this feature)

```text
specs/585-mg-585-online-offer-default-policy/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/online-offer-policy.md   # C++ interface, settings key, smoke flag, probe CLI
├── checklists/requirements.md, checklists/review.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/online_offer.h      # new: policy interface (mg_core)
src/ai/online_offer.cpp                    # new: implementation (globbed into mg_core)
src/gui/online_offer_store.h/.cpp          # new: QSettings load/save of the choice (Qt layer)
src/gui/main.cpp                           # --smoke-offer-pending flag (prints the policy state, holds 1.5 s)
scripts/offline_probe.py                   # new `pre-acceptance` command + pure verdict function
scripts/online_offer_docs_check.py         # new: docs/constitution checker
tests/core_standalone/online_offer_check.cpp
tests/round4_online.cmake                  # new: registers MG-585/586 tests (one include line in tests/CMakeLists.txt)
tests/scripts/test_offline_probe.py        # pre-acceptance verdict fixtures
.specify/memory/constitution.md            # amendment 2.2.0
docs/guides/{privacy-security,provider-operations,ai-composer}.md
docs/release/offline-regression.md         # names the new pre-acceptance probe command
```

**Structure Decision**: Single native project; the policy sits beside the MG-486 consent rule in `src/ai` (part of
`mg_core`). Test registration goes into a new `tests/round4_online.cmake` to keep files disjoint from parallel Round 4
agents (only one include line touches the shared `tests/CMakeLists.txt`).

## Design

### Thread and transaction boundaries

The policy is a value object owned by the GUI thread (the window). It performs no I/O. The settings store reads/writes
the choice text on the GUI thread. No workspace transaction is involved: the choice is a per-user preference, not song
data (spec non-goal), so "all edits through durable workspace" does not apply to it.

### Data migration

No previous key exists. An absent key reads as `undecided` (the new default: AI offered). Users who never touched a
provider therefore see the offer once; nothing is contacted. Existing consent records (MG-171) are not migrated or
changed; they are still needed in addition to acceptance.

### Integration with existing pipeline

The provider factory and consent gates stay unchanged (FR-012). The policy is the earlier gate that decides whether
the studio may start any provider path at all; connect flows (MG-587..591) call `accept()`, `mayContact()`, `connected()`
and `fallback()`; MG-586's start screen calls `chooseOffline()` and shows `mode()`.

### Proof of zero outbound connections before acceptance

`midigenesis_studio --smoke-offer-pending` builds the window exactly as a normal start, constructs the policy from the
stored choice, prints `online-offer: mode=<id> contact=refused reason=<code>` and quits after 1.5 s. The probe command
`offline_probe.py pre-acceptance --studio EXE --qt-bin DIR --out JSON` runs it under the IP Helper observer with the
proxy sink and scrubbed environment, and passes only with exit 0, the state line present with `contact=refused`,
0 violations and 0 proxy attempts. CTest: `release.offline_pre_acceptance`.

### Tests (fixture / oracle)

- Core check: decision table (mode x provider kind x remote x consent) against an independent oracle written in the test;
  2,000 random operation sequences checking the invariants (offline/fallback modes always have an announcement; no
  automatic switch ever succeeds; contact only after accept in this policy instance); choice text round trip and
  fail-closed parsing of damaged values; announcement texts never contain `sk-ant-`, `@` or the prompt fixture text.
- Probe: pure `pre_acceptance_verdict()` fixtures (clean, external endpoint, proxy attempt, missing state line,
  `contact=allowed`, non-zero exit) in `test_offline_probe.py`.
- Docs checker: required statements present, forbidden "offline is default" claims absent, constitution version 2.2.0
  with an amendment note.

## Complexity Tracking

None.
