# Implementation Plan: MG-4314 A text for an AI is never cut silently

**Branch**: `feat/mg-4314-never-cut-silently` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4314-mg-4314-never-cut-silently/spec.md`

## Summary

The privacy layer stops shortening texts. It measures each message after private data was replaced. When one is over the
limit, or was too long to be checked, the layer refuses the request with `privacy.text_too_long` before anything behind it
runs. The default limit rises from 20,000 to 400,000 bytes. Budgets that stand in front of the layer ask it first. The texts
in the program and the public pages say "refused" and no longer "cut".

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new. The rule is in the Qt-free core; the chain and the windows use Qt 6.

**Storage**: no change of a stored format. The send report is kept in memory only and gets the schema `mg.ai.send_report/2`.

**Testing**: CTest with the project's own check programs; Qt Test, offscreen, for the chain and the windows.

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: desktop application with a core library, command line programs and an MCP server

**Performance Goals**: the question "would this be refused?" does the same work as one privacy pass (below 50 ms for 400,000
bytes on the machine of record is expected; not measured yet)

**Constraints**: no wording that is sent changes; requests with messages up to 20,000 bytes stay the same byte for byte; the
core never links Qt; no network in tests

**Scale/Scope**: 14 routes and 8 senders in the core (research.md, section 2)

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Result |
|---|---|
| I. Native toolchains | Passes: no new tool or dependency. |
| II. Local-first, offline, deterministic core | Passes: the rule is a pure function in the core. Nothing new is contacted. |
| III. Modular engines, safe optional integrations | Passes: one default method on the provider interface; providers that do not know it behave as before. |
| IV. Verified MIDI correctness | Not touched. |
| V. Proportionate, honest verification | Passes: one test for each route class, with counted requests and bookings and a planted old default. |
| VI. Honest quality, no unsupported claims | Passes: the pages stop to say what is not true. |
| VII. Provenance, privacy, licence | Passes: a text that cannot be checked is refused, not sent as a remark. The refusal's message holds sizes only, no text. |

Checked again after the design: no change.

## Design

### The rule in the core

- `RedactionReport` gets the size of the longest message (`longestText`), its place (`longestPlace`), the limit
  (`textLimit`) and `withheld` (a text was too long to be checked). `tooLong()` is true when the longest message is over the
  limit or a text was withheld. `truncated` stays for the two builders of a song context that shorten on purpose.
- `sanitizeRequest` fills these fields and never shortens.
- `textTooLongFailure(report)` makes the refusal: kind "policy refused", no HTTP status, not to be repeated.
- `ModelProvider::refusalBeforeSend(request)` answers "would this request be refused before anything is booked?". The default
  answer is "no". `PrivacyFilteredProvider` answers for raw media and for the length, with the code that `send` uses.
  `SongScopedProvider`, the provider chain, the run gate of the Composer and the budget wrappers pass the question on.
- `PrivacyPolicy::maxTurnChars` keeps its name and gets the default `kMaxTextBytes` = 400,000.

### Budgets outside the chain

- `ApiVerbRoute::preview` asks the provider. Both the window's transport and `send` call `preview` before consent is asked,
  money is reserved or a record is opened. `send` calls it before the check for consent.
- The shared budget, the role output budget, the campaign and the repeat policy ask before they reserve.
- The Composer roles, AI Vary and the task router do not count this refusal as a call.

### What the person sees

- The tab AI verbs, the Create page and Compose already show or will show the failure's message. AI Regenerate, Vary and
  Revise store the reason with the failed action and show it. Compose with AI shows the message for this code.
- `adviseFailure` gets an entry for the code, so that the advice is not "destination not allowed".
- The payload view, the privacy summary, the send report and the public pages use the new wording.

### Other places

- `studio critique s5a` refuses a plan over 48,000 bytes with `studio.critique.plan_too_long` (exit code of the other
  refusals of this command).
- `ToolLoopEvent` gets `shortenedFrom`: the full size of an answer that the loop shortened, 0 otherwise.
- `PersistentAuditProvider` names an attempt only when the send made a new one.

### Merge with the next batch

`integ/round3-small` changes the same files in other places (research.md, section 6). The changes here stay small and apart
from its lines. After main is merged: correct "Long texts are cut" and the sentences around it in
`docs/guides/privacy-security.md`, and add the new code to the condition in `ai_song_flow.cpp` that chooses which messages are
shown.

## Project Structure

### Documentation (this feature)

```text
specs/4314-mg-4314-never-cut-silently/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/refusal.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/          privacy.h, provider.h, send_report.h, toolloop.h
include/midigenesis/qt/          provider_factory.h
include/midigenesis/orchestration/  parallel_roles.h, role_output_budget.h
src/ai/                          api_verb_route.cpp
src/ai/consent/                  privacy.cpp, privacy_summary.cpp, send_report.cpp
src/ai/provider/                 resilience.cpp, toolloop.cpp
src/orchestration/               parallel_roles.cpp, role_output_budget.cpp, batch_campaign.cpp, routing.cpp,
                                 contextual_actions.cpp, roles/role.cpp
src/workspace/                   retry_policy.cpp, provider_audit.cpp
src/qt/                          provider_factory.cpp, payload.cpp
src/gui/                         ai_connection.cpp, ai_song_flow.cpp, composer_session.cpp
src/cli/studio/                  studio_critique_s5a.cpp, studio_core.cpp
docs/                            guides/privacy-security.md, guides/ai-composer.md, cli/README.md
tests/                           ai/privacy/never_cut_check.cpp (new), qt/test_mg4314_never_cut.cpp (new), and the tests
                                 that expected a cut
```

**Structure Decision**: The existing layout is used. Two new test files, no new source file.

## Complexity Tracking

No violation to justify.
