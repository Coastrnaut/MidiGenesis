# Feature Specification: Scoped paid route as kit operations (MG-3842, remainder of MG-1109)

**Feature Branch**: `feat/g-flows-splits` (slot 6)

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "The remainder of MG-1109 (specs/1109-mg-1109-scoped-paid-request-builder): its open
tasks T001-T002 kit part, T010-T021 and T023: the scoped paid route as kit operations of the evidence kit. Requests
stored once per brief before any dispatch, the recorded lock-free copy, S apply through the studio plan path with the
refusal code copied verbatim and at most one repair, the W and S-nolock operations, the record fields, refusals before
send and the planted record and safety tests. Operation ids follow MG-1042's simple-id rule. Mock and dry run only;
nothing is ever sent. AC-1: the kit operations build scoped requests that the pre-send check accepts; planted
out-of-scope operations are refused with nothing sent."

The words used here: a **brief** is one song request of an experiment; the **base** is the song the brief starts from;
**L** is the brief's lock table (the tracks the person locked); **L0** is the empty lock table of the lock-free copy.
The three **arms** are **S** (scoped request, locks kept), **S-nolock** (the same request bytes, applied over the
lock-free copy, an ablation) and **W** (the whole-song request without the scope member, applied over the lock-free
copy). The **pre-send check** is `checkScopedBeforeSend` of MG-1109 T025 (already on this branch). The **transport spy**
is the kit's mock transport, which counts every request it would have sent.

## Clarifications

### Session 2026-12-21

- Q: Where does the pre-send check run, when the request is stored or when it is dispatched? → A: At dispatch, on the
  bytes read back from the store, right before the transport; storing alone never counts as accepted.
- Q: Which registered template digest does each arm check against? → A: The run's pins (`mg.kit.pins/1`) carry the
  registered T_S and T_W digests; S and S-nolock check T_S, W checks T_W; a run without the pin is refused
  `template_mismatch` before send, and tests use the committed `.sha256` files of the goldens as the pins.
- Q: What is built if the whole remainder does not fit about 3 hours? → A: Stories 1 and 4 (stored requests, the
  pre-send check at dispatch, pre-send refusals, records) stand alone; stories 2 and 3 (apply through the plan path,
  the lock-free copy) are then proposed as a split with their tasks left open and named.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Requests stored once, before any dispatch (Priority: P1)

A researcher plans a scoped run of two dev briefs with the three arms. Before the first arm is dispatched, the kit
builds the S and W requests of each brief from its locked base once and stores them in the run folder; S-nolock reuses
S's stored bytes. Each stored request passes the pre-send check.

**Why this priority**: the paired comparison is only fair if all arms of a brief send requests built once from the same
base; everything else depends on these stored bytes.

**Independent Test**: a dry run of the dev definition writes the store record and the request files for both briefs,
sends nothing (spy count 0), and every stored request passes the pre-send check against the registered template digest.

**Acceptance Scenarios**:

1. **Given** the dev definition and two dev briefs, **When** the kit runs it in dry-run mode, **Then** each brief has
   one stored S and one stored W request, written before the first dispatch line, and the spy count is 0.
2. **Given** a stored run, **When** the S-nolock arm runs, **Then** its first request is byte-equal to S's stored request
   and its record names the S attempt as its pair.
3. **Given** a stored request with one byte changed after storing, **When** its arm is dispatched, **Then** it is refused
   `request_differs` and the spy count does not move.

---

### User Story 2 - S applies with the locks; refusals copied verbatim (Priority: P1)

The S arm applies the (mock) reply through the studio's plan path over the base with the locks L. A reply that changes
locked material is refused with the plan path's own code, `ws.service.locked`; one repair turn is allowed, and a second
failure ends the cell with no output.

**Why this priority**: the lock refusal is the measurement of the S arm; a translated or invented code would corrupt it.

**Independent Test**: mock mode with a lock-changing reply records `refused` with `refusal_code` `ws.service.locked`,
one repair, then no output.

**Acceptance Scenarios**:

1. **Given** a mock reply that changes a locked note, **When** S applies it, **Then** the record holds status `refused`,
   `refusal_code` `ws.service.locked` and `repairs` 1, and no song file is written.
2. **Given** a mock reply that changes only unlocked material, **When** S applies it, **Then** the song file is written
   and the base is unchanged.

---

### User Story 3 - The lock-free copy for S-nolock and W, never promoted (Priority: P1)

S-nolock and W apply over a recorded lock-free copy of the base (L0), tagged as an ablation; the copy is never offered
as a candidate, promoted or merged, and the base and person-facing branches are unchanged.

**Why this priority**: the ablation must measure the locks' effect without ever leaking an unlocked edit into the
person's song.

**Independent Test**: mock mode applies a locked-note change under S-nolock without refusal; the lock distance against
the manifest's L equals the MG-1102 oracle's value; the copy step is recorded and the base is unchanged.

**Acceptance Scenarios**:

1. **Given** the same lock-changing mock reply, **When** S-nolock applies it, **Then** it is not refused and the
   recorded lock distance equals the oracle's.
2. **Given** a finished run, **When** its records are read, **Then** the copy step is listed as `kit.scoped.copy_unlocked`
   with tag `ablation`, and no candidate or promotion names it.

---

### User Story 4 - Records and refusals before send (Priority: P2)

Each attempt record carries the MG-1044 fields of the route. Before anything could be sent, a model or effort that
differs from the run's pins, or a request over the size limit, is refused with its code and nothing is sent. Planted
records with one wrong field each fail the record check with that field's code; the pass record passes.

**Why this priority**: the records are what the paired analysis reads; refusals before send keep spending impossible.

**Independent Test**: the planted record set gives one pass and one failure per field code; the three pre-send refusals
each leave the spy count at 0.

**Acceptance Scenarios**:

1. **Given** arm params naming a model not in the pins, **When** the arm is prepared, **Then** it fails `model_mismatch`
   and the spy count is 0; likewise `effort_mismatch` and `request_too_large` (default limit 400000 bytes).
2. **Given** the planted records, **When** the record check reads each, **Then** the pass record passes and each planted
   record fails with its own code.

---

### Edge Cases

- A brief without a stored base plan: refused `base_plan_missing` before send, no request stored.
- A scope outside the song or naming an unknown track: refused `scope_invalid` before send.
- A second attempt of the same brief: reads the stored request and never rebuilds or rewrites it.
- A planted instruction change in a stored request, or a template pin that differs from the registered digest: refused
  by the pre-send check (`request_differs`, `template_mismatch`) with nothing sent.
- A refused S cell is never replaced by an S-nolock, W, bench or other output.
- Operation ids with capital letters (the reverted `scoped_S`, `scoped_W`): refused by the kit's simple-id rule; the
  ids are `scoped_s`, `scoped_s_nolock` and `scoped_w`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The kit MUST offer the operations `scoped_s`, `scoped_s_nolock` and `scoped_w`, version 1, whose ids meet
  MG-1042's simple-id rule (MG-1109 FR-010, T017).
- **FR-002**: Before the first attempt of a run is dispatched, in every mode, the kit MUST build the S and W requests of
  each scoped brief from its locked base once and store them with a store record (`mg.kit.scoped_store/1`) in the run
  folder; later attempts read the stored record and never rebuild it (MG-1109 FR-006, T010).
- **FR-003**: S-nolock MUST dispatch S's stored bytes unchanged; S-nolock and W records MUST name their S pair
  (`paired_attempt_id`); a stored request whose bytes no longer hash to its recorded hash MUST be refused
  `request_differs` before send (MG-1109 FR-006, T011).
- **FR-004**: Every stored request MUST pass the pre-send check at dispatch, on the bytes read back from the store,
  against the registered template digest of its arm (T_S for S and S-nolock, T_W for W, from the run's pins; a missing
  pin is `template_mismatch`); a request the check refuses is recorded with the check's code and nothing is sent (AC-1).
- **FR-005**: S MUST apply the reply through the studio plan path with lock table L and copy the plan path's refusal code
  verbatim into `refusal_code`; at most one repair turn, using the bench compile-error text and, after a lock refusal,
  the T_S lock line; a second failure ends the cell with no output (MG-1109 FR-007, FR-009, T014, T015).
- **FR-006**: S-nolock and W MUST apply over a recorded lock-free copy (step `kit.scoped.copy_unlocked`, lock table L0,
  tag `ablation`) in the attempt's own work folder that is never promoted, merged or listed as a candidate; scoring of
  the lock distance uses the manifest's L (MG-1109 FR-008, T012, T013).
- **FR-007**: Each attempt record MUST carry `route`, `lock_table_sha256`, `request_template_sha256`, `context_sha256`
  (K0), `regen_scope_sha256` (X for S and S-nolock, G for W), `first_request_sha256`, `paired_attempt_id`, `reply_kind`,
  `repairs` (0 or 1) and `refusal_code` when refused (MG-1109 FR-010, T017).
- **FR-008**: Before send the kit MUST refuse `base_plan_missing`, `scope_invalid`, `model_mismatch`, `effort_mismatch`
  and `request_too_large` (arm param `max_request_bytes`, default 400000) with nothing sent (T017).
- **FR-009**: Planted records for S, W and S-nolock MUST exist: one pass record and one record per failing field, each
  failing the record check with its own code (MG-1109 SC-003, T018).
- **FR-010**: No test may run mode paid or reach `mg_real_run`; dry runs and mock runs keep the spy's `sent` count at 0
  and write `not_sent` records; planted secrets and private paths never appear in logs, records or manifests; a refused
  S cell is never replaced by another output (MG-1109 FR-012, FR-013, T019, T020).
- **FR-011**: The bench route and its goldens MUST stay unchanged (MG-1109 FR-011, T020).
- **FR-012**: The slice layout and the recorded T_S and T_W hashes MUST be written into the quickstart evidence for the
  PM's P06 hand-off (T021).

### Key Entities

- **Scoped brief**: a plan brief with a `scoped` member: prompt, description, hints, base plan, seed, scope and lock
  tracks.
- **Store record** (`mg.kit.scoped_store/1`): per brief, the S and W request paths and hashes, the base song hash, L and
  L0 hashes and the X, G and K0 hashes.
- **Attempt record**: the kit's per-attempt line, with the route fields of FR-007.
- **Lock-free copy**: the base with every lock cleared, recorded as an ablation step.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the two dev briefs, 3 of 3 arms run in dry-run and mock mode with 0 requests sent and every stored
  request accepted by the pre-send check.
- **SC-002**: 4 of 4 planted out-of-scope operations (a changed stored byte, an instruction change, a template pin
  mismatch, a lock-changing reply under S) are refused with their codes and 0 requests sent.
- **SC-003**: Every planted one-field record fails with its own code and the pass record passes.
- **SC-004**: The existing kit, bench and scoped-request tests pass unchanged.

## Assumptions

- The reverted MG-1109 kit slices (c28088b659, from the round8/mg-1109-paid-request-builder branch) are the starting
  point; they are restored, renamed to simple ids and fitted to the current kit (cache folder, transport and run code
  changed since).
- MG-1042..1044, MG-1078..1081 and MG-1102 are pass and on this branch; the MG-1102 oracle tool supplies the lock
  distance comparison.
- The registered template digest is the committed `.sha256` file of the T_S golden (MG-1109 T025).
- The paid path itself (mg_real_run with consent, reserve and leak scan) is not exercised by any test; only its
  refusal to run from a test is checked.
- If the whole remainder exceeds about 3 hours, the standalone part (stored requests, pre-send check, refusals before
  send, S-nolock pairing) is built and the rest is proposed as a split.
