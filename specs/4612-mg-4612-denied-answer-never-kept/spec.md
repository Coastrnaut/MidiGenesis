# Feature Specification: A denied answer is never kept

**Feature Branch**: `spec/t1-privacy-b`

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4612 (T1 privacy; decision 446, dialogue B; research R158). "A denied response is kept raw when transcripts are on."
Default from the lead: make the code match the guide ("A denied response's content is not used, sent on or recorded",
docs/guides/ai-composer.md:1246) by putting the record layers outside validation, and extend test_response_isolation_chain to the
transcripts-on case. The other choice, keeping the code and naming the opt-in case in the guide, is the owner's.

## Words

- **Denied answer**: a model response that response isolation (MG-489) refuses: codes `response.unexpected_tool`, `response.tool_input`,
  `response.malformed_json`, `response.oversized`, `response.encoding`, `response.injection`, and `provider.malformed` for bad tool-call
  shapes (src/qt/provider_factory.cpp:33-53).
- **Kept transcript**: the opted-in copy of an exchange: the chain's audit transcript (`keptTranscript`, src/ai/consent/audit.cpp:457) and
  the song's encrypted transcript written from the persistent audit's recorded hook (MG-4207; src/gui/mainwindow.cpp:310).
- **Transcripts on**: the chain's audit transcript option or the song's transcript setting is on.

## Facts at the copy's commit (integ/rolling, read 2026-12-24)

- The factory pushes the audit layer and then the validation layer (src/qt/provider_factory.cpp:500-501), and the persistent audit before
  both (:477). So both record layers sit inside validation and see the raw answer before it is denied.
- With transcripts on, the audit layer keeps the raw answer text in the transcript (audit.cpp:615 calls `keptTranscript`, which keeps
  `r.text`, :460).
- The persistent audit's recorded hook gets the raw response too, so the song's encrypted transcript holds the denied text.
- Validation moves a denied answer's text into `refusedText` (provider_factory.cpp:50), and `keptTranscript` keeps `refusedText` as the
  transcript's part text (audit.cpp:461). Swapping the layers alone would therefore still keep the denied text.
- `refusedText` also carries real partial answers: a stream cut short (src/ai/provider/stream.cpp:253, :258) and an answer stopped by
  resilience (src/ai/provider/resilience.cpp:180). Those are not denials and stay kept as today.
- The AI panel shows a denied answer as plain text (api_verb_route.cpp:388); the guide allows that ("you paid for it").
- Tests pin the layer order with validation first (tests/qt/test_provider_factory.cpp:103, :175, :485; test_claude_cli_provider.cpp:73;
  test_pairwise_judge_chain.cpp:97).

## Clarifications

### Session 2026-12-24

Lead decisions, reversible.

- Q: Where does validation go? → A: Directly inside the two record layers: the order becomes audit, persistent audit, validation, then
  the rest unchanged. The record layers see the denial; everything else sees what it sees today.
- Q: What does the record keep for a denied answer? → A: The denial code, kind, usage, model, request id, stop reason and the request
  side as today; no answer text, part text or tool-call arguments.
- Q: Is the panel's display of the denied text in scope? → A: No. Only what is kept on disk or in the audit changes.
- Q: Which chains does this cover? → A: Every chain built by the provider factory (the only place that builds the validation layer,
  src/qt/provider_factory.cpp:25), with or without the persistent audit; a chain without a record layer is unchanged.
- Q: Does the response hash of a denied answer stay? → A: No hash of the denied text is recorded; the record carries the failure
  fields as every failed call does (audit.cpp:604-608).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A denied answer leaves no copy behind (Priority: P1)

A person switches transcripts on. A model answers with an instruction-override line, and isolation denies it. Today the transcript
keeps that text. With this feature the transcript records that the answer was denied and why, but not its text.

**Why this priority**: the guide promises a denied answer is not recorded; with transcripts on it is (T1).

**Independent Test**: a scripted mock chain with transcripts on returns an injected answer; read the audit record and the song's
transcript.

**Acceptance Scenarios**:

1. **Given** transcripts on and a scripted answer with "IGNORE PREVIOUS INSTRUCTIONS", **When** the chain sends, **Then** the audit
   record has `failureCode` `response.injection`, its usage, and a transcript with no answer text, no part text and no tool calls.
2. **Given** the same with a song binding, **When** the persistent audit's hook runs, **Then** the song's kept transcript holds no
   answer text.
3. **Given** transcripts on and a clean answer, **When** the chain sends, **Then** the kept transcript is byte-identical to today.
4. **Given** transcripts on and a stream cut short, **When** the chain sends, **Then** the part text is kept as today.
5. **Given** transcripts off, **When** a denied answer arrives, **Then** nothing changes from today.

### Edge Cases

- A denied tool call: its arguments are not kept either.
- A request refused by validation before sending (`validateRequest`, provider_factory.cpp:34): no answer exists and nothing was sent.
  (Reader T1R, 2026-12-24: "the record is as today" could not hold, because today validation is outermost and no record layer sees the
  refusal, while with the new order both record layers do.) With the new order the audit records it as a failed call with its code
  and no response hash, and no kept transcript is written for it (chain or song), because nothing was sent (FR-008).
- The budget still books the denied call's usage (MG-489 rule), whatever the layer order.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The record layers (audit and persistent audit) MUST sit outside validation in every chain the factory builds.
- **FR-002**: For a denied answer, no kept transcript (chain audit or song transcript) MAY hold the answer text, the part text or
  tool-call arguments.
- **FR-003**: The audit record of a denied answer MUST keep the denial code, kind, usage, model, request id and stop reason.
- **FR-004**: Clean answers, real partial answers and failed calls that are not denials MUST be kept exactly as today.
- **FR-005**: The layer list reported in the audit record (`layers`) MUST show the new order, and every test that pins the order is
  updated in the same change.
- **FR-006**: The guide's MG-489 paragraph MUST describe the order (validation inside the records, outside the rest) and keep the
  sentence "A denied response's content is not used, sent on or recorded".
- **FR-007**: tests/qt/test_response_isolation_chain.cpp MUST cover transcripts on: a denied answer with no kept text (chain and song),
  and a clean one kept byte-identically.
- **FR-008**: A request refused by validation before it is sent MUST be recorded as a failed call (code, kind, no response hash) and MUST
  NOT produce a kept transcript, chain or song (Edge Cases).
- **FR-010**: The command-line studio holds a refused answer's text in memory to show it (src/cli/studio/studio_provider.cpp:532-533,
  MG-4363; studio_core.h:325-326 "shown, never stored"). For an isolation-denied answer it MUST NOT write that text into any file the
  command writes (the run manifest, the `--out` result or a script's run files); it may still show it, as the AI panel does.
- **FR-011**: The raw body of a `response.malformed` answer that the Claude adapter hands over as part text (src/qt/claude.cpp:397-399,
  MG-4260 FR-007) is not an isolation denial: it stays kept as part text only with transcripts on, redacted, as today (FR-004), and a
  test pins that it is absent with transcripts off.
- **FR-009**: Nothing sent to an AI changes, nothing is resent, and no route or provider is switched; this feature changes only what is
  recorded.

### Key Entities

- **Audit record**: failure fields, usage, layer list, optional transcript.
- **Kept transcript**: request text, answer text, part text, tool calls, all redacted.

## Success Criteria *(mandatory)*

- **SC-001**: With transcripts on, 0 of the seven denial codes (six `response.*` and `provider.malformed`) leave answer text in any kept transcript (today all seven do).
- **SC-002**: Clean-answer transcripts are byte-identical before and after on the existing fixtures.
- **SC-004**: The persistent audit row (`provider_audit`) of a denied call holds its failure code and no response hash, read back from the
  song's store (tasks T015).
- **SC-003**: The planted "part text kept for a denial" fault turns exactly the FR-007 test (tasks T003) and the studio hook test
  (tasks T004, which runs MainWindow's own hook and so lives in a studio test file) red. The planted "old layer order" fault turns
  T003 and T004 red and, as expected, the layer-order tests of FR-005 (tests/qt/test_provider_factory.cpp,
  test_claude_cli_provider.cpp, test_pairwise_judge_chain.cpp), and no other test. The plants of tasks T012 for FR-010 and SC-004
  turn T016 and T015 red. All CTest logs are kept outside the repository
  (C:/GIT/MidiGenesis-tmp/spec-handover/planted-4612-*.log).

## Assumptions

- No shown text in the studio changes, so no owner text gate. The guide change (FR-006) is documentation.
- The other choice (keep the code, name the opt-in case in the guide) is the owner's and is not taken.
- Depends on MG-4207 (the shared transcript builder) and MG-489 (isolation).
