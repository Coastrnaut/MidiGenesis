# Feature Specification: Semantic merge check

**Feature Branch**: `feat/mg-745-876-theory-followons`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-745 (R6-030), preamble S1. Semantic merge check."

**Ledger**: MG-745 (Round 6 research id R6-030, theme T11 edit-contract measurement; informs paper reasons C04-R4 and
C07-R1 without moving any claim reason). Kind: build. Cost: offline, 0 USD. Predecessors: MG-655 (R6-029 lock grain in
merges), MG-736 (R6-177 key module), MG-742 (R6-216 located voice-leading checkers).

## Why

Today a branch merge reports only spatial conflicts (the same note, chord or section changed on both sides, locked
material). Two branches can each be fine and still clash musically when merged: a merged part crosses into another
part's register, moves in parallel fifths or octaves with it, or no longer fits the chords. Merges should report such
musical clashes before anything is stored, and a person or a script must say explicitly that the clash is accepted.

**Who**: people and agents using the MidiGenesis studio CLI (`studio branch merge`) and the workspace service, and
experiment runners (E06 states the approval setting in its manifest).

## Terms

- **Merged candidate**: the version a staged merge would store (the target plus every non-conflicting incoming change
  in scope, after any conflict resolution).
- **Semantic finding**: a musical clash present in the merged candidate and absent from the target version as it is,
  of one of four kinds: `register_collision` (two parts cross: the lower part sounds above the higher part),
  `parallel_fifths`, `parallel_octaves` (consecutive perfect fifths or octaves/unisons in similar motion), and
  `chord_fit_drop` (a part's share of duration on chord tones falls by more than 0.10).
- **Semantic approval** (`acceptSemantic`): the explicit, scriptable statement that a merge with semantic findings may
  be stored; on the studio CLI the flag `--accept-semantic` of `studio branch merge`.
- **Held merge**: a merge with semantic findings and no approval; it stores nothing and reports the findings.

## Clarifications

### Session 2026-12-06

- Q: Blocking? → A: Advisory, but a flagged merge needs the explicit `acceptSemantic` / `--accept-semantic` approval;
  experiments state the flag in their manifest (documented default: not set, merge held and counted).
- Q: Parallel-fifth logic? → A: Calls R6-216's located checkers (which reuse metric_voice.cpp); no new voice-leading
  code here.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Musical clashes of a merge are reported (Priority: P1)

A person or agent stages a merge from an alternative branch and sees, besides spatial conflicts, every semantic finding
the merge would create, located by kind, tick, bar and the two parts involved.

**Why this priority**: without detection nothing can be held or approved.

**Independent Test**: `core.r6_semantic_merge` plants each clash kind in merge fixtures and checks the findings.

**Acceptance Scenarios**:

1. **Given** a target whose bass stays below the lead and an incoming branch that moves the bass above the lead for one
   bar, **When** the merge is staged, **Then** the report lists a `register_collision` finding at that bar naming both
   parts.
2. **Given** an incoming branch whose new harmony part moves in parallel fifths with the target's melody, **When** the
   merge is staged, **Then** a `parallel_fifths` finding is reported at the second chord's tick (and `parallel_octaves`
   for an octave plant).
3. **Given** an incoming branch that replaces the chords under an unchanged lead so its chord-tone share falls from
   1.0 to 0.25, **When** the merge is staged, **Then** a `chord_fit_drop` finding names the lead with both shares.
4. **Given** a clean incoming branch (new notes that create none of the four clashes), **When** the merge is staged,
   **Then** the semantic list is empty.
5. **Given** a target that already contains parallel fifths and an incoming change elsewhere, **When** the merge is
   staged, **Then** the existing fifths are not reported (only clashes the merge creates are).

---

### User Story 2 - A flagged merge is held unless approved (Priority: P1)

A flagged merge stores nothing without approval; with the explicit approval it is stored and the approval is recorded
in the stored version.

**Why this priority**: the check is advisory, so the approval path must exist, be scriptable and leave a record.

**Independent Test**: `core.r6_semantic_merge_scripted_approval` drives the hold and the approval through the workspace
service with a scripted approver (no person, no prompt).

**Acceptance Scenarios**:

1. **Given** a staged merge with semantic findings, **When** it is committed without approval, **Then** it is refused
   with `ws.merge.semantic`, the target head and its version count are unchanged, and the refusal lists the findings.
2. **Given** the same merge, **When** a scripted approver commits it with `acceptSemantic`, **Then** a new version is
   stored and its revision record says the semantic findings were accepted (count and finding keys).
3. **Given** a clean merge, **When** it is committed without approval, **Then** it is stored as before and its record
   carries no acceptance note.
4. **Given** `studio branch merge --branch main --from alt --base-revision <head> --json` on a flagged merge, **When**
   it runs without `--accept-semantic`, **Then** it exits 7 with `ws.merge.semantic` and the findings in `result`, and
   with `--accept-semantic` it exits 0 and reports `accept_semantic: true`.

### Edge Cases

- A merge with spatial conflicts and semantic findings: the conflicts refuse it first (`ws.merge.conflicts`); the
  semantic findings are still reported.
- Drum and percussion parts take no part in collisions, parallels or chord fit.
- A target without a chord map: no `chord_fit_drop` (nothing to fit), other kinds still checked.
- `--dry-run` with findings and no approval: reports the hold exactly as a real run would (exit 7,
  `ws.merge.semantic`, findings in `result`) and stores nothing, as a dry run does for conflicts.
- Approval given for a clean merge: stored normally, no acceptance note.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every staged merge report MUST carry a `semantic` list of the semantic findings the merged candidate has
  and the target version does not have (matched by kind, tick and the two parts by stable track id).
- **FR-002**: Register collisions and parallel fifths and octaves MUST come from the MG-742 located voice-leading
  checker's metric reading (rules `metric.voice.crossing`, `metric.voice.parallel_fifths`,
  `metric.voice.parallel_octaves_unisons`), not from new voice-leading code.
- **FR-003**: A `chord_fit_drop` MUST be reported for a part (a pitched, non-percussion track with notes, matched by
  name) present in both versions whose chord-tone duration share (the existing per-track melody-chord fit: duration on
  chord tones of the chord sounding / total duration) is lower in the merged candidate than in the target by more than
  0.10 (strictly). A song without a chord map gives no chord-fit finding.
- **FR-004**: Each finding MUST give kind, rule, tick, bar (1-based), beat, the stable ids and names of the parts, and
  evidence (pitches or both chord-fit shares); its key is `semantic:<kind>:<tick>:<ids>`; findings are sorted by tick,
  kind, key.
- **FR-005**: Committing a merge with semantic findings without `acceptSemantic` MUST be refused with
  `ws.merge.semantic` and store nothing.
- **FR-006**: With `acceptSemantic`, the merge MUST be stored and its revision record MUST state the acceptance
  (`accept_semantic=<n>` and the finding keys in the record's scope, within its 2000-byte limit).
- **FR-007**: `studio branch merge` MUST accept the flag `--accept-semantic`; its report MUST include `semantic` and
  `accept_semantic`; `ws.merge.semantic` maps to exit 7 (refused); no new exit code. Other merge entry points use the
  same action without the flag and so hold flagged merges.
- **FR-008**: No step MUST wait for a person: approval is a parameter, never a prompt.
- **FR-009**: The check MUST stay in the Qt-free core, be deterministic and offline (0 USD, no connection).
- **FR-010**: Output holds musical data only: no credentials, user home paths or provider payloads.

### Key Entities

- **SemanticFinding**: kind, rule, tick, bar, beat, track ids, track names, evidence, key.
- **Merge commit options**: `acceptSemantic` (default false).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 planted clash kinds are flagged with the right kind and parts; 0 findings on the clean merge and
  on the pre-existing-fifths case.
- **SC-002**: A flagged merge without approval leaves the target head and version count unchanged (0 versions stored).
- **SC-003**: A scripted approver stores the merge in one call and the stored record carries the acceptance note.
- **SC-004**: The two named tests pass: `core.r6_semantic_merge`, `core.r6_semantic_merge_scripted_approval`.

## Assumptions

- The 0.10 chord-fit drop threshold is a documented, reversible default (uncalibrated, descriptive).
- Findings are compared against the target version only (clashes already in the target are not the merge's).
- The MCP tool `song.merge` and `midigenesis_ws merge` get no approval parameter in this feature; they hold flagged
  merges (a later feature may add the parameter).
