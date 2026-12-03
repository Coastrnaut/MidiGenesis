# Feature Specification: Songwriter guide in role prompts

**Feature Branch**: `628-mg-628-songwriter-guide-in-role-prompts` (spec directory; work happens on the warm slot branch `feat/mg-628-songwriter-guide-prompts`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "MG-628 Songwriter guide in role prompts: Add the songwriter guide and model-reference rules (theme length, register layout, avoid list) to the role prompt text, versioned, with a plan-quality A/B defined (research EP-18). Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Prompt text is versioned and hashed in tests; no benefit is claimed without the A/B result; owner-capped real runs are listed separately. Preserve existing functionality and approved Round 4 decisions."

## Audience (plain language)

This feature serves people who make songs with the AI song flow and the reviewers who must be able to trust what was
sent to an AI model. In plain words: the AI helpers that write the melody, bass, drums, arrangement and song form are
told the project's written songwriting rules for their part; every instruction text gets a fixed version and a
fingerprint so nobody can change it unnoticed; and a fair comparison is written down (but not yet run) before any benefit
of the new instructions is claimed. Names such as the prompt catalogue or mg_core appear only where the
acceptance needs them (versioned prompt text, the Qt-free core required by the constitution).

## Context

The research lead's songwriter guide (docs/lab/songwriter-guide.md, proposal R5-F, engineering item EP-18 in
docs/lab/engineering-plan.md) distils the lab song trials into rules an AI can follow when it writes a song with
MidiGenesis: section and loop lengths, a melody theme exactly as long as its harmony loop, a whole-mix register layout,
engine range minimums and a list of engines and constructs to avoid. MG-625 (merged) put one versioned, SHA-256-pinned
prompt catalogue into the product and wrote the K4 plan rules into `plan.system` v2. The craft rules of the guide that
v2 does not carry (the reasons behind the theme-length rule, the measured register layout, the melody engine and range
advice, the per-part rules) still reach no model: the planner sends the rules list plus the MGL model reference, and the
five generation specialists of the AI song flow (MG-614: form, melody, bass, rhythm, orchestrator) receive a generic
one-line commentary prompt that says nothing about their part.

This feature adds the guide and the model-reference rules to the prompt catalogue as new versioned entries, gives each
generation specialist the excerpt of the guide for its part, offers a guide-bearing plan prompt version, and defines
(but does not run) the plan-quality A/B that must come before any benefit is claimed.

**Predecessor divergence**: the plan names MG-627 (MCP usability) as the conservative predecessor. MG-627 is in progress
in another slot on disjoint files (src/mcp output shapes). This feature does not depend on its output and does not edit
src/mcp; it is built before MG-627 is recorded. Exposing the new rules through the MCP model-reference resource is a
follow-up after MG-627 merges.

## Clarifications

### Session 2026-12-03

Resolved autonomously with reversible documented defaults (owner rule: work autonomously; no questions held). No owner
approval is invented: the only owner blocker is the spend cap for the real A/B runs.

- Q: Which prompts does "role prompt text" cover, and which become the default now? → A: The commentary prompt the
  AI song flow's five generation specialists are consulted with (role prompt v2 with the part excerpt) becomes their
  default; plan.system v3 (guide + model-reference rules) is an explicit opt-in arm; the planner default stays v2 until
  the A/B has run and the owner decides. Review/analysis roles keep v1. Reversible by one version constant each.
- Q: How are the model-reference rules added without changing the pinned MGL model reference (MG-163) that the CLI,
  the MCP resource and the benchmark control arm serve? → A: As a separate catalogue entry appended after the model
  reference in the v3 composition only; the served MGL model reference text and its pin stay unchanged, so plan v1/v2 system prompts
  stay byte-identical. Serving the rules over MCP/CLI is a follow-up after MG-627.
- Q: How is "versioned and hashed in tests" demonstrated? → A: (1) every catalogue entry is pinned in the MG-625
  catalogue test (new pins added, old pins untouched); (2) a new MG-628 test pins the composed planner system prompts of
  v1, v2 and v3 and the historical role prompt rendering, with v1/v2 values captured from main before any change; (3) the
  evidence README lists each new or changed hash with the old value (none of the old values change).
- Q: What happens when a role prompt cannot be rendered? → A: The commentary falls back to the v1 text (never sends a
  prompt with an unfilled placeholder) and records nothing else; strict rendering errors are covered by the existing
  MG-625 tests. Nothing is persisted by this feature; recorded request digests change only for the specialist requests.
- Q: What is listed as owner-capped real runs, and is anything run now? → A: Nothing is run. The protocol lists, in its
  own section, each real run that needs the owner: Claude arm A and arm B over 6 briefs (12 plan requests plus up to 12
  repair turns) with token upper bounds (the USD figure is defined as reported usage times the provider's published
  price at run time, so no price is assumed in advance) and the cap needed (none exists: MG-642 scope), and local Qwen runs (no
  money, needs the owner's LM Studio model). Until then the status stays "defined, not run" and no benefit is claimed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Specialists receive the guide for their part (Priority: P1)

A person runs the AI song flow with Claude or local Qwen connected. When the melody, bass, rhythm, orchestrator and
form specialists are consulted for their track, each request states the songwriter rules for that part (for the melody:
theme as long as the harmony loop, strong beats on chord tones, a step share band, a chorus peak; for the bass: the E1
floor and range minimums; and so on), so the model works from the measured rules instead of guessing.

**Why this priority**: These role prompts are sent in every AI song run today and carry no craft guidance at all.

**Independent Test**: A scripted mock provider records the requests of an AI song flow role stage; each specialist's
system text contains its pinned guide excerpt and the review roles' system text is unchanged byte for byte.

**Acceptance Scenarios**:

1. **Given** a song with lead, bass, drums and a pad, **When** the specialist stage consults the melody role, **Then**
   its system text is the role prompt v2 rendered with the melody excerpt and contains the theme-length rule.
2. **Given** the same song, **When** the harmonic analyst or another non-specialist role is consulted, **Then** its
   system text equals the historical role prompt v1 byte for byte.

---

### User Story 2 - Prompt versions are reproducible and pinned (Priority: P1)

An engineer or reviewer explaining a recorded request needs every prompt version that was ever sent to remain
reproducible byte for byte, and every text change to show up as an explicit hash change.

**Why this priority**: Acceptance requires that prompt text is versioned and hashed in tests; without pins, a silent
wording change would invalidate the A/B and old run records.

**Independent Test**: The catalogue test pins the SHA-256 of every entry; a second test pins the composed planner
system prompt of versions 1, 2 and 3 and the historical role prompt; changing one byte of any text fails a test that
names the entry.

**Acceptance Scenarios**:

1. **Given** the catalogue, **When** the tests run, **Then** every (id, version) has a pinned hash and the hashes of
   all entries that existed before this feature are unchanged.
2. **Given** plan prompt versions 1 and 2, **When** their full system prompts are composed, **Then** their hashes equal
   the hashes recorded before this feature.

---

### User Story 3 - A guide-bearing plan prompt as a defined A/B arm (Priority: P2)

The owner wants to know whether the guide helps plans before it becomes the planner's default. A plan prompt version 3
(the v2 rules plus the songwriter guide and the model-reference rules) can be selected explicitly, and a written A/B
protocol fixes briefs, arms (v2 control, v3 guide), providers, seeds, metrics, stop rules and claims before any run.

**Why this priority**: The planner default changes only on evidence; the protocol must exist before the evidence.

**Independent Test**: The planner with version 3 selected builds a request whose system text is the composed v3 text;
a docs checker validates the protocol structure, its pinned hashes against the test pins, its "defined, not run"
status, the absence of results and benefit claims, and a separate list of owner-capped real runs.

**Acceptance Scenarios**:

1. **Given** planner options with version 3, **When** a request is built, **Then** its system text is plan.system v3,
   the songwriter guide, the MGL model reference and the model-reference rules, in that order, and the repair turn uses
   plan.repair v2.
2. **Given** default planner options, **When** a request is built, **Then** it is the unchanged v2 request.
3. **Given** the protocol, **When** the checker runs, **Then** it reports 0 defects and its negative self-test detects
   every mutation.

### Edge Cases

- An unknown plan prompt version (0, 4, negative) is treated as the default (v2), as MG-625 treats unknown versions.
- A specialist without an assigned track gets no provider consultation (unchanged MG-614 behaviour), so no excerpt.
- A role with no excerpt (review and analysis roles) keeps role prompt v1.
- A rendered role prompt must never contain an unfilled `{{NAME}}` placeholder; strict rendering refuses missing or
  unknown values.
- The composed v3 system prompt must stay inside the local model's context budget together with the default output
  budget (Qwen 8,192 tokens), so a v3 request cannot overflow it by construction.
- A guide rule that contradicts the engine facts in the product (for example the avoid list) is a defect: the avoid
  list in the guide text equals the product avoid list.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The prompt catalogue MUST hold the songwriter guide as a new versioned entry whose source names
  docs/lab/songwriter-guide.md, written as role-agnostic rules (loop, form and harmony, melody, arrangement and
  registers, avoid list), with no artist names, URLs or copied music.
- **FR-002**: The catalogue MUST hold the model-reference rules as a new versioned entry containing at least the theme
  length rule, the whole-mix register layout (with the measured layout example and range minimums) and the avoid list.
- **FR-003**: The catalogue MUST hold one guide excerpt per generation specialist (form, melody, bass, rhythm,
  orchestrator) as versioned entries.
- **FR-004**: The catalogue MUST hold the historical specialist/review commentary prompt as role prompt v1, whose
  rendering for any role title equals the earlier product text byte for byte, and a role prompt v2 that adds the
  role's guide excerpt.
- **FR-005**: In the AI song flow's specialist stage, each of the five generation specialists MUST be consulted with
  role prompt v2 and its own excerpt; every other role consulted through the commentary prompt MUST keep v1.
- **FR-006**: The catalogue MUST hold plan.system v3; the planner MUST build the v3 system prompt only when version 3
  is selected, as plan.system v3 + songwriter guide + MGL model reference + model-reference rules; the default MUST stay
  v2 until the A/B has run and the owner decides.
- **FR-007**: Every catalogue entry MUST have a SHA-256 pin in tests; every entry that existed before this feature MUST
  keep its pin; the composed planner system prompts of v1 and v2 and the MGL model reference MUST keep their hashes.
- **FR-008**: The avoid list stated in the guide and the model-reference rules MUST equal the product's plan avoid list
  and unrealised-construct list, checked by a test.
- **FR-009**: A plan-quality A/B protocol MUST be written with status "defined, not run": 6 fixed briefs, arms plan v2
  (control) and plan v3 (guide), both providers (Claude and local Qwen), seeds 1-3, guard metrics with sources
  including guide-specific guards, stop rules, the no-claim statement, pinned hashes equal to the test pins, and a
  separate section listing the owner-capped real runs (provider, count, token upper bounds, cap needed); the USD
  figure of a capped run is defined as reported input and output tokens times the provider's published per-token
  price at run time, and no USD amount or price is assumed before the run.
- **FR-010**: A checker registered in CTest MUST validate the protocol and include a negative self-test.
- **FR-011**: Every hash change and every new entry MUST be recorded in the feature evidence with old and new hashes.

### Non-functional Requirements

- **NFR-001**: All new logic lives in mg_core (Qt-free, no I/O, no network); no real provider is contacted by any test.
- **NFR-002**: The composed v3 system prompt is at most 12,000 bytes (about 3,000 tokens), so system + 4,096 output
  tokens + a brief fit an 8,192-token local context.
- **NFR-003**: Each role excerpt is at most 700 bytes so the role request stays small.
- **NFR-004**: No benefit wording ("improves", "better plans", "outperforms") in the protocol or the feature docs before
  results exist.

- **NFR-005 (invariants preserved)**: Locks, workspace revisions and stale-revision refusal, durable write-ahead
  records, consent, budget reservation, proposal approval (human control), privacy redaction of requests and the offline
  default are unchanged: only the text of requests changes, and requests still pass through the existing consent,
  budget, privacy and audit pipeline. The feature adds no UI, so keyboard access is unchanged (not applicable).
- **NFR-006 (regression)**: The existing prompt kit, planner, refused-plan, AI song flow, specialist, role,
  orchestration, provider and audit tests pass unchanged, except the MG-625 catalogue test, which only gains pins for
  the new entries and a content exception for text fragments that are not whole prompts.
- **NFR-007 (evidence)**: Red-phase log, build and test logs and the hash record are stored under
  `.autonomy/evidence/MG-628/`; the A/B protocol stays "defined, not run" and owner-capped runs stay "not approved"
  until the owner approves a cap.

### Non-goals

- Running the A/B or any real provider call (no owner cap exists for it).
- Changing the planner default to v3, the lead composer form prompt, the melody hook prompts, the critic, album or
  judge prompts.
- Changing the MGL model reference text served by the CLI and the MCP resource (follow-up after MG-627).
- Editing docs/lab/ (research owns it).

### Error states

- Missing or unknown placeholder values in a role prompt render: `orch.prompt.missing_value` /
  `orch.prompt.unknown_value` (existing strict rendering); the commentary falls back to v1 text rather than sending a
  broken prompt, and no request ever contains `{{`.
- A pin mismatch prints the entry id, version and actual hash and fails the test.

### Data ownership

- Prompt texts are owned by the catalogue in mg_core (single prompt store); the lab guide stays owned by research.
- Recorded requests keep their own digests; this feature writes no workspace data and changes no persisted format.

### Key Entities

- **Prompt entry**: id, version, purpose, source, text, SHA-256 (existing MG-625 entity).
- **Role guide excerpt**: a prompt entry per generation specialist role.
- **A/B protocol**: briefs, arms, providers, seeds, metrics, stop rules, claims, pins, owner-capped run list.

## Success Criteria *(mandatory)*

### Measurable Outcomes

Each outcome is observable from the outside (the recorded requests, the test results, the written documents),
independent of how it is built.

- **SC-001**: Every instruction text the product can send (old and new) has a recorded fingerprint that the automated
  checks verify, and none of the fingerprints that existed before this feature changes.
- **SC-002**: The planner instructions that were sent before this feature (versions 1 and 2) are reproduced exactly,
  with the same fingerprints as before.
- **SC-003**: In a recorded AI song run, 5 of 5 part helpers (form, melody, bass, rhythm, orchestrator) receive the
  rules for their part, and no other helper's instructions change by a single byte.
- **SC-004**: The written comparison plan is found complete by its automated check (0 defects), and the check catches
  every deliberately broken copy of the plan.
- **SC-005**: No real AI model is contacted and no benefit claim for the new instructions appears anywhere in the
  feature's documents.

## Assumptions

- The guide text is project-authored research (MIT, same repository) and may be adapted into product prompts.
- Role prompt v2 becomes the specialists' default now (reversible: one version switch), because it only adds
  part-specific rules to a short commentary request; the planner default stays v2 because its prompt is larger and its
  effect on plans is exactly what the A/B measures.
- The 6 A/B briefs reuse the MG-625 protocol briefs so offline baselines exist.
- The guide's statement that one track cannot switch THEME per section is not carried into the prompts: the product
  model reference documents `IN <SECTION> { THEME ... }`.
