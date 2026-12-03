# Feature Specification: Prompt kit in the product (MG-625)

**Feature Branch**: `feat/mg-625-prompt-kit`

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "MG-625 Prompt kit in the product: Upgrade the plan, melody and critic prompts to the lab prompt kit: require harmony, a bass track and REGISTERs, loop-length and register-layout rules, 8-16-bar sections, the full error and lint messages in the repair turn, chord tones per beat for the melody role, the avoid list, critic output as MGL diffs citing tool facts, album bible, track list and pairwise judge prompts, and a reasoning budget or no-think plan mode for local Qwen (research EP-23, pilot P1a F-P1-3). Acceptance: Prompt text is versioned and tested; mocked runs show the lint report in the repair turn; the 6-brief plan-quality A/B is defined before any benefit is claimed."

**Research basis**: docs/lab/prompt-kit/ (K1-K7, README gap table, test-protocol.md), docs/lab/engineering-plan.md EP-23,
docs/lab/p1/RESULTS.md (F-P1-3: local Qwen spent 94% of its output on reasoning, 4-14 minutes per plan; F-P1-4: plans
without a bass track, without REGISTER on leads, with one 30-bar padding section, and critics that neither caught nor
fixed this), docs/round5/research/song-craft-register.md (MG-625 row: S1101, S1106, S1109, S1110, S1126).

**Predecessor**: MG-624 (refused plan retention), merged into this branch's base. MG-619 (plan lint) provides the lint
report used in the repair turn; MG-614 (specialist stage) and MG-611 (tool-use prompting) provide the role prompts that
this feature upgrades. Divergence note: Round 5 records are not in the ledger yet (the lead records them).

**Audience**: this is a developer- and agent-facing feature. Its "users" are the person who asks the AI for a plan,
the models that read the prompts, and the engineers and research lead who audit which prompt produced which request.
In plain words: the product now gives the AI the same written craft rules that worked in the lab, tells it exactly what
was wrong when its plan fails, and keeps every prompt version on record so results can be compared fairly. Prompt
identifiers, diagnostic codes and the provider request fields named below are the observable surface of this feature
(what a request carries and what the payload preview shows), not internal design.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented, reversible defaults (owner rule: work autonomously; no owner blocker).

- Q: Should plans that validate but break kit rules (no harmony, no bass) be refused by default? → A: No; they are
  proposed with `plan.kit.*` advisories. Kit enforcement is an explicit planner option (off by default) so MG-593 and
  MG-624 behaviour and tests stay unchanged; the A/B decides whether to switch it on.
- Q: Do lint errors refuse a model reply? → A: Yes, for model replies in the planner (they are deterministic compile
  failures, MG-619); the stand-alone checker used by person repairs and the offline planner keeps its MG-593 checks.
- Q: What reasoning default does the plan stage use for a local model, and is it persisted? → A: `low`, carried on the
  request (not persisted beyond the existing request digest); "model default" sends nothing, "off" sends the thinking
  switch. It is ignored by the Claude adapter, whose effort stays the MG-588 derived connection setting.
- Q: Where does the critic diff go? → A: Into the critic report only (`diff` plus its check result); it is never applied
  (applying is EP-7, a later feature). The critic asks for a diff only when the caller passes the plan text.
- Q: How is the A/B "defined"? → A: A protocol document under the spec's contracts with 6 fixed briefs, prompt arms
  v1/v2 per provider, seeds 1-3, metrics, stop rules and an offline dry-run harness check; a Python checker in CTest
  verifies it and that its prompt hashes match the catalogue; nothing is run against a real provider.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A plan request that states the craft rules and a repair turn that says exactly what failed (Priority: P1)

A person asks the connected model (Claude or local Qwen) for a song plan. The request now states the rules the pilots
showed were missing: harmony is required, a bass track and a lead are required, every track names its register, the
register layout covers the whole mix, sections are 8 to 16 bars (4 only for an intro or outro) and divisible by their
harmony loop, theme length matches its loop, and an avoid list of engines and constructs that do not work. When the
model's plan is rejected, the single repair turn lists every failed check with its location, the checker's full
message and the required fix, plus the lint report of the rejected plan, so the model does not have to guess.

**Why this priority**: Pilot P1a plans lacked bass, registers and hooks, and the current repair turn names only codes
(README gap table). This is the main lever of EP-23 and the acceptance criterion "mocked runs show the lint report in
the repair turn".

**Independent Test**: With a scripted (mock) provider whose first reply is a plan with a lint error (for example a bass
register below the bass role range), the planner sends one repair request whose text contains the check code, location,
message, fix hint and the lint report; the second (valid) reply is proposed.

**Acceptance Scenarios**:

1. **Given** an empty brief and the default prompt version, **When** the plan request is built, **Then** its system text
   is the versioned kit plan prompt (rules on harmony, bass, REGISTER, 8-16-bar sections, loop length, register layout,
   avoid list) followed by the MGL model reference, and its prompt id and version are recorded.
2. **Given** a first reply whose MGL loads but has lint errors, **When** the planner receives it, **Then** the attempt
   needs repair and the repair request contains each lint error as "code | where | message | required: hint" and a
   bounded lint report.
3. **Given** a first reply that does not parse, **When** the planner receives it, **Then** the repair request contains
   the full parse message (not only the code) and states that no lint report could be made.
4. **Given** a reply that validates but misses kit rules (no harmony, no bass track), **When** kit enforcement is off
   (the default), **Then** the plan is proposed as before and the kit findings are returned as advisories; **When**
   kit enforcement is on, **Then** the plan is sent back for repair with those findings.

---

### User Story 2 - Versioned prompt catalogue with pinned hashes (Priority: P1)

Engineers and the research lead can see which prompt text produced a request: every product prompt of this feature
lives in one catalogue with an id, a version, the lab source file it came from, and a content hash. Earlier prompt
versions stay available so earlier recorded requests can be explained.

**Why this priority**: "Prompt text is versioned and tested" is the first acceptance criterion; the A/B needs both the
old and new plan prompts.

**Independent Test**: A test lists the catalogue, checks ids, versions and lab attributions, recomputes every hash and
compares it with the pinned values; rendering a template with a missing or unknown placeholder fails.

**Acceptance Scenarios**:

1. **Given** the catalogue, **When** it is listed, **Then** it contains the plan (v1 historical, v2 kit), plan repair
   (v1, v2), melody (v1, v2), critic MGL-diff, album bible, track list, pairwise judge and their repair texts, each with
   a pinned SHA-256.
2. **Given** a template and a variable map missing one placeholder, **When** it is rendered, **Then** rendering fails
   with a stable error naming the placeholder.
3. **Given** the v1 plan prompt, **When** a request is built with version 1, **Then** the text and request digest equal
   the MG-593 behaviour (historical reproduction).

---

### User Story 3 - Melody role sees the chords per beat (Priority: P2)

When the melody role (hook proposals and the MG-614 melody specialist window) consults a provider, it receives the
chord sounding on every beat with its chord tones and is told that strong-beat notes must be chord tones; hooks from a
provider that miss chord tones on strong beats are not used.

**Why this priority**: AI-written themes with chord facts reached 0.99-1.00 strong-beat chord fit against 0.44-0.77 for
engine leads (prompt-kit K5); without the chords the rule cannot be followed.

**Independent Test**: A hook request with chords produces a provider request listing "bar b beat k: symbol (tones)";
a mock hook with a non-chord tone on beat 1 falls back with a named reason; a request without chords keeps working.

**Acceptance Scenarios**:

1. **Given** a melody request with chord slots, **When** a provider is consulted, **Then** the request text lists every
   beat's chord and tones and the strong beats.
2. **Given** a scripted hook whose strong-beat notes are not chord tones (share below 0.9), **When** it is checked,
   **Then** the provider hooks are dropped with reason "strong-beat chord tones".
3. **Given** the melody specialist window in a song with chords, **When** the specialist consults the provider, **Then**
   the brief includes the window's chords per beat.

---

### User Story 4 - Critic answers with an MGL diff that cites facts (Priority: P2)

When the independent critic is given the current plan text and a provider, it asks for at most 3 statement-level MGL
changes, each citing the numbered facts (from the offline findings) that motivate it, instead of prose commentary. The
reply is checked: JSON shape, at most 3 changes, base revision, statements exist, every change cites an existing flagged
fact, locked statements untouched. Invalid replies are not used (announced fallback reason).

**Why this priority**: Prose critique never became notes (F-P1-4, literature L4); the diff is executable later (EP-7).

**Independent Test**: A scripted reply with a valid diff is accepted and listed in the report; replies citing an unknown
fact, more than 3 changes, an unknown statement or a locked track are rejected with a reason.

**Acceptance Scenarios**:

1. **Given** plan text and findings, **When** the critic asks the provider, **Then** the request lists the facts as F1..Fn
   and the plan, and states the diff contract.
2. **Given** a valid reply, **When** checked, **Then** the report carries the diff; nothing is applied.
3. **Given** no plan text, **When** the critic runs, **Then** it behaves exactly as before (commentary only).

---

### User Story 5 - Album bible, track list and pairwise judge prompts ready for their callers (Priority: P3)

The album (MG-629) and judge (MG-631) features can build their requests from the catalogue: album bible, track list
with arc rules, and a pairwise judge whose two runs swap the order and use fresh labels.

**Independent Test**: Request builders produce the expected system text, rendered user text, and (judge) two requests
with swapped facts and distinct labels.

**Acceptance Scenarios**:

1. **Given** an album brief and track count, **When** the bible request is built, **Then** it uses the catalogue text and
   names the JSON contract `mg.album.bible/1`.
2. **Given** two fact blocks, **When** the judge requests are built, **Then** run 2 presents the versions in the opposite
   order with labels different from run 1.

---

### User Story 6 - Local Qwen plans without spending most of its output on reasoning (Priority: P2)

A person planning with a local reasoning model (Qwen in LM Studio) gets an explicit reasoning setting for the plan
request: model default (nothing sent), low/medium/high effort, or thinking off. The plan stage defaults to low effort;
the setting is recorded in the request digest and shown in the payload preview. Claude requests are unaffected.

**Why this priority**: F-P1-3: 94% of Qwen output was reasoning, 4-14 minutes per plan.

**Independent Test**: The local request body contains `reasoning_effort: "low"` for a default plan request, the
thinking-off switch for "off", and no reasoning field for "model default"; the Claude body never contains them.

**Acceptance Scenarios**:

1. **Given** the default plan options, **When** the request is sent to a local OpenAI-compatible endpoint, **Then** the
   body carries `reasoning_effort` "low".
2. **Given** reasoning "off", **Then** the body carries the chat-template switch that disables thinking.
3. **Given** a request without a reasoning setting, **Then** the body is byte-identical to before.

---

### User Story 7 - The 6-brief plan-quality A/B is defined before any benefit claim (Priority: P1)

A runnable protocol fixes the 6 briefs, arms (v1 vs v2 plan prompt, per provider), seeds, metrics and stop rules. An
offline dry run with scripted replies proves the protocol harness works; no real provider is contacted, and no benefit
is claimed until the owner approves a run.

**Independent Test**: The protocol file and its checker run in CTest; the checker verifies 6 briefs, both arms, the
metrics list, the no-claim statement and that the prompt hashes named in it match the catalogue.

**Acceptance Scenarios**:

1. **Given** the protocol, **When** the checker runs, **Then** it finds exactly 6 fixed briefs, arms v1/v2, seeds 1-3,
   the metric list and the statement that no benefit is claimed before the run.

### Edge Cases

- Lint report too large: the repair turn carries at most 20 findings and states how many were left out; the full text
  stays under 16 KiB.
- Reply has no MGL at all: repair turn says so; no lint report.
- Lint itself skipped rules (invalid timeline): the skipped rules are listed so the model knows the report is partial.
- Rendering a prompt with a value that contains `{{`: values are inserted literally, never re-expanded.
- A provider ignores the reasoning field: behaviour is as before (documented limitation; not verified against LM Studio).
- A provider rejects the reasoning field (an error reply): the plan request fails like any rejected provider request
  (MG-593 provider failure; the offline fallback is announced, never silent). The request is not resent automatically,
  with or without the field. As built, the studio has no control to change the setting (GUI changes are a non-goal).
- Critic diff for a statement that is locked or names a locked track: rejected.
- Judge reply malformed: counts as a tie (judge caller, MG-631); this feature provides the format repair text only.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The product MUST keep one prompt catalogue holding, per prompt: id, version, purpose, lab source file,
  text, and a SHA-256 of the text; it MUST be listable as JSON.
- **FR-002**: Templates MUST use `{{NAME}}` placeholders; rendering MUST fail with `orch.prompt.missing_value` for a
  placeholder without value and `orch.prompt.unknown_value` for a value without placeholder; values are inserted
  literally.
- **FR-003**: The plan request MUST default to the kit plan prompt (v2) whose rules require: HARMONY (one 4-bar loop per
  section type), a BASS track, a harmony part and a LEAD, ROLE and REGISTER on every track, section length 8-16 bars
  and a multiple of 4 (4 only for INTRO or OUTRO), loop length dividing section length, theme length equal to its loop,
  the whole-mix register layout (bass at or above E1, accompaniment width at least 24 semitones, no two sustained parts
  in one band), the engine and construct avoid list, and original music only. The avoid list is, in full: the engines
  `cpx_contrary_motion`, `vl_register_aware`, `vl_contrary_outer`, `cnf_fugal_exposition` and `expect_phrase_arch`
  (the lab kit's global avoid list, `docs/lab/prompt-kit/03-s0-song-spec.md`, from the engine cookbook), and the
  constructs FOLLOW, VARIATION, DEVELOPMENT, VOICING and `ENERGY ... TO`, which MGL records but does not realise. The
  section-length rule follows the lab kit (`docs/lab/prompt-kit/03-s0-song-spec.md`: at least 8 bars, 4 allowed only for
  INTRO or OUTRO; `02-tracklist-arc.md`: multiples of 4) with the 16-bar upper bound from pilot P1 (F-P1-4,
  `docs/lab/p1/RESULTS.md`: 8-16-bar sections rather than one long pad). It is stricter than, and does not change, the
  MG-593 validation limits (1 to 64 sections, every section at least 1 bar): a plan within those limits that breaks the
  kit length rule is still proposed with a `plan.kit.section_length` advisory unless kit enforcement is on (FR-006).
- **FR-004**: The v1 plan prompt MUST remain selectable and produce the MG-593 request unchanged.
- **FR-005**: The repair turn (v2) MUST list every reason as `code | where | message | required: hint` and include the
  lint report of the rejected plan when it loaded (at most 20 findings, with the counts and skipped rules).
- **FR-006**: Lint errors of a loaded model reply MUST send the attempt to repair (or refusal after the repair turn).
  Kit rule findings (`plan.kit.*`) MUST be reported as advisories and MUST refuse only when kit enforcement is enabled.
- **FR-007**: Person repairs (MG-624) and the offline planner MUST keep their current checks.
- **FR-008**: The melody hook request MUST accept chord slots and list chord and chord tones per beat with the strong
  beats; with chords given, provider hooks below 0.9 strong-beat chord-tone share MUST be dropped with a reason.
- **FR-009**: The melody specialist brief MUST include the window's chords per beat when the song has chords.
- **FR-010**: The critic MUST, when given plan text and a provider, request an MGL diff (`mg.critic.mgl_diff/1`, at most
  3 changes, each citing fact ids) and check it (shape, count, revision, statement exists, cited facts exist and are
  flagged, locks untouched). Without plan text it MUST behave as before.
- **FR-011**: The catalogue MUST hold album bible, track list and pairwise judge prompts with request builders; the judge
  builder MUST return two requests with swapped order and fresh labels.
- **FR-012**: Requests MUST carry an optional local reasoning setting (model default, off, low, medium, high); the local
  OpenAI-compatible body MUST send `reasoning_effort` for low/medium/high and the thinking-off switch for off, and
  nothing when unset; the Claude body MUST ignore it. The plan stage default MUST be low.
- **FR-013**: The reasoning setting MUST be part of the plan request digest and the audit request hash only when set, so
  hashes of requests without it are unchanged.
- **FR-014**: A runnable A/B protocol for the 6 fixed briefs MUST be committed with an executable checker in CTest, and
  no document of this feature may claim a quality benefit.
- **FR-015**: Every change of an existing prompt or request hash (the default plan request moving from v1 to v2, the
  melody hook system text) MUST be recorded explicitly in the feature evidence README with old and new hashes; the v1
  texts stay in the catalogue unchanged.

### Non-functional

- **NFR-001**: The catalogue and request builders are in the Qt-free core; no network, no I/O.
- **NFR-002**: No provider call in tests (scripted providers only); mocks are labelled mock.
- **NFR-003**: Prompt texts contain no artist names, URLs, paths or credentials.
- **NFR-004**: The repair turn stays below 16 KiB of added text.
- **NFR-005**: Human control is preserved: critic diffs are only reported, never applied (applying is EP-7, a later
  feature); every plan, from either prompt version, with or without kit enforcement and after any repair turn, is only
  proposed and still needs the person's review and approval (MG-593 adoption) before it changes the song; kit checks
  report or refuse but never edit a plan.

### Non-goals

- Running the A/B or any real provider; applying critic diffs to the plan (EP-7); the album object (MG-629); judge
  aggregation and flip rate (MG-631); the S0 song-spec stage (kit K3) and the S2 theme-writing stage (K5 JSON themes).
- Changing the GUI.

### Key Entities

- **Prompt entry**: id, version, purpose, lab source, text, hash.
- **Plan prompt options**: prompt version, kit enforcement flag, local reasoning setting.
- **Plan reason**: code, where, message, hint (new, optional).
- **Critic fact / diff change**: fact id, text, flagged; change op, statement key, new text, evidence ids, expected.

### Data ownership

Prompt texts are project-authored (lab kit, MIT); request records stay as in MG-593 (hashes only, no raw replies).

## Success Criteria *(mandatory)*

- **SC-001**: Every prompt the product can send is traceable: 100% of catalogue entries have a recorded fingerprint that
  matches their text, so any recorded request can be tied to the exact prompt version that produced it.
- **SC-002**: When a plan fails, the model's second (repair) request shows it every failed check with its message and
  required fix, plus the lint report (demonstrated with a scripted provider).
- **SC-003**: Choosing the historical prompt reproduces the earlier plan request exactly (same request fingerprint as
  MG-593).
- **SC-004**: Earlier behaviour of AI planning, refused-plan repair and the specialist roles is unchanged (their existing
  MG-593, MG-624 and MG-614 checks pass unchanged).
- **SC-005**: The A/B protocol checker passes and confirms 6 briefs, 2 prompt arms, 3 seeds and the no-claim rule.

## Assumptions

- Default local reasoning for the plan stage is `low` (S1126 documents low as a supported level; the OpenAI-standard
  `reasoning_effort` field is the least likely to be rejected by an OpenAI-compatible server); `off` uses the
  `chat_template_kwargs.enable_thinking=false` switch. Whether LM Studio forwards either is unverified (limitation).
- Kit enforcement defaults to off so MG-593 plans that validate keep being proposed; the A/B decides whether to enable it.
- Lab prompt texts are project-authored and may be copied with attribution comments.
