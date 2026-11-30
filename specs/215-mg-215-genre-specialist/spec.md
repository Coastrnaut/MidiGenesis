# Feature Specification: MG-215 Genre specialist

**Feature Branch**: `worktree-agent-aa2f7586cc1d8077c` (spec directory `215-mg-215-genre-specialist`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-215 Genre specialist: Select and adapt genre profiles without artist imitation. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Explicit style targets and transparent exceptions. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (symbolic, offline, deterministic; catalog profiles only; provider optional and exercised only with the scripted mock).

- Q: How is each core target measured? → A: tempo: every tempo of the score's tempo map lies in [tempoMin, tempoMax] of the profile preset (met), else missed; metre: every metre of the timeline equals the profile metre; key mode: the score key's scale name equals the preset default key's scale name (major, minor, ...); harmonic rhythm: the mean chord duration in bars lies in [0.5 x, 2 x] the preset's bars per chord, unknown without chords; role:<role>: some track of that role has at least one note. Advisory: engine:<track> for every score track whose role the profile lists with a strategy (expected = the profile strategy, actual = the plan engine of the track); metric:<id> for every style target of the metric style (expected = the advisory range, actual = the normalized value; met within, missed below or above, unknown when the metric is unknown). Missed metric targets are localized to the up to three most deviating bars (MG-272 bar slices) when the metric supports localization. The metric style is the profile id when it is a metric style name (house, funk, rock, hiphop, ...); otherwise by family: classical -> common_practice, popular -> pop_rock, electronic -> electronic; otherwise none (no metric targets, stated in the review).
- Q: How is a profile selected and ranked? → A: request profile (must be a catalog id, else `orch.genre.unknown_profile`); else the first `genre` intent constraint whose value is a catalog id (selection "intent"); a `genre` constraint naming no catalog id adds an info finding `genre.unknown_profile` and is ignored; else the best match (selection "best_match"). Ranking score = met / (met + missed) over the core targets (excepted and unknown not counted, 0 when none), ties in catalog order; the review shows the top five.
- Q: Which exceptions are automatic, and how are request exceptions validated? → A: a hard intent constraint of kind tempo (a number), meter ("N/D") or key (containing a scale name) whose value conflicts with the profile target makes that target excepted with origin "intent", owner "user" and the reason "hard intent constraint '<id>' (<value>) takes precedence over <expected>". Request exceptions need a non-empty reason (else `orch.genre.bad_exception` in the review and `orch.genre.bad_request` in proposals); one naming no target of the review is listed with a `genre.unused_exception` info finding (refused in proposals). Applied exceptions turn the target's status to "excepted" with an info `genre.exception` finding.
- Q: What do adaptation candidates change and how are they scored? → A: tempo (plan revision): every plan tempo outside the range moves to the nearest bound (a plan without tempo statement gets one at the nearest bound of the default 120 BPM when it lies outside); confirmed when every tempo of the dry run lies inside and every note is unchanged. engine:<track> (transaction): `adjust_track` engine = the profile strategy, then `regenerate_phrase` of every plan section where the track plays, seed ctx.seed; confirmed when the plan engine equals the strategy and only that track's notes changed. Tracks with a section override engine, locked tracks, unregistered strategies, metre, key, harmonic rhythm, metric targets and missing roles are listed in `dropped` with the reason. Candidates are scored by the core-target score of the dry run (tempo), or the share of engine targets met after the change, stable by tempo first then profile role order; at most `candidates` (1..8).
- Q: Which phrases count as an artist or work reference? → A: case-insensitive "in the style of", "style of", "sounds like", "sound like", "imitate", "imitation of", "cover of", "copy of", "like the song", "like the band"; a style hint containing one is refused with `orch.genre.artist_reference` naming the phrase.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Explicit style targets of a genre profile (Priority: P1)

The producer asks the genre specialist how the piece relates to a genre profile from the catalog (generic stylistic
conventions such as "house" or "bossa nova", never an artist, a work or a recording). The specialist lists the
profile's **explicit style targets** and, for each, the expected value, the measured value and a status: met, missed,
excepted or unknown:

- tempo range;
- metre;
- key mode;
- harmonic rhythm (bars per chord);
- each role the profile expects (drums, bass, chords, ...);
- the profile's strategy for each track of a matching role;
- the documented advisory metric ranges of the matching metric style (groove, texture, voice-leading conventions),
  localized to the bars that deviate most.

Missed targets become findings linked to bars and tracks; advisory targets (metric conventions, strategy choices) are
informational.

**Why this priority**: The acceptance names "explicit style targets".

**Independent Test**: a fixture at 100 BPM in C major with lead, bass and drums, reviewed against the house profile,
shows tempo missed (118..128), metre met, key mode missed (minor expected), the chords and pad roles missed, and every
target with its expected and measured value.

**Acceptance Scenarios**:

1. **Given** a profile id that is not in the catalog, **Then** the review reports `orch.genre.unknown_profile`.
2. **Given** a metric target whose value is unknown, **Then** it is reported as unknown, never as met or missed.

---

### User Story 2 - Select a profile (Priority: P1)

Without a named profile, the specialist uses the `genre` intent constraint when it names a catalog profile, and
otherwise selects the best-matching profile by the share of core targets met (tempo, metre, key mode, harmonic rhythm,
roles). It reports how the profile was selected and the best five matches with their scores.

**Why this priority**: The scope is "select and adapt genre profiles".

**Independent Test**: a piece made from a catalog profile's compose request ranks that profile at the top score; a
`genre` intent constraint naming another catalog profile is used instead of the best match; one naming something
outside the catalog yields an informational finding and falls back to the best match.

---

### User Story 3 - Transparent exceptions (Priority: P1)

The producer may waive a target, giving a reason. A hard intent constraint on tempo, metre or key that conflicts with
the profile becomes an exception automatically, citing the constraint. Every exception names its target, reason, owner
and origin; excepted targets are reported as "excepted" with the reason and an informational finding; an exception
naming an unknown target is reported as unused; an exception without a reason is refused. Nothing is waived silently.

**Why this priority**: The acceptance names "transparent exceptions".

**Independent Test**: a hard tempo constraint of 100 BPM with the house profile makes tempo "excepted" with a reason
naming the constraint; a request exception on `engine:BASS` without a reason is refused.

---

### User Story 4 - Adapt to the profile (Priority: P2)

The producer asks for adaptation candidates for a profile:

- **tempo**: a plan revision moving every tempo outside the range to its nearest bound;
- **engines**: for each track of a profile role whose strategy differs from the profile's, a transaction switching the
  track to the profile's strategy and regenerating it in every section it plays.

Excepted targets are never adapted and are listed with their reason. Metre, key and missing roles are not adapted
(they belong to the lead composer and the orchestrator) and are listed as out of scope. Every candidate is dry-run on a
private copy, keeps every note outside its region unchanged and every locked note, and is ranked by the core-target
score after the change.

**Independent Test**: the tempo candidate leaves every note unchanged and every tempo inside the range; an engine
candidate changes only its track and its plan strategy equals the profile's; locked tracks are not adapted.

### User Story 5 - No artist imitation (Priority: P1)

A style hint that refers to an artist or a work ("in the style of ...", "sounds like ...", "imitate ...", "cover of
...") is refused (`orch.genre.artist_reference`); profiles are catalog conventions only; provider commentary that
references an artist or song falls back to offline.

### User Story 6 - Locks, proposals and commentary (Priority: P2)

Candidates become MG-202 proposals authored by `genre_specialist`; nothing changes before user approval; locked tracks
are skipped with a reason and locked notes survive. Optional provider commentary follows the MG-203 policy.

### Edge Cases

- A score without chords: harmonic rhythm unknown.
- A piece with several tempi: tempo is met only when every tempo lies in the range; the tempo candidate moves each one.
- A track with a section override engine is not switched (dropped with the reason).
- No candidate remains (all excepted, locked or already matching): `orch.genre.infeasible` with every reason.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The review MUST list every explicit style target of the profile with expected value, measured value, status (met, missed, excepted, unknown), source, and linked bars and tracks where localizable.
- **FR-002**: Profile selection MUST follow request, then catalog `genre` intent constraint, then best match, and report the selection and the five best matches.
- **FR-003**: Exceptions MUST carry target, reason, owner and origin; hard tempo, metre and key constraints that conflict with the profile MUST become intent exceptions; unknown-target exceptions MUST be reported as unused; reasonless exceptions MUST be refused.
- **FR-004**: Adaptation MUST use only the profile's registered strategies (via MGL transactions) and plan revisions for tempo, never adapt excepted targets, and list out-of-scope targets.
- **FR-005**: Every candidate MUST be dry-run with the MG-202 lock invariant and leave notes outside its region unchanged.
- **FR-006**: Artist or work references in style hints MUST be refused; no profile or output names an artist or work.
- **FR-007**: Candidates MUST be deterministic per seed, at most 8, and become MG-202 proposals authored by `genre_specialist`.
- **FR-008**: Provider use MUST follow the MG-203 policy.

### Key Entities

- **Genre target**: id, expected, actual, status, source, advisory flag, bars, tracks, exception reason.
- **Genre exception**: target, reason, owner, origin.
- **Genre match**: profile, family, score, met, missed, unknown counts.
- **Genre review**: profile, family, metric style, selection, ranking, targets, exceptions, findings, summary, provenance.
- **Genre request / candidate**: profile, targets, exceptions, style hint, candidates; each candidate has an id, target, track, strategy, before/after, seed, transaction or plan, honoured exceptions, score and rationale.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the test fixture, every target of the house profile is listed with its expected and measured value, and its status matches an independent recount.
- **SC-002**: 100% of excepted targets in the tests carry a reason, owner and origin, and none of them is adapted.
- **SC-003**: 100% of adaptation candidates leave every note outside their region unchanged and every locked note intact.
- **SC-004**: Every tested artist or work reference is refused; existing Debug, Release and core-only suites keep passing.

## Assumptions

- Profiles are the MG-250 catalog (generic conventions; no artist, work or recording; no authenticity claim). Metric
  conventions are the MG-261/264/265 advisory, uncalibrated style ranges. Sources: S018 (culture-dependent tonal
  expectations), S020 (style-dependent groove responses), as mapped for MG-215 in the register.
- Metre, key and new tracks are out of scope for adaptation (lead composer, orchestrator).
- Non-goals: genre classification of audio, calibration of targets, any claim that a piece "is" a genre.
