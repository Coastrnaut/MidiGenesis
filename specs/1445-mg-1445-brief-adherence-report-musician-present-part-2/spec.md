# Feature Specification: Brief adherence report lists every ask, unmeasured asks included (MG-1445)

**Feature Branch**: `feat/g-brief-critique`

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-1445 brief adherence report, musician: present (part 2). AC-2: The adherence report lists every brief ask: each control attribute is met, not met, or unmeasured, and an ask with no metric (for example "dreamy") or a label declared but not measured is listed as unmeasured, never counted as met. Test cli.adherence.unmeasured_listed [fail: An unmeasurable ask is dropped from the report or counted toward the met total.]" Source CAP-0130 (rows 2-4: show brief asks with no metric, show control adherence per attribute, show a label declared but not measured).

## Clarifications

### Session 2026-12-20

Autonomous run: each answer is a documented default (reversible lead-style decision).

- Q: In what order are the asks listed? → A: The prompt items in report order, then the structure items in report order, then the unmeasured asks in a fixed order (prompt mood, plan mood, plan themes, brief `asks` entries in the order written, role_ranges, chromaticism, MGL GENRE, SCALE, later TEMPO, later METER), so the list is deterministic.
- Q: Does the MCP tool evaluate.adherence change its declared output schema? → A: No; the declared `adherence` object does not forbid extra properties, so the added `asks` part is valid output and the pinned tool catalog hash stays unchanged.
- Q: Is the brief field `asks` also accepted inside a plan object or an MGL brief? → A: No; only as a top-level field of a JSON brief (midigenesis.brief/1). MGL briefs report their unmeasured declared labels (FR-004) instead.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See every ask of my brief with its status (Priority: P1)

A musician checks a song against a brief such as "a dreamy ambient piece in C major at 90 bpm". Today the adherence report shows the tempo and key items and silently drops "dreamy", because nothing measures it. The musician cannot tell whether "dreamy" was checked. After this feature the report has an asks list: every ask of the brief appears once with the status met, not met or unmeasured, and the totals count each status separately. "dreamy" appears as unmeasured with the reason that no metric exists for it.

**Independent Test**: Run the adherence command on a fixture song with the prompt above and with a brief file that adds free-text asks; the asks list holds the tempo and key asks with their verdicts and "dreamy" as unmeasured, and the met total does not include it.

**Acceptance Scenarios**:

1. **Given** a song at 90 BPM in C major, **When** the musician runs `midigenesis adherence SONG.mid --prompt "a dreamy ambient piece in C major at 90 bpm"`, **Then** the report's asks list holds tempo (met), key (met or not met as the notes say) and mood "dreamy" (unmeasured, reason "no metric measures this ask"), and the met count excludes "dreamy".
2. **Given** a brief file with `"asks": ["warm low strings", "sounds like rain"]`, **When** the report is made, **Then** both asks are listed as unmeasured and counted only in the unmeasured total.
3. **Given** a brief whose `role_ranges` or `chromaticism` fields are set, **When** the report is made without `--findings`, **Then** each is listed as unmeasured with the reason that it is checked only by the located findings; with `--findings` it is still listed in the asks as unmeasured by the adherence items (the findings stay a separate part).
4. **Given** an MGL plan brief that declares `GENRE`, `SCALE` or a second `TEMPO`/`METER` statement, **When** the report is made, **Then** each of these declared labels is listed as unmeasured ("declared but not measured"), never as met.
5. **Given** a key ask whose key cannot be estimated from the notes (the existing item says "not run"), **When** the report is made, **Then** the key ask is unmeasured, not met and not "not met".

### User Story 2 - Existing readers keep working (Priority: P2)

Tools and tests that read the existing prompt and structure parts of the report see no change: the same items, scores and notes.

**Acceptance Scenarios**:

1. **Given** any brief that produced a report before this feature, **When** the report is made now, **Then** the `prompt` and `structure` parts are identical to before; only the new `asks` part is added.

### Edge Cases

- A JSON brief whose only asks are unmeasurable (only free-text asks, or only role_ranges/chromaticism) still produces a report; met and not met totals are 0. An MGL brief that states only unmeasured labels (for example only GENRE) keeps today's refusal as an empty brief (`adherence.brief.empty`), so its error behaviour is unchanged.
- The same free-text ask given twice is listed twice (each ask the musician wrote is listed).
- A free-text ask that is empty, longer than 200 characters, or more than 64 asks, is refused as a bad brief value (no silent drop).
- A plan brief's mood and themes are listed as unmeasured asks; an empty mood or empty theme list adds nothing.
- The asks list never changes the existing scores (the MG-084 and MG-271 scores keep their weights).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The adherence report (midigenesis.adherence/1, from both the `midigenesis adherence` command and the MCP tool evaluate.adherence) MUST carry an `asks` part listing every ask of the brief exactly once: each prompt item and each structure item of the existing report, plus every ask the report cannot measure.
- **FR-002**: Each listed ask MUST have a status of exactly one of `met`, `not_met` or `unmeasured`, its source (prompt, structure, brief field or MGL statement), the requested value and, for unmeasured asks, a reason in words.
- **FR-003**: Asks with no metric MUST be listed as unmeasured: the prompt's mood word, a plan's mood and themes, each free-text entry of the new optional brief field `asks`, and the brief fields `role_ranges` and `chromaticism` (checked only by the located findings).
- **FR-004**: Labels declared in an MGL brief but not measured by the report MUST be listed as unmeasured: `GENRE`, `SCALE`, and every `TEMPO` and `METER` statement after the first.
- **FR-005**: A measured item whose verdict could not be run (a key that cannot be estimated from the notes) MUST be listed as unmeasured, not as not met.
- **FR-006**: The `asks` part MUST give the totals `met`, `not_met`, `unmeasured` and `total`; an unmeasured ask MUST never be counted in `met`; `total` equals the sum of the three.
- **FR-007**: The existing `prompt` and `structure` parts, their items and their scores MUST be unchanged; no metric or CHART value changes.
- **FR-008**: The brief field `asks` MUST be an array of 1..64 non-empty strings of at most 200 characters each; anything else is refused with the existing bad-brief codes (`adherence.brief.type` or `adherence.brief.value`).
- **FR-009**: The report stays offline and read-only; nothing contacts a model.

### Key Entities

- **Ask**: one thing the brief requests; has a name, source, requested value, status (met | not_met | unmeasured) and, when unmeasured, a reason.
- **Ask totals**: counts of asks by status plus their total.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the test fixture, 100% of the brief's asks appear in the asks list (no ask dropped), including "dreamy" and every free-text ask (AC-2).
- **SC-002**: In every test case the met total equals the number of asks with status met, and no unmeasured ask is counted in it (AC-2).
- **SC-003**: The existing prompt and structure parts of the report are identical to before on the existing adherence tests (they pass unchanged).

## Assumptions

- "Control attribute" in the AC means each brief item the report measures (tempo, key, meter, duration, genre, instruments, sections, roles, pitch classes); each one gets met or not met, and unmeasured when its verdict cannot be run.
- Free-text asks ("asks") are a new optional brief field because a prompt word that no rule reads cannot be found reliably; mood words the prompt compiler already recognises are listed from the prompt.
- The `studio adherence` instrument report (midigenesis.adherence_instrument/1) is a separate per-field report of a plan and is out of scope.
- Fixture: an existing short MIDI fixture under tests/fixtures; no new music material.
