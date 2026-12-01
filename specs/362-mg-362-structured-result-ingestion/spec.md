# Feature Specification: MG-362 Structured result ingestion

**Feature Branch**: `362-mg-362-structured-result-ingestion`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-362 Structured result ingestion: Validate model response schema, semantics, note ranges, footprints and lock invariant; validate every tool call and tool result in the same way. Acceptance: Invalid output quarantined or summarized; no execution or silent score mutation; tool-produced musical changes land only as staged proposals through compare-and-commit." This entry is amended by the owner amendment of 2026-12-01 in autocreator.md section 6 (MCP tool use by in-app providers).

**Dependency**: MG-361 (role context and per-role tool sets, including the strict tool bridge that records `song.propose` calls as staged proposals). It reuses features on main: MG-489 (response isolation), MG-173 (structured output validation), MG-174 (strict client tool loop), MG-206 (coordinator footprints), MG-202 (independent lock invariant), MG-320 (revision envelope) and MG-329 (shared candidate storage on draft branches).

## Clarifications

### Session 2026-11-30

Resolved autonomously with documented, reversible defaults (round 3 agent rules); none is an owner approval.

- Q: Is a patch with some valid and some invalid operations partly accepted? → A: No. Ingestion is all-or-nothing: any schema, range, scope, footprint or lock issue quarantines the whole result, so a candidate is always exactly what the model proposed.
- Q: What happens to a staged proposal that `song.propose` already stored on a draft branch but that fails ingestion? → A: It stays where it is (candidates are never deleted, MG-329) but is reported as quarantined, is never offered for approval and is named in the outcome event; main is never touched.
- Q: If one tool call or tool result in a run is invalid, are the run's other proposals still offered? → A: No. Any quarantined call, result or proposal quarantines the whole run; every proposal of that run is withheld from approval (a tainted conversation taints all its output).
- Q: What may a modification change? → A: Pitch, start, duration and velocity of an existing note on its own track; moving a note to another track is a removal plus an addition.
- Q: Is the model's summary text shown or stored? → A: For accepted and summarized outcomes the summary is kept as bounded (2000 bytes), cleaned, untrusted display text; it is never written to the outcome event, and quarantined outcomes keep no model text at all.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A role's musical answer is checked before anyone sees it (Priority: P1)

A role task (for example "bass for the chorus, bars 9..16") asks Claude or a local Qwen model for a structured musical result: a short summary, optional findings that point to bars, and an exact note patch (notes to add, remove or modify, with stable ids). Before the result is shown, stored as a candidate or offered for approval, MidiGenesis checks it in layers: safe text and bounds (no oversized, badly encoded or injection-carrying output), the published result schema, and musical meaning. Musical meaning covers: every note in MIDI range (pitch 0..127, velocity 1..127, positive duration), every referenced track and note id exists in the task's base version, every change lies inside the task's scope (its tracks and bars), and no locked track, note, chord or section changes. The checked result becomes a candidate score computed from the base version. The accepted song is not touched.

**Why this priority**: This is the acceptance core: musically invalid or unsafe output must never reach the score.

**Independent Test**: Feed a fixed set of model replies (valid, schema-invalid, out-of-range pitch, unknown track, out-of-scope bar, locked note change, injection text) for one task on a known song. Only the valid reply yields a candidate. The candidate equals the base score plus exactly the patch, and the accepted song is byte-identical before and after.

**Acceptance Scenarios**:

1. **Given** a valid reply that adds two bass notes in bars 9..16, **When** it is ingested, **Then** the outcome is "accepted" with a candidate score that contains the two new notes with fresh stable ids, a footprint of exactly the touched track and bars, and a stable result hash.
2. **Given** a reply that modifies a locked note, **When** it is ingested, **Then** the outcome is "quarantined" with a lock issue that names the note id, and no candidate exists.
3. **Given** a reply with pitch 130, **When** it is ingested, **Then** it is quarantined with a range issue whose path names the offending entry.
4. **Given** a reply that touches bar 20 for a task scoped to bars 9..16, **When** it is ingested, **Then** it is quarantined with a footprint issue.

---

### User Story 2 - Tool calls and tool results are held to the same standard (Priority: P1)

When a role uses its curated tools (MG-361), every tool call the model made and every tool result returned to it is checked the same way as a final answer: the tool was offered in that request, the call's input is a bounded, clean object that matches the offered schema, and the result text is bounded and clean. Every musical change a tool produced (a `song.propose` staged proposal) is loaded from storage, verified against its hash, and checked like a model patch: on a draft branch (never main), prepared against the task's base version, inside the task's scope, in range, and lock-preserving. Valid tool-produced changes remain staged proposals; they reach the accepted song only when the person approves them through the existing compare-and-commit path.

**Why this priority**: Owner amendment 2026-12-01: tool calls share the task's isolation, grant and lock checks, and tool-produced changes are staged proposals only.

**Independent Test**: Run a scripted mock tool loop (mock providers are labelled mock and never count as real models) in which the model calls an offered read tool, an unoffered tool, and `song.propose` twice (one valid, one changing a locked note). Ingestion reports the unoffered call and the lock-breaking proposal as quarantined, keeps the valid proposal as staged, and the main branch head is unchanged.

**Acceptance Scenarios**:

1. **Given** a tool call whose name was not offered, **When** the run is ingested, **Then** the call is quarantined (code for an unexpected tool) and the run is not accepted.
2. **Given** a staged proposal whose stored candidate hash does not match, **When** it is ingested, **Then** it is quarantined (hash issue) and never offered for approval.
3. **Given** a valid staged proposal, **When** it is ingested, **Then** it is reported as staged with its draft branch, candidate revision, hash and base token; approving it still requires the person and the unchanged base token.

---

### User Story 3 - Invalid output is quarantined or summarized, never executed (Priority: P2)

When output is invalid, the person sees a safe summary: the outcome, the number of issues and each issue's code and location (for example "range /notes/add/3/pitch"), never the raw model text. A result with no musical change (for example findings only) is "summarized": its findings are kept as bounded, cleaned data linked to bars. Nothing a model returns is ever executed as code or as a command, and no ingestion outcome changes the accepted song. Each ingestion outcome can be recorded on the task as a durable event holding only codes, counts, hashes and ids.

**Why this priority**: The person needs to know what happened and that nothing was applied; storage of candidates themselves is MG-363.

**Independent Test**: Ingest an invalid reply and record it on a task. The event contains the outcome, issue codes and paths, and no fragment of the reply text; the branch heads are unchanged.

**Acceptance Scenarios**:

1. **Given** a findings-only reply, **When** ingested, **Then** the outcome is "summarized" with findings whose bars lie in the task scope and whose text is bounded and cleaned.
2. **Given** a quarantined reply, **When** the outcome is recorded, **Then** the stored event holds no model text and no branch head moved.

### Edge Cases

- A reply wrapped in a code fence or with text around the JSON: parsed as by MG-173 for non-constrained providers; constrained replies must be exactly one JSON value.
- An empty patch with no findings: summarized with zero findings (nothing to stage).
- The same note id both removed and modified, or modified twice: quarantined (conflicting patch).
- A modification that moves a note out of scope or onto a locked track: quarantined.
- Too many operations (more than the bound): quarantined as oversized.
- A tool result that echoes injection text from model input: quarantined.
- A staged proposal prepared against a different base than the task's base: quarantined as stale.
- A staged proposal on the main branch: quarantined (agents never write main).
- A truncated, refused or failed provider response: quarantined with the provider failure code; nothing to repair here (repair turns stay with MG-173).
- The main branch head moved while the tool run was in progress (the MG-361 bridge reports it): the run is quarantined (`ingest.main_changed`).
- An addition names a track whose name is shared by two tracks of the base score: quarantined (ambiguous track).
- Whole-song scope: bars are bounded by the song length plus a fixed margin, not unbounded.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST publish a versioned role result format (`mg.role.result/1`) with a summary, optional bar-linked findings, and an exact note patch (add, remove, modify by stable id), with bounds on every list and string.
- **FR-002**: Ingestion MUST first apply the MG-489 isolation checks (size, encoding, injection markers, unexpected tools, tool input bounds) to the whole response, then the MG-173 schema check, then the musical checks; a failure at any layer stops later layers.
- **FR-003**: Musical checks MUST verify pitch 0..127, velocity 1..127, duration at least 1 tick, start at least 0; referenced tracks and note ids exist in the base version; no id appears in more than one remove/modify entry.
- **FR-004**: Every change MUST lie inside the task's scope (scope tracks when listed; scope bars for a section region; song length plus a fixed margin for whole-song scope); the footprint MUST be computed by the existing coordinator footprint of base versus candidate.
- **FR-005**: The candidate MUST pass the independent lock invariant against the base version (no locked track, note, chord or section changed).
- **FR-006**: Accepted results MUST produce a candidate score (base plus exactly the patch, fresh stable ids for added notes), its footprint and a deterministic result hash over the canonical patch; the accepted song MUST NOT change.
- **FR-007**: Every tool call recorded in a tool-loop run MUST be checked: offered name, object input within bounds, input valid against the offered schema, no injection marker; every tool result MUST be checked for bounds, encoding and injection markers.
- **FR-008**: Every staged proposal from a run MUST be loaded from the workspace and verified by hash, MUST be on a draft branch (not main), MUST name the task's base token, and MUST pass FR-003..FR-005 against the base version.
- **FR-009**: Outcomes MUST be one of accepted, summarized or quarantined; quarantined outcomes carry issues with code, path and a fixed message only (never model text) and no candidate.
- **FR-010**: Findings MUST be bounded, cleaned of control and bidirectional characters, and point to bars within the task scope; an out-of-scope finding is an issue and quarantines the result (FR-014).
- **FR-011**: Ingestion MUST NOT execute anything from the response, MUST NOT write to any branch, and MUST NOT approve; tool-produced changes stay staged proposals that only the person can approve through compare-and-commit.
- **FR-012**: The system MUST be able to record an ingestion outcome on a task as one append-only event with outcome, counts, issue codes/paths, result hash, footprint description and staged proposal ids, holding no model text.
- **FR-013**: Ingestion MUST be deterministic: the same response, base and scope give the same outcome, issues, candidate and hash.
- **FR-014**: Ingestion MUST be all-or-nothing per result and per tool run: any issue quarantines the whole result or run, and every staged proposal of a quarantined run is withheld from approval (it stays on its draft branch).
- **FR-015**: A modification MAY change only pitch, start, duration and velocity of an existing note; the summary is kept only for accepted or summarized outcomes, bounded to 2000 bytes and cleaned.

### Key Entities

- **Role result**: the model's structured answer (summary, findings, note patch).
- **Note patch**: additions (track, pitch, start, duration, velocity), removals (note id) and modifications (note id plus changed fields).
- **Ingestion scope**: the task's role, base version, scope tracks and bars, and the tools offered.
- **Ingestion issue**: code, path, fixed message.
- **Ingestion outcome**: accepted / summarized / quarantined, issues, findings, candidate score, footprint, result hash, checked tool calls and staged proposals.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a fixture set of at least 20 invalid replies and tool runs covering every issue class, 100% are quarantined or summarized and 0 produce a candidate.
- **SC-002**: In every ingestion test the accepted song's content hash and every branch head are unchanged (0 silent mutations).
- **SC-003**: 100% of tool-produced changes in the tests are reported as staged proposals on draft branches; 0 reach main without a person's approval.
- **SC-004**: 0 recorded outcome events contain any fragment of the fixture reply text.
- **SC-005**: Re-ingesting the same input yields identical outcomes and hashes in 100% of runs.

## Assumptions

- Ticks in the patch use the base score's resolution; bars are 1-based as in task regions.
- Whole-song scope allows changes up to 16 bars beyond the current song length (a reversible default).
- Repair turns stay with MG-173 `requestStructured`; ingestion validates a final response and does not resend.
- Candidate persistence (exact patch blob, evaluation, base revision) is MG-363; this feature produces the in-memory candidate and the optional outcome event only.
- Mock providers are used in tests and are labelled as mocks; no real provider is contacted.
