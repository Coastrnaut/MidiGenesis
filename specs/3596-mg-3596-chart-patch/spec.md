# Feature Specification: chart_patch and the two-round repair loop (design v2 F3 with F2)

**Feature Branch**: `feat/mg-3596-f3-patch`
**Created**: 2026-12-14
**Status**: Draft
**Ledger**: MG-3596. The lead binds the id at record time.
**Input**: PM design v2 (STEER.md on steer/codex, 2026-12-14 16:50 EST: F3 and F2 rows), Codex 2e904db23 (F3 before F2),
owner decisions on design v2 (17:21 EST: F1-F8 approved). Lead brief 2026-12-14: F3 with the 2-round repair loop; the
composer role swap is not in this slice; no live or paid calls.

## Context

A chart song is a song whose version keeps its MG Chart source text (MG-3573). Today the only chart edits are setting
`up`/`vel` of one placement and copying one placement's pattern (MG-3573). These cannot change one loop pass, and the
MG-3573 check compares problem counts, so it misses one error swapped for another. Research found that repairs written
as whole rewrites bring new faults (STEER.md R:4310-4312), so repairs and revisions should send changed blocks only.

This feature adds:
- **chart_patch**: a proposal that replaces exactly one `PAT` or `SECTION` block of the kept source. It is checked
  against what it says it changes and kept as a candidate for the person. Nothing reaches the song until the person
  applies it.
- **The repair loop**: when the F1 check (MG-3593) finds errors, the AI gets those errors and the blocks they sit in,
  answers with one replacement block, and the answer goes through the same patch path. At most 2 attempts.

## Clarifications

### Session 2026-12-14 (lead defaults, recorded under the standing rule)

- Q: What is a block? → A: A `PAT` or `SECTION` header line and the lines after it, up to the line before the next header
  word of the dialect (`SONG`, `TEMPO`, `METRE`, `SWING` in funk, `SEED`, `KEY`, `PART`, `SOUND`, `LAYER`, `PAT`,
  `SECTION`) or `END OF SONG`, outside a section's own `TEMPO`/`METRE`/`SWING` lines exactly as the reader treats them.
  Blank and comment-only lines at the end of that run are not part of the block. The block is named by its kind and
  name (`PAT riff`, `SECTION "verse"`); a name that appears twice is refused as ambiguous.
- Q: How are "new errors" told apart from old ones without note identity? → A: Each F1 error gets a location key: its
  code plus its line for lines outside the block (lines after the block shift by the block's change in line count), or
  its code plus "in block" for lines inside the block, or its code plus "song" for song-level findings. An error whose
  key (with multiplicity) is not among the base's error keys is new. So a fixed error swapped for a different one is
  refused. When a repair candidate replaced two blocks, the rule holds per block: lines inside block k get the key code
  plus "in block k", and lines outside both blocks shift by the line-count changes of the blocks above them.
- Q: Which ticks are "in scope" for a note or control that starts inside and ends outside? → A: The start tick decides.
  A note is in scope when its start lies in the scope ticks, whatever its length; a control is in scope by its tick.
- Q: How does the repair loop's second attempt relate to the first? → A: The loop keeps a working text: the head's kept
  source with the first attempt's block in it. The second reply's block is spliced into that working text. The repair
  candidate is the working text's build, staged against the head. So a repair candidate may differ from the head in up
  to two blocks, one per attempt; a `chart.patch` request is always one block. The repair staging runs FR-003 and
  FR-005 to FR-008 with the scope of all lanes over the whole song and all fields permitted. FR-002's block checks run
  per attempt against the working text.
- Q: How are the permitted fields checked without F8 note traces? → A: On the notes inside the scope, the base and the
  result are compared as multisets after removing the permitted fields. Inserting or deleting notes needs the `notes`
  field. Controls in scope need the `controls` field. F8's traces may later improve the report only; they are not needed.
- Q: Who may apply? → A: Only a person, through the existing kept-candidate Apply (MG-3590). An agent, MCP or the repair
  loop only stages.
- Q: What counts as progress in the repair loop? → A: An attempt makes progress when its patch passes every staging check
  (so it adds no error) and fixes at least one of the errors it was sent. Error counts alone never rank attempts.
- Q: Which reply format does the repair accept? → A: The reply's text with any surrounding code fence removed must read as
  exactly one block of the same kind and name as one of the blocks sent. Anything else is refused as the attempt's result
  and counts as an attempt.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Stage a one-block change and see exactly what it does (Priority: P1)

An AI (through MCP or the studio) or a person proposes a new text for one block of the song's chart, says which lanes,
which ticks and which kinds of change it means, and gets back either a staged candidate with its preview (the block
before and after, the F1 result and the changed events) or a refusal with a stable code. The song is unchanged either
way.

**Why this priority**: every later feature (F2 repairs, section writing, revisions) goes through this path.

**Independent Test**: import a fixture chart, stage a patch that changes the velocity of one pattern's notes, and
check the candidate's result and preview; then stage patches that break each rule and check each refusal.

**Acceptance Scenarios**:

1. **Given** a chart song at revision R and a patch of `PAT riff` bound to R, the kept source SHA-256 and the old block's
   SHA-256, with lanes {the riff's lane}, ticks [0, end of song) and fields {velocity}, **When** the new block changes
   only velocities, **Then** a candidate is kept whose result is the build of the patched text, and the preview names the
   block, the old and new block text, F1's result and the number of changed notes.
2. **Given** the same patch but the head has moved past R, **When** staged, **Then** it is refused with
   `chart.patch.stale_base` and nothing is kept.
3. **Given** a patch whose old-block SHA-256 is not the block's current bytes, **When** staged, **Then**
   `chart.patch.block_changed`.
4. **Given** a new block that adds an F1 error, or fixes one error and adds a different one, **When** staged, **Then**
   `chart.patch.new_errors` with the new findings listed.
5. **Given** a new block that changes notes on a lane or at ticks outside the declared scope, or changes tempo, metre,
   sections or the lane table, **When** staged, **Then** `chart.patch.out_of_scope` with the first such difference named.
6. **Given** a new block whose change touches a field not permitted (pitch changed while only velocity is permitted),
   **When** staged, **Then** `chart.patch.field_not_permitted`.
7. **Given** a new block identical to the old one, or one that builds the same score, **When** staged, **Then**
   `chart.patch.no_op`.
8. **Given** a change that touches a locked lane, locked note or locked region, **When** staged, **Then**
   `chart.patch.locked`.

---

### User Story 2 - Change one pass of a loop (Priority: P1)

A pattern placed with a loop plays many passes. The proposer names the placement (`s<section>.l<statement>.p<position>`)
and the pass (iteration, from 0) and the scope becomes that pass's ticks only.

**Why this priority**: design v2 names this as the gap of MG-3573 (it cannot isolate one loop iteration).

**Independent Test**: stage a SECTION patch that changes one pass's notes; a change that also alters another pass is
refused.

**Acceptance Scenarios**:

1. **Given** placement P of a looped pattern and iteration 2, **When** the patch changes notes only inside pass 2,
   **Then** it is staged and the scope reported is pass 2's half-open tick range; a note belongs to pass 2 by its MG-3595 trace (placement and repeat), not by its
   humanised tick (plan decision 6).
2. **Given** the same occurrence and iteration, **When** the patch also changes pass 3, **Then** `chart.patch.out_of_scope`.
3. **Given** an occurrence that does not exist or an iteration past the last pass, **When** staged, **Then**
   `chart.patch.scope`.

---

### User Story 3 - The person applies, and Apply checks again (Priority: P1)

The person sees the staged patch among the kept candidates and applies it. Apply checks again that the head is still the
base, that no lock now covers the change, and that rebuilding the stored patch on the head's kept source still gives
exactly the stored result. Then the song gets one new version whose kept source is the patched text.

**Independent Test**: stage, then apply as a person: one new version, its kept source is the patched text, its SHA-256 is
the text's. Stage, lock the lane, apply: refused, song unchanged. An agent applying is refused.

**Acceptance Scenarios**:

1. **Given** a staged patch and an unchanged head, **When** a person applies it, **Then** one version is committed, the
   kept source is the patched text and the note protection rule of MG-3573 accepts it as the person's approval.
2. **Given** a lock added after staging that covers the change, **When** applied, **Then** `chart.patch.locked` and the
   song is unchanged.
3. **Given** a head that moved after staging, **When** applied, **Then** refused as stale (`candidate.stale` or
   `chart.patch.stale_base`) and the song is unchanged.
4. **Given** an agent or the system as the caller, **When** applying, **Then** `candidate.person_only`.

---

### User Story 4 - Repair a chart in at most two attempts (Priority: P2)

A chart song has F1 errors. The repair loop sends the AI the errors (code, line, message) and the blocks they sit in,
takes the reply as one replacement block and stages it through the patch path. If errors remain and the attempt made
progress, a second attempt is sent with the remaining errors. It stops after 2 attempts in total, after an attempt with
no progress, on cancel, or on an uncertain dispatch (never resent). The last valid candidate is kept for the person, and
every attempt is recorded with its request, its reply's SHA-256, its outcome and its F1 result.

**Why this priority**: it depends on Stories 1-3; it uses no live calls in this slice (captured replies only).

**Independent Test**: captured replies drive the loop through a fixed transport: a fix in one attempt; a partial fix then a
full fix; a reply that adds an error (refused, counts as an attempt, no progress, stop); an uncertain dispatch (stop, no
resend); a cancel.

**Acceptance Scenarios**:

1. **Given** a chart with one error in `PAT a`, **When** the reply fixes it, **Then** one attempt, one candidate kept,
   outcome `repaired`.
2. **Given** errors in two blocks and a first reply that fixes one, **When** the second reply fixes the other, **Then**
   two attempts, the candidate kept is the second (built on the first), outcome `repaired`.
3. **Given** a reply that adds a new error, **When** staged, **Then** the attempt is recorded `refused`
   (`chart.patch.new_errors`), the loop stops with `no_progress`, and the last valid candidate (none, or the earlier
   one) is kept.
4. **Given** errors left after 2 attempts that both made progress, **When** the loop ends, **Then** outcome
   `attempts_used` and the second attempt's candidate is kept.
5. **Given** an uncertain dispatch (the transport cannot say whether the request was received), **When** it happens,
   **Then** the loop stops with `uncertain`, nothing is resent and the attempt is recorded.
6. **Given** a cancel before or during an attempt, **When** it happens, **Then** the loop stops with `cancelled`.
7. **Given** a chart with no errors, **When** a repair is asked, **Then** `chart.repair.nothing_to_repair` and no request.
8. **Given** a definite dispatch failure (the transport knows the request was not delivered), **When** it happens,
   **Then** the loop stops with `failed`, nothing is resent, no other transport is tried and the attempt is recorded.

---

### Edge Cases

- A block name that occurs twice in the text (`chart.patch.block_ambiguous`); a block that does not exist
  (`chart.patch.block_missing`).
- A new block that is two blocks, another kind or another name, or includes `END OF SONG` (`chart.patch.block_shape`).
- A song that is not a chart version (MG-3573's `chart.project.no_source`); a kept source whose SHA-256 does not match
  (`chart.patch.source_mismatch`).
- A head whose score is not the build of its kept source: the song holds edits the text does not carry
  (`chart.patch.source_stale`). F8's refresh (MG-3595) is the way back. A patch never rebuilds over such edits.
- A malformed request: a missing field, an unknown block kind or field, no lanes, no fields, or a placement without an
  iteration (`chart.patch.request`).
- A patch whose result does not build (the build's own `chart.expand.*` code, refused as a new error).
- A ticks range that is empty or reversed (`chart.patch.scope`); a lane id that the score does not have
  (`chart.patch.scope`).
- Line endings: the patched text keeps the source's line ending style; a new block's own line endings are converted to it.
- Repair: a reply over the size limit (64 KiB by default) or empty (`chart.repair.reply`, counts as an attempt); a reply
  whose block is one that was not sent (`chart.repair.reply`).
- A patched result that does not build: its build error is an F1 error the base did not have, so it is refused as
  `chart.patch.new_errors`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A patch MUST name: the branch, the base revision, the kept source SHA-256, the block (kind and name), the
  old block's SHA-256, the new block text, and the scope: lane ids (MG-3580 stable lane ids), a half-open tick range
  `[begin, end)`, an optional placement id with an iteration, and the permitted fields (any of `pitch`, `start`,
  `length`, `velocity`, `articulation`, `notes` for inserting or deleting notes, `controls`).
- **FR-002**: Staging MUST refuse, with the codes of the user stories and edge cases and with nothing kept, when the head
  is not the base revision, the kept source or the block does not match its SHA-256, the block is missing or ambiguous,
  or the new block is not one block of the same kind and name.
- **FR-003**: Staging MUST check the patched text with F1 (MG-3593 `checkChart`, same options as the base) and refuse
  with `chart.patch.new_errors` when any error location key (Clarifications) of the result is not among the base's.
- **FR-004**: Staging MUST build both texts as MG-3573 does and compare the whole scores: tempo map, metre map,
  sections, key, key changes, chords, lane table (order, ids, names, roles, channels, programs) and, per lane, notes and
  controls. Every difference MUST lie on a scope lane with its start tick inside the scope ticks (or the placement pass's
  ticks when given); any other difference is
  `chart.patch.out_of_scope`, naming the first one.
- **FR-005**: Inside the scope, removing the permitted fields MUST leave the base and result note multisets equal, and
  controls equal unless `controls` is permitted; otherwise `chart.patch.field_not_permitted`.
- **FR-006**: A new block equal to the old block, or a result score equal to the base score, MUST be `chart.patch.no_op`.
- **FR-007**: Staging MUST refuse `chart.patch.locked` when any changed note or control lies on a locked lane, is a
  locked note, or falls in a locked region of the base.
- **FR-008**: A staged patch MUST be kept as one MG-3590 kept candidate whose result is the patched build with the
  patched text as its kept source. The candidate source is `ai_verb` when an AI proposes it (MCP `chart.patch`, the
  repair loop) and `tool` for `studio chart patch`. Its saved parameters MUST hold only: the base revision, the source
  SHA-256, and per replaced block its kind, name, old SHA-256 and new SHA-256, plus the scope and fields. They hold no
  prompt, no reply text and no credential; the new block text is found in the result's kept source. The preview MUST
  show the block before and after, F1's result, the scope and the counts of changed notes and controls.
- **FR-009**: Apply MUST be the person's action only and MUST recheck, before the commit: the head is the base, the head's
  kept source and every replaced block still have the recorded old SHA-256, no lock of the head covers the change
  (FR-007 on the head), and splicing each recorded new block (taken from the result's kept source by its kind and name,
  with the recorded new SHA-256) into the head's kept source and building it gives exactly the stored result. This holds
  for one-block patches and two-block repair candidates alike. Any failure refuses and leaves the song unchanged.
- **FR-010**: The repair loop MUST start only when F1 finds errors. Per attempt it MUST send, through an injected
  transport: the errors (code, line, message), the full text of each block they sit in, and the song's lane table (per
  lane: id, name, channel). It MUST accept a reply only as one block of the kind and name of a block it sent; an empty
  reply or one over the size limit (64 KiB by default, the caller's limit when given) is refused as `chart.repair.reply`.
  Staging follows the Clarifications (working text, up to two blocks).
- **FR-011**: The loop MUST stop after 2 attempts in total; after an attempt without progress (Clarifications); on
  cancel (outcome `cancelled`); on an uncertain dispatch, where it is not known whether the request was received
  (`uncertain`); or on a definite dispatch failure, known not delivered (`failed`). It MUST never resend a request, never
  switch to another transport or provider, and never fall back silently. It MUST keep only the last valid candidate: a
  later valid attempt builds on the earlier one, replaces it, and the earlier one is discarded. It MUST never choose
  between attempts by error count alone. It MUST record every attempt: request SHA-256, reply SHA-256, status, outcome,
  codes and F1 counts.
- **FR-012**: The core MUST be Qt-free with no file, network or provider access of its own. `studio chart patch` (a patch
  file) and `studio chart repair` (captured replies from files, offline) and the MCP tool `chart.patch` (propose only,
  opaque project id) MUST return the same result object (`mg.chart.patch/1`, `mg.chart.repair/1`) for the same input.
  No surface applies.
- **FR-013**: F1's codes, severities and blocking answer and MG-3573's metadata keys and refusal codes MUST be reused,
  never redefined.

### Key Entities

- **Chart patch** (`mg.chart.patch/1` request): FR-001's fields.
- **Patch result**: verdict (`staged` or `refused`), refusals with codes, the candidate id, the preview, the scope used,
  F1 results of base and result, and the counts of changed notes and controls.
- **Repair record** (`mg.chart.repair/1`): the attempts (FR-011), the outcome (`repaired`, `attempts_used`,
  `no_progress`, `cancelled`, `uncertain`, `failed`, `nothing_to_repair`) and the kept candidate id.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On both fixture charts (industrial 035, funk 002), a planted set of patches gives every refusal code of
  FR-002..FR-007 at least once, and every allowed patch is staged; the song is unchanged after every staging (0 writes).
- **SC-002**: For each staged patch, applying it as a person gives one version whose score equals the stored result and
  whose kept source is the patched text (0 mismatches); every Apply after a lock or head change is refused (0 commits).
- **SC-003**: A swapped error (one fixed, one different one added) is refused in 100% of the planted cases.
- **SC-004**: The repair loop's captured-reply cases (Story 4, 8 scenarios) end with the stated outcome, with at most 2
  requests each and 0 resends.
- **SC-005**: The studio command and MCP tool give byte-identical results to the core for the same patch.

## Assumptions

- Lane ids, locks and the kept-candidate store are those of MG-3580, MG-3583 and MG-3590.
- The repair transport in this slice is a captured-reply transport; the live studio wiring of the repair loop to Claude
  Code or the API is a later slice.
- MCP `chart.patch` is added to the MCP registry only. Adding chart tools to role tables (the composer role swap) is not in
  this slice.
- F8 (MG-3595) note traces are not needed; when F8 lands, F3's report may name traces (a later change).
