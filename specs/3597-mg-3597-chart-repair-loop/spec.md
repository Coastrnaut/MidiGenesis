# Feature Specification: the chart repair loop, completed (design v2 F2)

**Feature Branch**: `feat/mg-3597-f2-loop`
**Created**: 2026-12-15
**Status**: Draft
**Ledger**: MG-3597 (`specs/3597-mg-3597-chart-repair-loop`).
**Input**: PM design v2 F2 row (STEER.md on steer/codex: "The same patch path for repairs and revisions. A whole rewrite
is a separate take the person asks for. Stops after 2 attempts total, no progress, a cancel or an uncertain dispatch.
Keeps the last valid candidate and never ranks by error count alone."; budgets enforced from day one). Research proposal
F2 (research/paper c18a8bcfd, `mgchart-ai-tools-proposal.md`: located repair, at most 2 turns, best version kept,
diagnostics recorded per turn, uncertain requests never resent). Lead brief 2026-12-15: decide what F3 already covers and
build only the rest; captured replies only; F1 codes; fix the F3 reader's pass-range note (L).

## Context

### What F3 (MG-3596) already delivered

F3 built the loop's core on the chart_patch path (`specs/3596-mg-3596-chart-patch`, FR-010 and FR-011 there):

- a located request: only the F1 errors (code, line, message), the blocks they sit in and the lane table;
- at most 2 attempts in total; stop on no progress, cancel, an uncertain or a failed dispatch;
- never a resend, never another transport, never a silent fallback;
- every attempt staged through chart_patch, so new errors, out-of-scope effects and no-ops are refused;
- progress judged by error keys (a swapped error is not progress), never by count alone;
- only the last valid candidate kept; the person applies it, and Apply rechecks (MG-3596 FR-009);
- a per-run record (`mg.chart.repair/1`) returned to the caller, and `studio chart repair --replies FILE` over captured
  replies.

That is most of the F2 row. **What is missing**, and what this feature adds:

1. **Durable records.** The run record exists only in the returned object. A crash between a send and its reply leaves
   no trace, so nothing stops a later run from sending again for the same song.
2. **One budget per run.** Only the reply size is limited, per attempt. Nothing limits what one run sends in total, and
   the record does not tell reserved from used.
3. **Revisions on the same path.** The loop runs only when F1 finds errors. A person's revision ("make the bridge
   sparser") has no route through the patch path, so it would be a whole rewrite.
4. **Surfaces** for the three items above in `studio chart repair`.
5. **F3 reader note L.** A note belongs to a pass by its trace, but its start may lie anywhere in the scope ticks, so a
   pass-0 patch could move a pass-0 note into another pass's bars and still count as in scope.

Out of scope: the AI verb panel (its verbs check replies through their own route, MG-3589), an MCP repair tool (MCP
never sends to a model), real provider transports (the loop takes an injected transport; tests use captured replies),
and the composer role swap.

## Clarifications

### Session 2026-12-15 (lead defaults, recorded under the standing rule)

- Q: Where do the durable records live? → A: As workspace events on the song (append-only, the same store as the kept
  candidates), one per send, one per outcome and one per run end. They carry hashes, sizes, codes and ids only; prompt
  and reply text are never stored (transcripts stay opt-in, Round 3 rules).
- Q: When is a send "open"? → A: When a send event of the branch has no outcome event of the same run and attempt, or
  its outcome is `uncertain` or `cancelled` (a cancel after the send): in both it is not known whether the request was
  received, and research's F2 says uncertain requests are never resent (`mgchart-ai-tools-proposal.md`, F2 row). A new
  run on that branch refuses (`chart.repair.open_send`) and names the run and attempt. Only the person closes it, with
  an explicit close that records the outcome `uncertain_closed` for that attempt and the run end; nothing is sent. The
  command line acts as the person (the studio's `Actor::cli` convention), and the close records who closed it.
- Q: What does the budget count? → A: Bytes of request text sent and bytes of reply text received, summed over the
  run's attempts. Before each send the loop reserves the request's bytes and the per-attempt reply limit; if either
  sum would pass its maximum, nothing is sent and the run ends with the outcome `budget`. The record keeps reserved and
  actual bytes apart. Defaults: 400000 request bytes (the MG-3588 route limit) and 2 x 64 KiB reply bytes. Token and
  cost budgets belong to the provider transports (MG-485) and are not counted here.
- Q: What is a revision? → A: The person's instruction (1..4000 characters) and 1..4 named blocks (`PAT name` or
  `SECTION "name"`). Attempt 1 sends the instruction, the named blocks' text and the lane table, and no errors. The
  reply must be one or more of the named blocks (each once), nothing else. It is staged through chart_patch against
  the head with all fields permitted, the scope being the lanes and ticks the named blocks build. If the stage is
  refused only for new F1 errors, attempt 2 is a located repair of those errors on the revised text (the F3 rules);
  any other refusal ends the run (`refused`). A staged revision ends the run (`revised`).
- Q: How is a whole rewrite told apart? → A: A reply that holds `END OF SONG`, a `SONG` line, or any block the request
  did not name is refused as `chart.repair.rewrite` for that attempt; the record says a whole rewrite is a separate
  take the person asks for.
- Q: Which lane's looseness widens a pass (L)? → A: The note's own lane (track name matched to the dialect's lane
  table), plus half a step (60 ticks) for `late=`. A trace-matched note belongs to the pass only when its start lies in
  [pass begin - allowance, pass end + allowance), on the base side and on the result side.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A repair run leaves a durable trail and never sends twice (Priority: P1)

A person runs a repair. Every send and every outcome is on the song's record before and after it happens, so after a
crash the studio knows a request may have gone out and does not send again on its own.

**Why this priority**: The no-resend rule depends on it; without it a crash undoes the guarantee.

**Independent Test**: Run a repair with captured replies and read the song's events: one send and one outcome per
attempt and one end, in order, with hashes and no text. Simulate a crash by recording a send with no outcome, start a
new run and see it refused; close it and see the next run start.

**Acceptance Scenarios**:

1. **Given** a chart song with F1 errors, **When** a repair run makes two attempts, **Then** the song's events hold, in
   order, send 1, outcome 1, send 2, outcome 2, end, each naming the run id, and none holds the request or reply text.
2. **Given** a send event with no outcome on the branch, **When** a new repair or revision starts, **Then** it is
   refused `chart.repair.open_send` naming that run and attempt, and nothing is sent.
3. **Given** that open send, **When** the person closes it, **Then** an outcome `uncertain_closed` and an end are
   recorded, nothing is sent, and the next run starts normally.

---

### User Story 2 - One budget per run (Priority: P1)

A person sets how much one run may send and receive. The loop checks the budget before every send and stops cleanly
when the next send would pass it.

**Why this priority**: Design v2 enforces budgets from day one.

**Independent Test**: With a request budget smaller than the second request, attempt 1 runs and attempt 2 is not sent;
the outcome is `budget`, and the record shows reserved and actual bytes.

**Acceptance Scenarios**:

1. **Given** a request budget below the first request's size, **When** the run starts, **Then** nothing is sent, the
   outcome is `budget`, and the end event says so.
2. **Given** a budget that fits one attempt only, **When** attempt 1 makes progress but errors remain, **Then** attempt
   2 is not sent, the outcome is `budget`, and attempt 1's candidate stays kept.
3. **Given** any run, **Then** its record has the reserved and the actual request and reply bytes per attempt and in
   total, and the actual totals never pass the maximums.

---

### User Story 3 - Revise named blocks on the same path (Priority: P2)

A person asks for a change to one or a few named blocks. The AI answers with those blocks only; the answer is staged
like any patch, and new errors get one located repair turn.

**Why this priority**: The F2 row puts repairs and revisions on one path; research found whole rewrites bring new faults.

**Independent Test**: With captured replies: a revision whose reply stages (outcome `revised`); one whose reply adds an
F1 error and whose second reply fixes it (outcome `revised` after 2 attempts); one whose reply is a whole song
(`chart.repair.rewrite`, nothing kept).

**Acceptance Scenarios**:

1. **Given** a clean chart song, **When** the person revises `PAT lead` and the reply is a valid `PAT lead`, **Then**
   one candidate is kept and the outcome is `revised`.
2. **Given** the same request, **When** reply 1 adds an out-of-range note and reply 2 fixes it, **Then** attempt 2's
   request holds only that error and its block, and the outcome is `revised` with one kept candidate.
3. **Given** the same request, **When** the reply holds the whole song or a block that was not named, **Then** the
   attempt is refused `chart.repair.rewrite`, no candidate is kept, and the run ends.

---

### Edge Cases

- An instruction that is empty or over 4000 characters, no named block, more than 4 blocks, or a named block missing
  from the source: refused `chart.repair.request` before any send.
- A revision on a song whose kept source has F1 errors: allowed; new errors are judged against the base's error keys.
- A revision reply that stages nothing different (no-op): refused as chart_patch's no-op, run ends `refused`.
- A close for a run that has no open send: refused `chart.repair.not_open`, nothing recorded.
- A cancel or an uncertain dispatch in a revision: the F3 stop rules apply (`cancelled`, `uncertain`).
- A loose-lane downbeat of pass 1 humanised before the pass's first tick: still pass 1's note (L).
- A pass-0 patch that moves a pass-0 note's start into pass 1's bars: refused `chart.patch.out_of_scope` (L).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The F3 loop (MG-3596 FR-010, FR-011) MUST stay as delivered; this feature only adds to it.
- **FR-002**: Before each send the loop MUST record a send event (run id, attempt, kind repair or revision, base
  revision, request SHA-256 and bytes, reserved bytes); after it, an outcome event (status, reply SHA-256 and bytes
  when a reply arrived, progress, codes sent, candidate id or none); at the end, an end event (outcome, totals). The
  send event MUST be durable before the transport is called. No event may hold request or reply text.
- **FR-003**: A run MUST refuse to start (`chart.repair.open_send`, nothing sent) while the branch has an open send (a
  send event without its outcome, or with an `uncertain` or `cancelled` outcome; Clarifications). Only an explicit close by the person MAY end it, recording `uncertain_closed` and an end; a
  close never sends. A close of a run with no open send is refused `chart.repair.not_open`.
- **FR-004**: A run MUST take a request byte maximum (default 400000) and a reply byte maximum (default 2 x the
  per-attempt reply limit). Before each send it MUST reserve the request's bytes and the per-attempt reply limit; when
  either running total would pass its maximum it MUST send nothing and end with the outcome `budget`.
- **FR-005**: The record MUST keep reserved and actual request and reply bytes apart, per attempt and in total.
- **FR-006**: A revision MUST take an instruction (1..4000 characters) and 1..4 distinct named blocks present in the
  kept source; otherwise it is refused `chart.repair.request` before any send.
- **FR-007**: Revision attempt 1 MUST send the instruction, the named blocks' text and the lane table, and no errors.
  Its reply MUST hold only named blocks, each at most once; a reply with `END OF SONG`, a `SONG` line or another block
  is refused `chart.repair.rewrite` and ends the run.
- **FR-008**: A revision reply MUST be staged through chart_patch against the head with all fields permitted and the
  whole song as its scope (all lanes, all ticks; plan decision 4): the text change is limited by the splice itself to the
  named blocks, while their build may move the seeded humanising of later lanes (MG-3596 research item 7). New errors and
  no-ops are refused by the chart_patch checks. A staged revision ends the run `revised` with one kept candidate. A
  narrower scope is not built in this slice.
- **FR-009**: When the revision stage is refused only for new F1 errors, attempt 2 MUST be a located repair of the
  revised text's errors under the F3 rules (on a base without errors these are exactly the new ones; the instruction is
  not sent again); any other refusal ends the run `refused`. 2 attempts in total.
- **FR-010**: A trace-matched note MUST belong to a pass only when its start lies in the pass's bar ticks widened by its
  own lane's looseness plus 60 ticks, on the base and the result side (F3 note L).
- **FR-011**: `studio chart repair` MUST offer `--revise TEXT` with `--block REF` (repeatable), `--max-request-bytes N`,
  `--max-reply-bytes N` and `--close-uncertain RUN`, over captured replies only, returning the same `mg.chart.repair/1`
  object as the core. `--close-uncertain` acts as the person (`Actor::cli`). MCP MUST get no repair tool.
- **FR-012**: The core MUST stay Qt-free with no file, network or provider access; F1's codes and MG-3596's refusal
  codes MUST be reused, never redefined.

### Key Entities

- **Repair run**: id, kind (repair or revision), branch, base revision, attempts, budget, outcome (`repaired`,
  `revised`, `attempts_used`, `no_progress`, `cancelled`, `uncertain`, `failed`, `budget`, `refused`,
  `nothing_to_repair`, `uncertain_closed`).
- **Run events**: `chart.repair.sent`, `chart.repair.outcome`, `chart.repair.ended` on the song's branch.
- **Budget**: request and reply maximums; reserved and actual bytes per attempt and in total.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every test run, the song's events hold exactly one send and one outcome per attempt and one end per
  run, and 0 events hold request or reply text.
- **SC-002**: 0 sends happen while a send of the branch has no outcome.
- **SC-003**: In every run the actual request and reply bytes are at or below their maximums, and a run stopped by the
  budget sends 0 further requests.
- **SC-004**: The three revision cases of User Story 3 give `revised`, `revised` after 2 attempts, and
  `chart.repair.rewrite` with 0 kept candidates.
- **SC-005**: The two pass cases of the edge list give staged and `chart.patch.out_of_scope`.

## Reader notes left as they are

- Second reader, 2026-12-15: items L4 and L6 are left as they are by the lead's decision; they are not changed in this
  slice.

## Assumptions

- The loop's transport stays injected; tests use captured replies and never a provider.
- Workspace events allow payloads up to 16 KiB; the records fit well under that.
- A revision runs on the branch head with a kept source, as a repair does.
