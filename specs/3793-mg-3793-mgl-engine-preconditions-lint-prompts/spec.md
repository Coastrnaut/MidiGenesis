# Feature Specification: Engine compile preconditions in plan lint and planner prompts (MG-3793)

**Feature Branch**: `feat/g-mgl-lint` (spec dir `specs/3793-mg-3793-mgl-engine-preconditions-lint-prompts`)

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-3793: plan lint checks engine compile preconditions beyond register span; planner prompts
state role ranges and engine minimums."

## Context and evidence

- Ledger acceptance (split from MG-2591 by the lead on 2026-12-20, decision 322): AC-1 "Engine compile preconditions beyond
  register span are linted before compile (residual after MG-619)"; AC-2 "Planners are told the role ranges and engine
  minimums in prompts; not specified or tested in MG-619 or MG-625."
- MG-619's `lint.register.engine_minimum` probes each engine track's register on a fixture input; refusals for any other
  reason (a section shorter than the engine needs, the section's meter, parameter values, the section's own harmony) are
  dropped. MG-1258 added a strict compile to validation and to MCP `mgl.lint`: it stops at the first failing cell, and its
  error carries a generic hint ("check the engine parameters and register"), no track or section subject, and no other
  failing cells. An author or a repair turn therefore fixes one cell per round.
- The engines' measured limits (minimum section bars, minimum register span) are published in
  `tests/resources/generated/reference/catalog/engine-limits.md` and used by the compile's fallback hint (MG-636), but no
  planner prompt states them, nor the role gate ranges the hard gate checks.

## Clarifications

### Session 2026-12-20

Resolved autonomously (owner rule: routine reversible decisions use documented defaults).

- Q: How are every failing cell's preconditions found without changing the compile? → A: The lint runs the plan's compile
  once (seed 1) with the per-section engine fallback on; every cell whose named engine refuses is then announced by the
  compile with its track, section, engine and refusal code, instead of stopping at the first. Nothing of that compile is
  kept, stored or shown except these findings. It runs only when the generator-free stages pass within the compile limits
  (the same bound as MG-1258).
- Q: Which callers get the new rule? → A: Only callers that ask for it: the CLI `midigenesis mgl validate --lint` and the
  MCP tool `mgl.lint`. Every other lint caller (repair turns, studio, fuzz, census) is unchanged, and the core lint's
  default stays compile-free.
- Q: How does a report that has no failing cell change? → A: It does not: the rule is listed in `rulesRun` only when it
  reports a finding (like MG-1258's engine-stage errors, which are not lint rules), so the reports of every clean plan, and
  `lintRules()` which pinned experiment prompts quote, are byte-identical.
- Q: How is duplication with `lint.register.engine_minimum` avoided? → A: A failing cell whose track and engine already
  have a `lint.register.engine_minimum` finding is not reported again. In MCP `mgl.lint`, the MG-1258 engine-stage errors stay
  exactly as MG-1258 defines and tests them (the first refusing cell, `mgl.compile.engine_failed`); the new findings add every
  refusing cell with its track, section and fix. (Implementation finding: dropping the covered engine_failed error broke
  MG-1258's own acceptance, `core.mgl_validate_engine_preconditions`; that contract wins.) In the CLI text output the
  validation line is left to the lint line on the same track line, as MG-1723 does for its paired codes.
- Q: What does the prompt block contain and when is it sent? → A: A versioned catalogue entry `plan.ranges` v1 rendered
  with: each pitched role's gate range (lowest and highest note names and MIDI numbers, from the same source the hard gate
  and the lint use), and each engine whose measured minimum section length is above 1 bar or whose minimum register span is
  above 12 semitones, with those two numbers. It is part of plan prompt version 4 (next entry) and of no other version.
- Q: How does a planner get the block, when existing prompt bytes must not change? → A (lead decision, 2026-12-20,
  reversible): a new selectable plan prompt version. Version 4 is the kit prompt (version 2) with the lint-clean model
  reference of MG-3792 and the `plan.ranges` v1 block. Versions 1, 2 and 3 stay byte-identical and version 2 stays the default.
  Switching the default to version 4 is a later decision that needs a measurement of plan quality; this feature claims no
  benefit.
- Q: How is version 4 selected outside a test? → A: `midigenesis studio song create --plan-prompt N` (1 to 4) sets the prompt version of the
  plan request to the provider. It is refused before anything is saved or sent when N is out of range, when no provider is
  named (the offline planner reads no prompt) or when the flow already has a plan. The studio window keeps the default.
- Q: How much time may the extra compile add? → A: One compile per lint (seed 1), the same work MG-1258's validation already
  does; a pilot-size plan (8 sections, 9 tracks) lints with the rule in under 10 seconds on the development machine, and the
  rule's tests stay within the 300-second test timeout.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every failing engine cell before compiling (Priority: P1)

An author or an agent lints a plan whose engines would refuse some sections. The lint lists every refusing cell with the
track, section, engine, the engine's reason and a concrete fix (lengthen the section to the engine's minimum, widen the
register, or pick an engine that works there), so all of them are fixed in one round.

**Independent Test**: lint a planted plan with two failing cells of different causes.

**Acceptance Scenarios**:

1. **Given** a plan whose piano engine needs at least 5 bars and plays a 2-bar section and an 8-bar section, **When**
   linted through the CLI or MCP, **Then** one `lint.engine.precondition` error names the 2-bar section, the engine and
   the measured 5-bar minimum, and the 8-bar section is not reported.
2. **Given** a plan with two refusing cells in different tracks, **When** linted, **Then** both are reported (the strict
   validation names only the first).
3. **Given** a bass register under an octave (already `lint.register.engine_minimum`), **When** linted, **Then** it is not
   reported again as `lint.engine.precondition`.
4. **Given** any plan without a refusing cell, **When** linted with the CLI `--lint --json` or MCP, **Then** the report is
   byte-identical to before this feature.
5. **Given** the core lint called with default options, **When** run on the planted plan, **Then** no
   `lint.engine.precondition` finding appears and no compile runs.

---

### User Story 2 - Planners are told role ranges and engine minimums (Priority: P2)

A person who asks a model for a plan with prompt version 4 sends, in the system text, the gate range of each role and the
minimum section length and register span of engines that need more than one bar or more than an octave, so the planner can
avoid those failures before writing the plan.

**Independent Test**: run the song flow with a scripted provider and prompt version 4; compare the recorded request digest.

**Acceptance Scenarios**:

1. **Given** a brief and a provider, **When** `studio song create` runs with `--plan-prompt 4`, **Then** the request recorded
   before the send is the version 4 request, whose system text holds the rendered `plan.ranges` v1 block with every pitched
   role's range and every listed engine's minimums; a repair request of that flow keeps the same system text.
2. **Given** no `--plan-prompt`, or prompt version 1, 2 or 3, **When** requests are built, **Then** they are byte-identical to
   before this feature.
3. **Given** the rendered block, **When** read, **Then** it lists every pitched role with its gate range and at least the
   engines named by the planted lint test with their minimums, each line matching the measured limits.
4. **Given** the prompt catalogue and the composed prompts, **When** their pins are checked, **Then** `plan.ranges` v1 and
   composed version 4 are pinned and every other pin is unchanged.
5. **Given** a prompt version outside 1 to 4, no provider, or a flow that already has a plan, **When** `--plan-prompt` is given,
   **Then** the command exits 2 (`studio.usage.plan_prompt`, or the parameter check for a value that is not a whole number)
   and nothing is saved or sent.

### Edge Cases

- A plan with validation errors or over the compile limits: the rule does not run; it is not listed as skipped either
  (callers see the validation errors).
- A cell that the fallback also cannot write: still one finding for the requested engine.
- An engine whose limits cannot be measured (refuses the fixture): omitted from the prompt block.
- More than 100 findings: the existing lint bound applies.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When asked for, the lint MUST report every engine cell whose named engine refuses its input as an error
  `lint.engine.precondition` carrying the track, the section, the engine, the engine's refusal code and message, and a fix
  hint stating the engine's measured minimum section bars and register span next to the cell's bars and span.
- **FR-002**: A cell already reported as `lint.register.engine_minimum` for the same track and engine MUST NOT be reported
  again.
- **FR-003**: The rule MUST run only when the plan passes the generator-free stages within the compile limits, and MUST NOT
  change the plan, store anything or contact any provider.
- **FR-004**: The CLI `midigenesis mgl validate --lint` (text and JSON) and MCP `mgl.lint` MUST ask for the rule; the core
  lint's default MUST NOT run it.
- **FR-005**: The rule MUST be listed in `rulesRun` only when it reports a finding; `lintRules()` MUST stay unchanged.
- **FR-006**: MCP `mgl.lint` MUST keep MG-1258's engine-stage errors unchanged next to the rule's findings; the CLI text
  output MUST leave an `mgl.compile.engine_failed` validation line on the same track line to the rule's line (MG-1723 pairing).
- **FR-007**: A prompt catalogue entry `plan.ranges` v1 MUST render the gate range of every pitched role and the measured
  minimum section bars and register span of each engine whose minimum bars exceed 1 or minimum span exceeds 12 semitones.
- **FR-008**: Plan and repair requests of plan prompt version 4 MUST carry in their system text the kit rules (version 2),
  the lint-clean model reference (MG-3792) and the rendered block. Requests of versions 1, 2 and 3 and default requests MUST be
  byte-identical to before.
- **FR-009**: The new catalogue entry, the lint-clean reference and composed version 4 MUST be pinned by hash; no other prompt pin
  changes. The composed pin masks the reference and the rendered block, as the pins of versions 1 to 3 mask the reference (MG-651):
  the numbers of the block follow the engines and are checked against the measured limits instead (SC-004).
- **FR-011**: The prompt block MUST carry only catalogue facts (role ranges, measured engine limits), no user data, and MUST
  change no consent, budget, resend or provider rule: it only adds bytes to a request the planner was already going to send,
  and only when the person chose version 4. Every recorded or approved request (such as factory plan approvals that bind exact
  bytes) uses an earlier version and stays byte-identical, so no existing approval or pin is invalidated.
- **FR-012**: `studio song create` MUST take `--plan-prompt N` with N from 1 to 4 and send the plan request of that version; it
  MUST refuse, before saving or sending, a value outside that range, a run without a provider and a flow that already has a plan.
  The result MUST name the version when the option was given; without the option the result and the request MUST stay unchanged.
- **FR-010**: The lint rule and the block MUST be computed in the Qt-free core, deterministically, offline.

### Key Entities

- **Engine cell finding**: track, section, engine, refusal code, refusal message, cell bars, cell register span, engine
  minimum bars, engine minimum span, hint.
- **Ranges block**: role lines (role, low, high) and engine lines (engine, minimum bars, minimum span).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted plan with 2 refusing cells, 2 of 2 are reported with track and section; the validation
  engine stage names 1.
- **SC-002**: 0 changed bytes in the CLI `--lint --json` reports of the existing fix-it goldens and in the default lint
  reports of the MG-619 fixtures.
- **SC-003**: 0 changed pinned prompt hashes; 3 new pins (`plan.ranges` v1, the lint-clean reference, composed version 4); the
  recorded digest of a default flow equals the version 2 request, and with `--plan-prompt 4` the version 4 request.
- **SC-004**: Every engine line of the block equals the measured limits (100%).
- **SC-005**: A pilot-size plan lints with the rule on in under 10 seconds.

## Assumptions

- The measured engine limits (MG-636) are the source of the minimums; harmony-dependent engines may still fail above them
  in other contexts, which is why the lint also compiles.
- Version 4 is opt-in until a plan-quality measurement shows a benefit (as for the MG-628 v3 prompt and the MG-1975
  lessons); switching the default is a later decision, not part of this feature.
- Version 4 is longer than version 2 (about 6,400 characters more), which a small local context may not hold; one more reason to
  measure it before it becomes a default.
- Non-goals: changing the compile, the fallback, the strict validation, any metric or the default prompt.
