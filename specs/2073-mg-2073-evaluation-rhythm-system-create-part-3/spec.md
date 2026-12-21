# Feature Specification: MG-2073 Drums follow the parts that exist; fills at section edges

**Feature**: `2073-mg-2073-evaluation-rhythm-system-create-part-3` · **Created**: 2026-12-12 · **Updated**: 2026-12-21
**Status**: Implemented; test runs wait for a build
**Input**: ledger AC-5 "When drums are generated after bass and chords exist, the kick follows the bass onsets and the cross-track rhythm sync check passes" and AC-6 "Drum fills are placed in the last bar before a section change and fit the rhythm of the other tracks there" of MG-2073; lead 2026-12-12 21:19 EST ("drums follow the existing bass, opt-in").

## Background

What existed before the update of 2026-12-21: the opt-in `--drums-follow-bass`, which moves the kicks onto the bass onsets,
and fills that the drum engines already place in the last bar of a section. Missing: the drums did not read the chords, a
drum-less bar got kicks, the sync check was replaced by another figure, and nothing fitted the fill to the other parts.
Songs stored with `--drums-follow-bass` keep their notes, so the missing parts come with a second switch.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The kick follows the bass (Priority: P1)

As a musician I want the kick drum to follow the bass line that is already there, so kick and bass lock together.

**Acceptance Scenarios**:

1. **Given** `midigenesis generate --drums-follow-bass` (or `drumsFollowBass` in a stored request), **When** the song is built, **Then** in every bar where the bass has onsets on the eighth-note grid every kick is on such an onset or on the downbeat, every such onset has a kick, and one `note:` line names each changed section.
2. **Given** the same song, **Then** the kick-bass alignment (`groove.kick_bass_alignment` raw) is at least 0.6 and higher than without the switch.
3. **Given** `--drums-follow-parts` (or `drumsFollowParts` in a stored request), **Then** scenario 1 holds in every bar that has drums, a bar without drums stays without them, and in a bar without such bass onsets every chord that starts on the eighth-note grid has a kick.
4. **Given** the kicks and the bass of that song, **Then** the cross-track sync check (`rhythm.cross_track_beat_sync`) gives at least 0.3, the start of its documented range, and no less than without the switch; kicks written without reading the bass fail it.
5. **Given** no switch, **Then** the song is exactly the existing route.

### User Story 2 - Fills sit at section edges and fit (Priority: P2)

As a musician I want drum fills only in the last bar before a section change, in the rhythm of what the other parts play there.

**Acceptance Scenarios**:

1. **Given** a song, **Then** every tom of the drum track lies in the last bar of a section, and every section with drums that is followed by another section has its fill there; a fill in the middle of a section is reported by the check.
2. **Given** `--drums-follow-parts`, **Then** in every such fill each onset of another part on the sixteenth-note grid has a fill hit with it, no hit off the eighth notes stands alone, and one `note:` line per fill says how many part onsets were met before and now.

### Edge Cases

- A bar without bass onsets on the eighth grid keeps its kicks (`--drums-follow-bass`), or keeps them and gains those on the chord changes (`--drums-follow-parts`).
- Off-grid bass onsets (sixteenths, pushes) get no kick.
- Locked notes are never removed or changed; hats and cymbals are never touched.
- No bass track: `--drums-follow-bass` changes nothing; `--drums-follow-parts` uses the chords.
- No part plays under a fill: the fill stays as it is.
- The last section of a song has no section change after it: its closing fill is not fitted.
- Either switch together with `--kick-bass` (the bass follows the kick) is refused.

## Requirements *(mandatory)*

- **FR-001**: `ComposeRequest::drumsFollowBass` (default false); the CLI switch `--drums-follow-bass` on `generate`; stored in packages and projects only when on.
- **FR-002**: The kick rule of User Story 1, applied per section after every track is built and before groove and humanization.
- **FR-003**: A new kick takes the median velocity of that bar's kicks (100 if none) and duration 60 (shortened at the bar end).
- **FR-004**: The report lists one note per section whose kicks changed, with the count; `generate` prints it.
- **FR-005**: Fill placement (AC-6) is the existing closing fill of each drum section; the test pins it.
- **FR-006**: `ComposeRequest::drumsFollowParts` (default false) with the CLI switch `--drums-follow-parts`, stored only when on, refused with `--kick-bass` (exit 5). It includes FR-002 to FR-004, leaves drum-less bars silent and puts kicks on chord changes where the bass rests (velocity 100).
- **FR-007**: With it, the toms and snares from the first tom of a closing bar on are fitted: a hit off the eighth-note grid without another part's onset is removed; each onset of a part that is not drums or percussion on the sixteenth-note grid gets a hit (the drum and loudness of the fill hit before it); hits together with a part are 8 louder (at most 127).
- **FR-008**: A song stored with `drumsFollowBass` MUST replay its old notes.

## Success Criteria *(mandatory)*

- **SC-001**: `backlog.cap_0477c.ac01_drums_conditioned_on_bass_chords` and `backlog.cap_0477c.ac02_drum_fill_at_section_edges` pass, including their planted failures.
- **SC-003**: The thresholds above (0.6 and 0.3) were chosen before any run. If the first run misses one, the measured values and the cause are reported first; a threshold is never lowered to fit the result (lead, 2026-12-21).
- **SC-002**: Without the switches every existing fixture and golden is unchanged.

## Assumptions

- Scope is `generate` and stored requests. Tool and window routes are a separate step, together with the question of the defaults (see Clarifications).
- The range of the sync check is a guard on shared beats. It says nothing about how good the groove sounds.

## Clarifications

### Session 2026-12-12

- Q: "Cross-track rhythm sync check passes" means which check? → A: superseded on 2026-12-21; the alignment figure of scenario 2 stays as a second check.
- Q: Which routes get it now? → A: `generate` and stored requests; MCP and the window are a later step with the defaults question (as for MG-1544).

### Session 2026-12-21

Autonomous run: documented, reversible defaults of the feature agent, not owner approvals.

- Q: Which check is the cross-track rhythm sync check? → A: `rhythm.cross_track_beat_sync`, the metric of that name, measured on the kicks and the bass, at least 0.3.
- Q: Change `--drums-follow-bass` or add a switch? → A: Add `--drums-follow-parts`; stored songs keep their notes.
- Q: What do the drums take from the chords? → A: The kick marks the chord changes where the bass rests. Where the bass plays, the bass decides.
- Q: When does a fill fit? → A: When each part onset on the sixteenth-note grid under it has a hit, and no hit off the eighth notes stands alone.
