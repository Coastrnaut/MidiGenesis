# Feature Specification: MG-214 Form specialist

**Feature Branch**: `worktree-agent-aa2f7586cc1d8077c` (spec directory `214-mg-214-form-specialist`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-214 Form specialist: Plan theme return, contrasting section, development and climax. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Recurrence constraints and form-aware checks. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (symbolic, offline, deterministic; provider optional and exercised only with the scripted mock).

- Q: How is the similarity of a track between two sections measured? → A: For each pitched (non-drum) track with notes starting in both sections, compare the bars the sections share (the first min(bars) bars of each). Events are (bar index inside the section, tick offset inside the bar, pitch minus the lowest pitch of the track in that section) for notes starting in those bars; similarity = Jaccard |E1 ∩ E2| / |E1 ∪ E2| (transposition invariant). Section similarity = mean over those tracks; unknown when no pitched track has notes in both sections. A return is `exact` when the events also match with absolute pitches.
- Q: Which thresholds decide the form role and the checks? → A: return when the best similarity to an earlier non-empty section is >= 0.8 (reference = the earliest section reaching the best value); development when 0.3 < best < 0.8; contrast when best <= 0.3; the first non-empty section is the theme; a section with no pitched note is empty. Scheme letters: theme and contrast take the next new letter, a return takes its reference's letter, a development takes its reference's letter plus `'`. Climax = the single section with the highest declared energy; no-climax (info) when the maximum is shared and there are >= 3 sections; early climax (info) when the climax's first bar < total bars / 3 and there are >= 3 sections. no-return (warning): >= 3 non-empty sections and no return; no-contrast (warning): >= 2 non-empty sections and no contrast or development.
- Q: How is a letter scheme turned into recurrence constraints? → A: An intent constraint of kind `form` whose value is either whitespace-separated labels or a run of letters (each optionally followed by `'`), one label per section in order. For section i with letter L: if L appeared first at section j, a plain label gives return(i, j) and a primed label gives development(i, j); a new letter gives contrast(i, j) for the first section j of every earlier letter. Request constraints are added after the scheme ones. A count mismatch or a malformed scheme gives one unknown finding and no derived constraints. Return is met at similarity >= 0.8, contrast at <= 0.3, development strictly between; climax when the section is the review's climax. Unknown sections or unknown similarity give status unknown.
- Q: Which regions may each device change, and how is it confirmed? → A: return (plan revision, one candidate): the track gets a plan theme made exactly from its reference-section notes (pitch names, durations, rests; monophonic only), plays the theme in the reference and target sections and keeps its planned engine elsewhere through section overrides; allowed region = the track in both sections; confirmed when the target's events equal the reference's with absolute pitches over the shared bars. contrast (transaction): `adjust_track` engine = a registered strategy for the track's role (not transition, not form, not the planned engine), `regenerate_phrase` of the target section, engine restored; confirmed at similarity <= 0.3 to the reference. development (transaction): the same shape with an `af_*` strategy for the role; confirmed when a bar of the target section recurs exactly later in the section and the similarity to the reference is < 0.8. climax (plan revision, one candidate): the target energy becomes min(1, max(others) + 0.1); when that does not exceed every other section, sections above 0.9 are lowered to 0.9 and the target set to 1; confirmed when the target is the single maximum after the dry run. Contrast and development also need a Jaccard distance >= 0.1 from the current target material and every kept candidate.
- Q: How are candidates scored and bounded? → A: at most 8 returned, at most 4 x candidates attempts, strategies in catalog order rotated by the seed, seeds ctx.seed, ctx.seed + 1, ... per round. Score: return 1; climax 1; contrast 1 - similarity; development 1 - |similarity - 0.55|. Known values of form.section_contrast, form.motif_recurrence, longform.theme_recurrence and longform.energy_arc_fit after the dry run are reported (never as quality).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Form analysis and form-aware checks (Priority: P1)

The producer asks the form specialist how the piece is built. For every section, in order, it reports:

- the section's bars, declared energy and pitched note density;
- how similar its material is to each earlier section;
- its **form role**: the opening **theme**, a **return** of an earlier section, a **development** of an earlier
  section (related but varied material), a **contrast** (new material), or **empty**;
- a form letter scheme (for example `A B A' A`) derived from those roles;
- the **climax**: the one section with the highest energy.

Form-aware checks become findings linked to the section, its first bar and the tracks involved:

- **no return**: a piece of three or more sections never brings earlier material back;
- **no contrast**: a piece of two or more sections never brings new or developed material;
- **no climax**: the highest energy is shared by several sections (informational);
- **early climax**: the climax starts in the first third of the piece (informational).

**Why this priority**: The acceptance names "form-aware checks"; every later step relies on this measurement.

**Independent Test**: hand-built scores whose sections repeat, vary or replace a bar pattern are classified as
return, development or contrast, matching an independent recount of the similarity in the test.

**Acceptance Scenarios**:

1. **Given** a score with sections A, B (new material), A2 (exact copy of A), **Then** the roles are theme, contrast, return and the scheme is `A B A`.
2. **Given** a score whose second section repeats the first transposed with a few changed notes, **Then** the role is development.
3. **Given** a score with no sections, **Then** the review reports `orch.form.no_sections`.

---

### User Story 2 - Recurrence constraints (Priority: P1)

The producer states the intended recurrence: "this section returns that one", "this section contrasts with that one",
"this section develops that one", "this section is the climax". Constraints come from the request, or from an intent
constraint of kind `form` holding a letter scheme (`A B A' C A`) with one label per section. Each constraint is
evaluated and reported as met, violated (warning finding) or unknown (informational finding with the reason), linked to
the section and its first bar.

**Why this priority**: The acceptance names "recurrence constraints".

**Independent Test**: a scheme `A B A` on a score whose third section is new material yields a violated return
constraint at that section's first bar; the same scheme on a score with an exact return is met.

**Acceptance Scenarios**:

1. **Given** a scheme with a different number of labels than sections, **Then** one unknown finding explains the mismatch and no constraint is derived.
2. **Given** a constraint naming an unknown section, **Then** it is reported as unknown, never as met.

---

### User Story 3 - Plan theme return, contrast, development and climax (Priority: P1)

The producer asks for form candidates naming a device, a target section, a reference section and (except for the
climax) a track:

- **return**: the track restates its exact material of the reference section in the target section (a plan revision
  that turns the reference material into a plan theme played in both sections, the other sections keeping the
  planned engine);
- **contrast**: the target section of the track is regenerated with a different registered strategy for the track's
  role, so that it shares little material with the reference section;
- **development**: the target section of the track is regenerated with a registered algorithmic-form strategy
  (rondo, variation set, arch, sonata-inspired, passacaglia, ground bass) whose material states and returns a figure
  inside the section;
- **climax**: section energies are revised minimally so that the target section is the only highest-energy section.

Every candidate is dry-run on a private copy and kept only when the device is confirmed afterwards by the same
measurement as User Story 1, no note outside the allowed region changes, and the lock invariant holds. Candidates are
deterministic per seed, distinct, bounded and ranked.

**Why this priority**: This is the planning side of the feature: "plan theme return, contrasting section, development
and climax".

**Independent Test**: a return candidate makes the target section an exact copy of the reference section for the track;
contrast candidates stay below the contrast threshold; development candidates contain a returning bar; the climax
candidate leaves exactly one highest-energy section; an independent recount confirms that nothing outside the allowed
region changed.

**Acceptance Scenarios**:

1. **Given** the same seed, **Then** the candidates are identical.
2. **Given** an unknown device, section, reference or track, the same section as target and reference, a track that does not play in the section, a section override engine, or a polyphonic reference for a return, **Then** the request is refused (`orch.form.bad_request`).
3. **Given** no candidate passes within the attempt bound, **Then** the result is `orch.form.infeasible` with every drop reason.

---

### User Story 4 - Locks and proposals (Priority: P2)

A locked track or a locked target section is refused (`orch.form.locked`); locked notes elsewhere survive every
candidate. A chosen candidate becomes an MG-202 proposal (a transaction, or a plan revision for return and climax)
authored by `form_specialist`; nothing changes before user approval, and the approved result equals the dry run.

### User Story 5 - Optional provider commentary (Priority: P3)

As for the earlier specialists: an optional, bounded and minimized commentary over the symbolic findings, with an
offline fallback and honest mock labelling. The analysis and candidates never depend on a provider.

### Edge Cases

- A section without pitched notes is `empty` and never counts as a return or a contrast.
- Sections of different lengths are compared over the bars they share.
- Drum tracks are excluded from similarity (repeating grooves would make every section a return).
- A development candidate in a section too short for the algorithmic-form strategies is dropped with the strategy's
  reason; if all are dropped the result is `orch.form.infeasible`.
- A return proposal after earlier transactions may change other notes on recompilation; such candidates are dropped
  ("notes outside the allowed region changed"), never staged silently.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The review MUST report every section's bars, energy, density, similarity to earlier sections, form role and scheme letter, and the climax.
- **FR-002**: The review MUST report no-return, no-contrast, no-climax and early-climax findings linked to a section, its first bar and the tracks involved.
- **FR-003**: Recurrence constraints (return, contrast, development, climax) from the request or from a `form` intent constraint scheme MUST each be reported as met, violated or unknown, never assumed met.
- **FR-004**: Candidates MUST use only registered strategies (algorithmic-form strategies for development) through MGL transactions or plan revisions, and change only the allowed region (the track in the target section; for return also the track in the reference section; for climax the section energies).
- **FR-005**: Every returned candidate MUST have its device confirmed after the dry run by the review's own measurement.
- **FR-006**: Candidates MUST be deterministic per seed and distinct, at most 8 returned, at most 4 x candidates attempts.
- **FR-007**: Locked tracks and target sections MUST be refused and locked notes MUST survive (MG-202 lock invariant on every dry run).
- **FR-008**: Candidates MUST become MG-202 proposals authored by `form_specialist`.
- **FR-009**: Provider use MUST follow the MG-203 policy.

### Key Entities

- **Form section**: label, first bar, bars, energy, density, similarities to earlier sections, role, scheme letter.
- **Recurrence constraint**: kind (return, contrast, development, climax), section, reference, status, measured similarity.
- **Form review**: sections, scheme, climax, constraints, findings, metrics, summary, provenance.
- **Form request / candidate**: device, section, reference, track, candidates; each candidate has an id, device, strategy, seed, the similarity after, confirmation, metrics, score, rationale and a transaction or revised plan.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every hand-built return, development and contrast section is classified correctly, and every hand-built violated scheme constraint is reported at its section's first bar.
- **SC-002**: 100% of returned candidates in the tests have their device confirmed and 0 changed notes outside the allowed region in an independent recount.
- **SC-003**: A return candidate yields an exact restatement (similarity 1) of the reference material in the target section.
- **SC-004**: 0 locked notes change; existing Debug, Release and core-only suites keep passing.

## Assumptions

- Formal functions (theme, return, development, contrast, climax) follow S017 (Caplin, formal functions); section
  similarity follows the self-similarity view of segmentation (S028, Foote); the energy arc follows S062 (narrative
  structure and tension). Thresholds are original documented defaults.
- Climax is defined from the declared section energies of the plan (the lead composer's energy curve), not from audio.
- Cross-section restatement uses the plan theme mechanism of MGL; theme notes take the theme velocity of the compiler.
- Non-goals: generating new section structure (lead composer), transitions at boundaries (MG-213), harmony and key
  plans (harmony specialist), any audio analysis.
