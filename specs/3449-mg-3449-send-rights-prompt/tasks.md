---

description: "Tasks for MG-3449: ask the person to confirm they may send imported or third-party tracks"
---

# Tasks: MG-3449 send rights prompt

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/send-rights.md, quickstart.md

**Tests**: requested by the acceptance (a mock-provider test that fails when imported material is sent without the
confirmation).

## Phase 1: Setup

- [X] T001 Keep `specs/3449-mg-3449-send-rights-prompt/RESUME.md` current after each step (deleted in the last commit)

## Phase 2: Foundational (Qt-free core)

- [X] T002 Add `include/midigenesis/ai/send_rights.h`: schema `mg.send_rights/1`, statement `send-rights-v1`, file name
  `send-rights.jsonl`, codes `send.rights_declined`, `send.rights_unconfirmed`, `send.rights_record_failed`; `Material`
  (origin "" for own, else `smf-import` | `song-text-import`; scoreHash), `Confirmation` (requestTextSha256,
  statementVersion, at), `materialOf(const Composition*)`, `checkSend(material, confirmation, requestTextSha256)`,
  `recordLine(...)` (keys in order `schema`, `origin`, `score_hash`, `request_sha256`, `statement`, `route`, `at`; no
  notes, no request text, no key), `appendRecord(dir, ...)`, `questionText(origin, route, song)`
- [X] T003 Implement `src/ai/consent/send_rights.cpp` (mg_core glob; uses `mg::readFromFile`, `platform::appendDurable`)
- [X] T004 Add `material` and `rights` to `VerbRequest` in `include/midigenesis/ai/verbs.h` and set `material` in
  `buildVerbRequest` in `src/ai/verbs.cpp` from `in.song` (non-Create verbs only), the request text unchanged

## Phase 3: User Story 1 - Confirm before an imported song is sent (P1)

**Independent test**: imported song, rights runner answers Yes, one mock call and one record line.

- [X] T005 [US1] Add the rights question to `src/gui/ai_verb_panel.{h,cpp}` `confirmSend`: imported request -> question
  (runner seam `setRightsRunner`; default modal box, No default and escape, accessible name "Confirm you may send this
  imported song", no Alt shortcut); Yes -> `rights` set on the sent copy of the request
- [X] T006 [US1] Claude API transport `src/gui/api_verb_transport.cpp`: after the consent answer and before
  `route_->send`, append the record to `<folder>/projects/<projectKey>/send-rights.jsonl`; write failure ->
  `send.rights_record_failed`, nothing sent
- [X] T007 [US1] Claude Code transport `src/gui/cli_verb_transport.cpp`: append the record to the project folder before
  the preview opens; write failure -> `send.rights_record_failed`, nothing started

## Phase 4: User Story 2 - Refusing stops the send (P1)

**Independent test**: runner answers No, zero mock calls, `send.rights_declined`, no record.

- [X] T008 [US2] In `src/gui/ai_verb_panel.cpp` a No or closed question records the outcome `refused`
  `send.rights_declined`, clears the prepared request and starts no worker (no resend)

## Phase 5: User Story 3 - Every route refuses an unconfirmed imported request (P2)

**Independent test**: each transport, imported request without (or with a mismatched) confirmation, zero mock calls.

- [X] T009 [US3] Run `checkSend` first in `ModelProviderVerbTransport::send` (`src/gui/ai_verb_transport.h`),
  `ApiRouteVerbTransport::send` and `CliRouteVerbTransport::runPreview`; refusal `send.rights_unconfirmed`

## Phase 6: Tests

- [X] T010 [P] Core test `tests/ai/send_rights_check.cpp` registered as `core.send_rights` in `tests/core/CMakeLists.txt`
  (mg_core_tests runner): materialOf for own/smf-import/song-text-import/null; buildVerbRequest sets material for Ask
  and not for Create, request text unchanged; checkSend missing/mismatched/matching; record line keys and no text;
  append to a read-only path fails; a planted fault (checkSend made to pass everything, by hand, not committed) is caught
- [X] T011 [P] GUI test `tests/gui/test_send_rights.cpp` (offscreen, scripted mock): No -> 0 calls; Yes -> 1 call and 1
  API record; own song -> no question and no `send-rights.jsonl`; model-provider and API transports refuse an
  unconfirmed imported request with 0 calls

## Phase 7: Polish

- [X] T012 Regenerate the interface index if the new schema literal is indexed; run `governance.interface_index` and
  `governance.r6_test_honesty`
- [X] T013 Run the targeted tests (`core.send_rights`, `test_send_rights`, `core.api_verb_route`, `test_api_verb_route`,
  `test_ai_verbs_gui`) and record results; delete RESUME.md

## Dependencies

T002-T004 before all stories. US1 and US2 share the panel (T005 then T008). US3 (T009) needs only T002-T004. Tests
T010 after T002-T004, T011 after T005-T009.

## Parallel examples

T010 and T006/T007 touch different files and can run together once T002-T004 are done.

## Implementation strategy

MVP: Phase 2 plus US3 (the check that stops every unconfirmed send), then US1/US2 (the question and record).
