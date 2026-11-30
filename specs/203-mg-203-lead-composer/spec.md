# Feature Specification: MG-203 Lead composer

**Feature Branch**: `worktree-agent-a57c2f0b3686466cf` (spec directory `203-mg-203-lead-composer`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-203 Lead composer: Plan genre, mood, tempo, form, energy and musical narrative. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Long-form plan and explicit intent constraints. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (offline algorithmic path; provider optional and only exercised with the scripted mock in tests).

- Q: How is the form built when the brief requests none? → A: Target bars T = duration x tempo / 60 / (quarters per bar), rounded to a multiple of 4 (minimum 4). Reduced forms for small T (1 group: THEME; 2: VERSE CHORUS; 3: INTRO VERSE CHORUS; 4-6: INTRO VERSE CHORUS OUTRO); otherwise INTRO, k x (VERSE, CHORUS), BRIDGE, BUILD, CLIMAX, OUTRO with the smallest k >= 1 such that no section exceeds 32 bars (k = 1 omits BRIDGE and BUILD when T < 48). Bars are allotted by type weights (intro 1, verse 2, chorus 2, bridge 1.5, build 1, breakdown 1, climax 2, outro 1, theme 2) in 4-bar groups, each section 4..32, rounding corrected deterministically so the total equals T.
- Q: How does mood influence the plan, and how is it checked? → A: A fixed mapping: calm/peaceful/dreamy/relaxed (energy x0.8, tempo in the lower third of the genre range, major default), dark/sad/melancholic/nostalgic (minor default, tension +0.1), happy/bright/uplifting/joyful (major default, tempo in the upper third), tense/aggressive/energetic/epic (energy x1.1 capped at 1, tension +0.15, upper third). Other moods are recorded without mapping. Mood is "recorded" by the checker with the mapping that was applied; explicit tempo/key override the mood defaults and the conflict is noted.
- Q: When is a constraint "satisfied"? → A: tempo |plan - value| < 0.5 BPM; key: same tonic pitch class and mode; meter: exact; duration: planned seconds within max(5% of target, one 4-bar group); genre: same profile id; form: the requested section types appear in order (subsequence) in the plan; energy: the shape predicate of FR-003; exclude: no track with the excluded role.
- Q: What may a provider contribute and in what format? → A: Only a form suggestion (ordered section types with weights 0.5..4, at most 64), an energy shape and one narrative sentence per section (printable text, at most 200 bytes each), as strict JSON. An explicit brief form or energy shape always wins over the suggestion. The request carries the symbolic brief as JSON (genre id, mood word, tempo, key, meter, target bars, requested form types, energy shape, excluded roles), one call, max output tokens min(budget, 1024), default time budget 60 s.
- Q: Is free text accepted? → A: Yes, optionally; it is compiled locally with the existing MG-064 prompt compiler to fill unset fields (those count as explicit) and is never sent to a provider. Free text containing an artist or song reference marker ("in the style of", "sounds like", "sound like", "cover of", "like the song") is refused.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A long-form plan from a brief (Priority: P1)

A producer gives a short brief (genre, mood, tempo, key, meter, duration, optional form and energy shape, and
optional exclusions such as "no drums"). The lead composer turns it into a complete song plan: a section-by-section
form that fills the requested duration (from under a minute to 20 minutes), an energy curve with a climax placed
deliberately, per-section narrative roles (establish, develop, contrast, rise, climax, release, resolve), harmony
per section with cadence goals, a seed theme and an ensemble drawn from the genre profile. The plan is an MGL plan,
so it compiles to the score of record, and it is delivered as a proposal through the MG-202 state (staged, then
approved by the user), never as a direct edit.

**Why this priority**: The lead composer sets the frame every other role (theorist, melody, harmony, rhythm
specialists) works inside; without a long-form plan there is nothing coherent to refine.

**Independent Test**: a brief for a 5-minute progressive trance piece at 128 BPM in D minor yields a plan whose
compiled length is within one bar-group of 5 minutes, whose sections cover the whole duration without gaps,
whose climax is in the last 40% of the piece, and which compiles without errors; staging it through the
composition state changes nothing until it is approved.

**Acceptance Scenarios**:

1. **Given** a 5-minute brief, **When** the plan is produced, **Then** its total duration is within 5% (or one 4-bar group) of 300 seconds, the sum of section bars equals the plan's total bars and the plan compiles.
2. **Given** a 20-minute brief, **Then** the plan has at most 64 sections, no section longer than 32 bars, at least two returns of the main statement section type and still compiles.
3. **Given** briefs with energy shapes arch, build, wave, steady and late climax, **Then** the section energy curves follow the shape (arch and late climax peak in the climax section; build is non-decreasing; steady stays within 0.15; wave alternates).
4. **Given** the same brief and seed, **Then** the plan is byte-identical; a different seed may change the seed theme but never the explicit constraints.

---

### User Story 2 - Explicit intent constraints (Priority: P1)

Every explicit choice in the brief becomes a hard, user-owned intent constraint (genre, mood, tempo, key, meter,
duration, requested form, energy shape, exclusions). Every choice the lead composer makes on the user's behalf
becomes a soft constraint owned by the lead composer, with a rationale ("default from genre profile", "mood calm:
lower tempo half of the genre range"). A checker reports, for every constraint, whether the plan satisfies it,
with an explanation; conflicts between explicit choices (for example a cheerful mood in an explicit minor key) are
reported transparently and the explicit hard value wins.

**Why this priority**: This is the feature's acceptance; constraints are what later roles and the user check
revisions against.

**Independent Test**: for a brief with every field set, the user constraints contain one hard constraint per
field, the lead composer's proposal contains only lead-owned soft constraints, and the checker reports every hard
constraint as satisfied; a mutated plan (tempo changed) is reported as violating the tempo constraint.

**Acceptance Scenarios**:

1. **Given** a brief, **Then** each explicit field yields exactly one hard constraint owned by the user and each defaulted field yields one soft constraint owned by the lead composer with a non-empty rationale.
2. **Given** a plan and its constraints, **Then** the checker marks each constraint satisfied, violated or recorded (not measurable, for example mood) with an explanation.
3. **Given** a conflict between explicit fields, **Then** the plan follows the explicit hard field and the conflict is listed in the plan notes.

---

### User Story 3 - Optional model assistance, offline by default (Priority: P2)

With no model provider the lead composer is fully functional (deterministic, algorithmic). When the user has
enabled a provider, the lead composer may ask it for a form and narrative suggestion. The request contains only
a minimized symbolic brief (no free text, no file paths, no secrets), one call, bounded tokens and time. The answer
is validated; anything invalid, refused, over budget or failing falls back to the offline plan with the reason
recorded. Provenance always states whether a real model, a mock provider (never counted as a real model) or the
offline algorithm produced the narrative.

**Acceptance Scenarios**:

1. **Given** no provider, **Then** the plan's provenance is "offline algorithmic" and no call is made.
2. **Given** the scripted mock provider returning a valid suggestion, **Then** the suggestion is used, the provenance says mock (not a real model) and the hard constraints are unchanged.
3. **Given** a mock returning invalid data, a failure, or exceeding the budget, **Then** the offline plan is produced and the fallback reason is recorded.
4. **Given** any provider request, **Then** it contains no free-text prompt, no path-like or secret-like strings, and respects the token budget.

### Edge Cases

- Unknown genre: refused with the list of known genre profile ids.
- A brief referencing an artist or a specific song ("in the style of", "sounds like"): refused (no artist imitation).
- Duration too short for any form (under 4 bars) or above 20 minutes: refused.
- Tempo outside 20..300 BPM, unsupported meter, unknown mode: refused with a typed error.
- Excluding every role of the genre profile: refused (nothing to play).
- Requested form types unknown: refused; requested form longer than the duration allows (fewer than 4 bars per section): refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The lead composer MUST produce a plan from a brief: genre profile, mood, tempo, key, meter, form (ordered sections with type, bars, energy start/end, tension, narrative role, harmony), seed theme, ensemble and a narrative (one sentence per section).
- **FR-002**: Section lengths MUST be multiples of 4 bars (4..32), cover the target duration (bars derived from seconds, tempo and meter) within 5% or one 4-bar group, and total at most 64 sections.
- **FR-003**: Energy shapes arch, build, wave, steady and late_climax MUST be supported; the default is arch, and the climax position MUST be recorded.
- **FR-004**: The plan MUST be emitted as an MGL plan that passes semantic validation and compiles.
- **FR-005**: Explicit brief fields MUST map to user-owned hard constraints; lead decisions MUST map to lead-owned soft constraints with rationale; constraint kinds are those of MG-202.
- **FR-006**: A checker MUST evaluate a plan against constraints (tempo, key, meter, duration, genre, form, energy, exclude: measurable; mood, narrative: recorded with the mapping used).
- **FR-007**: The lead composer MUST deliver its plan as an MG-202 plan-revision request authored by `lead_composer` with its soft constraints, so the state's approval and lock rules apply.
- **FR-008**: Provider use MUST be optional, minimized (symbolic brief only), bounded (one call, token cap, time cap) and validated, with fallback to the offline plan and provenance that labels mock providers as not real models.
- **FR-009**: Briefs referencing artists or songs MUST be refused; genre profiles are described in genre terms only.
- **FR-010**: Output MUST be deterministic for the same brief, seed and provider responses.
- **FR-011**: The role contract (role profile: id, title, responsibilities, outputs, provider policy) MUST be declared so later roles (MG-204..MG-218) reuse it.

### Key Entities

- **Brief**: genre, mood, tempo, key, meter, duration, form types, energy shape, exclusions, optional free text (local only).
- **Lead plan**: sections with narrative roles, energy curve, harmony, seed theme, ensemble, MGL plan, constraints, notes, provenance.
- **Constraint check**: constraint id, status (satisfied, violated, recorded), explanation.
- **Role profile** and **provenance** (source: offline, mock, model; calls; token usage; fallback reason).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Plans for 30 s, 2 min, 5 min, 10 min and 20 min briefs all compile and have durations within 5% or one 4-bar group of the target.
- **SC-002**: 100% of explicit brief fields appear as hard user constraints, and 100% of hard constraints are reported satisfied for unmodified plans in the test suite.
- **SC-003**: 0 provider calls without a provider; at most 1 call with one; 0 requests containing free text, path-like or secret-like strings.
- **SC-004**: Existing Debug, Release and core-only suites continue to pass.

## Assumptions

- Genre profiles are the existing MG-060 presets (10 profiles; MG-250 adds more later). Genre names are matched by id or display name, case-insensitively.
- The seed theme is a short placeholder hook; the melody specialist (MG-205) generates the real hooks.
- Non-goals: rendering audio, per-note composition, multi-role coordination (MG-218), GUI (MG-221).
- Sources: algorithmic composition surveys S043, S044 (register), and formal-function vocabulary S017 for narrative roles.
