# Feature Specification: MG-616 Example corpus repair

**Feature Branch**: `feat/mg-616-corpus-repair` (warm slot 7; spec directory `616-mg-616-example-corpus-repair`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "MG-616 Example corpus repair: Give the example MGL corpus songs REGISTERs and better-suited lead engines so their leads are singable and every song passes its own gate (research EP-6). Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: All corpus songs pass the hard gate; leads stay within 2 octaves; changed fixture hashes recorded explicitly. Preserve existing functionality and approved Round 4 decisions."

**Dependency and divergence**: The plan names MG-615 (theme recurrence for MGL songs) as the conservative predecessor.
MG-615 changes theme tagging in parallel and is not recorded yet; this feature touches only the corpus plans, the
corpus manifest pins and a new test, so it does not wait for MG-615. If MG-615 changes compiled bytes of corpus songs,
the lead re-pins on merge (divergence note). MG-618 (gate reasons), MG-619 (plan lint) and MG-621 (engine changes)
also run in parallel; this feature uses the gate, the MGL language and the engines exactly as they are on main.

## Clarifications

### Session 2026-12-03

Answered autonomously with documented, reversible defaults (Round 5 agent rules; no owner input needed, no blocker).

- Q: Which tracks must satisfy the 24-semitone rule: only role LEAD tracks, or every melody-carrying track? → A: Every
  role LEAD track of every manifest plan (songs and exercises); theme-only tracks in other roles (FIDDLE strings,
  HORNS brass) are measured and reported but not gated.
- Q: When is a lead "degenerate" and needs a different engine rather than only a REGISTER? → A: When, after a
  REGISTER, any section of the lead still spans more than 24 semitones, uses two or fewer distinct pitches, or has a
  stepwise ratio above 0.95 with interval entropy below 0.3; otherwise keep the engine and add only the REGISTER.
- Q: Should the pop HOOK theme be rewritten to fit the 4-bar chord loop? → A: No. Themes stay as written; harmony
  following is MG-620, which measures on the pinned pre-repair copy. Only plan lines for REGISTER, ENGINE and engine
  parameters change.
- Q: Which songs may change at all? → A: Only songs failing the gate, the range rule or the degenerate-lead rule;
  every other song keeps its bytes and fingerprint.
- Q: How are hash changes recorded for later re-pinning if a parallel feature (MG-615, MG-621) also changes compiled
  bytes? → A: The manifest pins this branch's output; the evidence table lists old hash (main 01480aaf), new hash and
  reason; on a merge conflict the lead re-pins by compiling at seed 1 and the reasons stay valid.
- Q (lead, after MG-619 plan lint merged): must the repaired songs lint clean? → A: Yes for every non-theme rule: the
  nine songs and ex11 get REGISTERs on every melodic engine track (one sustained harmony part per band) and report no
  register, band, range or channel finding; the remaining `lint.theme.*` findings on the four themed songs are listed
  with reasons and asserted by exact count, because themes stay as written (MG-620 owns harmony-following themes).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A person or AI learns MGL from a corpus song that passes its own gate (Priority: P1)

Someone opens a shipped example song (the corpus under the MGL fixtures) to learn how a plan should look, compiles it
and checks it. Today three songs fail the hard gate as shipped (bass notes below the default bass range), so the
examples teach plans that the product itself refuses.

**Why this priority**: The corpus is the reference an AI songwriter and the documentation point to; an example that
fails its own gate is a defect in the teaching material and blocks the Round 5 lint and harmony features that use the
repaired corpus as their clean reference.

**Independent Test**: Compile every corpus song at its pinned seed and run the hard gate with the default
configuration; every song passes.

**Acceptance Scenarios**:

1. **Given** the repaired corpus, **When** each song is compiled at its manifest seed and gated, **Then** the gate
   passes with no error diagnostics.
2. **Given** a corpus song whose bass REGISTER reaches below the default bass range, **When** the new test runs,
   **Then** it fails naming the song and the gate diagnostic.

---

### User Story 2 - Corpus leads are singable lines, not sweeps or trills (Priority: P1)

The lead melody of each corpus song stays within two octaves and moves like a melody (mostly steps with some leaps),
instead of sweeping five octaves or trilling between two adjacent notes.

**Why this priority**: The research lead found three of four inspected leads degenerate (pop lead MIDI 36-96, jazz
SAX and rock SOLO two-note trills), so the corpus models poor melodic writing.

**Independent Test**: For every corpus song, every lead-role track's pitch range (highest minus lowest note) is at
most 24 semitones, and the evidence lists stepwise ratio and interval spread before and after.

**Acceptance Scenarios**:

1. **Given** the repaired corpus, **When** every lead-role track is measured, **Then** its range is at most 24
   semitones.
2. **Given** a lead-role track spanning more than 24 semitones, **When** the test runs, **Then** it fails naming the
   song, the track and the range.
3. **Given** a repaired lead, **When** the evidence is read, **Then** it shows the before/after stepwise ratio, lead
   range and interval entropy, and no lead is a two-pitch line.

---

### User Story 3 - Reviewers see every changed fingerprint with a reason (Priority: P2)

Each corpus song's compiled MIDI is pinned by a SHA-256 fingerprint. A reviewer sees, for every song changed, the old
fingerprint, the new one and the reason, and the pre-repair pop song is kept unchanged as a pinned fixture for MG-620.

**Why this priority**: Fixture hashes must be preserved or changed explicitly (constitution and CLAUDE.md); MG-620
measures its harmony-following option on the pre-repair pop hook (49% strong-beat chord fit).

**Independent Test**: The evidence hash table lists old hash, new hash and reason for each changed song; the pinned
pre-repair copy compiles to the old pop fingerprint.

**Acceptance Scenarios**:

1. **Given** the manifest, **When** compared with main, **Then** every changed `midi_sha256` appears in the evidence
   table with a reason and every unchanged one is listed as unchanged.
2. **Given** the pinned pre-repair pop copy, **When** compiled at seed 1, **Then** its fingerprint equals the
   pre-repair pin.

### Edge Cases

- A REGISTER narrower than an engine accepts (accompaniment engines refuse about an octave or less; `bi_*` bass engines
  need at least 15 semitones): the song would not compile; the repair must choose registers the engine accepts.
- A lead track that plays several sections with section-level engine overrides: the range is measured over the whole
  track, all sections together.
- A lead given as a THEME with fixed pitches: its range is the theme's range and must also stay within 24 semitones.
- Theme-only melody tracks in non-lead roles (strings fiddle, brass horn call) are measured and reported but the
  24-semitone rule applies to lead-role tracks (the research rule targets leads).
- A repair that improves metrics by gaming (for example two-note oscillation, halved note count): rejected by
  inspecting stepwise ratio, interval entropy and pitch count together, not one metric.
- The pre-repair copy must not be picked up by the corpus manifest completeness check or the originality guard that
  compares corpus themes with other fixtures.
- The pop HOOK theme is kept as written, and this is consistent with the two-octave rule: it is played by the
  lead-role track HOOK_LINE and spans 7 semitones (D5..A5), so it meets FR-002 without change. MG-620 measures its
  harmony-following option on the pinned pre-repair copy, whose HOOK and HOOK_LINE are byte-identical to the repaired
  song's (only REGISTER, ENGINE and engine-parameter lines of other tracks change), so the pin stays a valid baseline.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every song in the corpus manifest MUST pass the hard gate with the default gate configuration when
  compiled at its manifest seed.
- **FR-002**: Every lead-role track of every manifest plan (songs and exercises) MUST span at most 24 semitones.
- **FR-002a**: Only plans failing FR-001, FR-002 or the degenerate-lead rule (a lead section with more than 24
  semitones, two or fewer distinct pitches, or stepwise above 0.95 with interval entropy below 0.3) change; all other
  plans keep their bytes and fingerprints.
- **FR-003**: Each corpus song whose lead was degenerate (FR-002a: sweep over 2 octaves, two-pitch line or trill) MUST get a
  REGISTER on its lead tracks and, where the register alone does not fix the line, a better-suited existing lead
  engine or existing engine parameters (no engine code changes).
- **FR-004**: Bass parts that fall below the default bass range MUST get a REGISTER inside it.
- **FR-005**: Repairs MUST keep each song's form, sections, harmony, key, tempo, meter, themes, title and duration
  (285-315 s) unchanged, and every plan MUST stay canonical, warning-free and use only realized constructs.
- **FR-006**: A new automated test MUST compile every corpus song, assert the gate passes and assert every lead-role
  track spans at most 24 semitones, naming song and track on failure.
- **FR-007**: Before any change, the current pop song MUST be copied unchanged to a pinned pre-repair fixture with its
  current fingerprint, outside the corpus directory, and a test MUST assert the copy still compiles to that fingerprint.
- **FR-008**: Every changed corpus fingerprint MUST be updated in the manifest and recorded in the evidence with old
  hash, new hash and reason; any other place that pins corpus output MUST be updated or shown unaffected.
- **FR-009**: The evidence MUST give, per song, before and after: gate result, lead range, stepwise ratio and
  strong-beat chord-tone share of the lead where it can be measured, with the measuring method named.
- **FR-011**: The repaired songs (and ex11) MUST report no MG-619 lint finding other than `lint.theme.*`; the
  lint check MUST assert this with the exact remaining theme-finding count per plan, and accompaniment REGISTERs MUST
  not raise whole-mix register collisions by more than 0.05 on any song (lab collide.py).
- **FR-010**: Corpus provenance MUST stay original: no copied songs, no artist imitation; existing originality guards
  MUST keep passing.

### Non-functional requirements

- **NFR-001**: The new test runs in the Release suite (`windows-msvc-release`; the lead gate builds Debug as a compile check only). The corpus QtTest program `test_mgl_corpus` is built only when Qt is
  enabled, so it is not part of the Qt-free core build (`windows-msvc-core-release`), where the `cli.mgl_corpus_*`
  tests (validate, compile twice at seed 1, byte-compare) keep proving that a corpus song compiles without Qt. The new
  test completes within the existing corpus test time budget (nine five-minute songs, a few seconds).
- **NFR-002**: Compilation stays deterministic: two compiles of each repaired song give identical bytes.
- **NFR-003**: No network, provider or model use; no listening is claimed; metrics are guards, not quality judgements.
- **NFR-004**: Not applicable by scope, stated so reviewers need not look for them: workspace locks and revisions,
  durability/checkpoints, consent, privacy of user data and keyboard access are untouched (no product code, UI or
  stored user data changes; the plans are test fixtures read by tests and the documentation).

### Non-goals

- Changing engines, the gate, MGL grammar, theme tagging, lint or metrics (MG-615, MG-618, MG-619, MG-621).
- Making THEMEs follow harmony (MG-620); the pop hook is kept as written.
- Rewriting songs, adding sections or new themes; exercises in the corpus are not in scope unless they fail the
  new checks.

### Key Entities

- **Corpus song**: an MGL plan in the corpus manifest with family, purpose, seed and pinned MIDI fingerprint.
- **Lead-role track**: a track with role LEAD in a corpus song; its range and line shape are the repair target.
- **Pre-repair fixture**: an unchanged copy of the pre-repair pop song with its original fingerprint, owned by tests,
  consumed by MG-620.
- **Hash change record**: old fingerprint, new fingerprint, reason, per changed song, in the feature evidence.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 9 of 9 corpus songs pass the hard gate (before: 6 of 9 measured at seed 1 on main 01480aaf: lofi, jazz and
  cinematic fail on bass range; the research trial inspected 4 songs and found 2).
- **SC-002**: 100% of lead-role tracks in the corpus span at most 24 semitones (before: 7 of 9 songs have a lead
  spanning 34-60 semitones; the pop lead spans 60).
- **SC-003**: No repaired lead is a two-pitch line; every repaired lead-role engine track's stepwise ratio, measured over
  the whole track, lies between 0.3 and 0.95 (sections are held to the FR-002a degenerate rule only).
- **SC-004**: 100% of changed fingerprints are listed with old hash, new hash and reason.
- **SC-005**: All previously passing corpus, robustness and CLI corpus tests still pass.

## Assumptions

- "Corpus songs" are the nine `kind: song` entries of the corpus manifest; the twelve exercises are checked by the new
  test too but are expected to pass unchanged.
- Repairs change only REGISTER, ENGINE and engine-parameter lines (see Clarifications); themes stay as written.
- "Passes its own gate" means the hard gate with the default configuration (default instrument range per role), as
  the CLI `analyze` reports it; MG-618 may later honour REGISTER/PROGRAM, which only relaxes the check.
- "Within 2 octaves" means highest minus lowest MIDI pitch of a lead-role track at most 24 semitones (a lab rule, not
  a perceptual threshold; research register MG-616 row).
- Strong-beat chord-tone share is measured with the lab prototype `docs/lab/songs/fit.py` (read-only use) and is
  reported, not gated.
