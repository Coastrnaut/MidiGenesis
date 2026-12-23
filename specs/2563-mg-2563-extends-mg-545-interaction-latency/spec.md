# Feature Specification: MG-2563 Extends MG-545 Interaction latency

**Feature Branch**: `feat/spec-ahead-6` (spec folder `2563-mg-2563-extends-mg-545-interaction-latency`)

**Created**: 2026-12-22

**Status**: Draft (spec-ahead: specify..tasks and analyze only)

**Input**: User description: "MG-2563 Extends MG-545 Interaction latency. Rule-8 addition to the passed MG-545. Source R8-290 (CX014-0070, codex-wave-009:229/230). Residual after MG-545: AC-1 zoom responsiveness; AC-2 per-backend window latency on undock/redock and raster/accelerated hit-test parity. Drafted: separate feedback time from the durable commit in the latency report (backlog.r8_290.ac01); show latency and hit-test parity per backend in the performance report (backlog.r8_290.ac02)."

**Dependency**: MG-545 (pass): the interaction latency benchmark and its report checker. Reads MG-429 render-path selection, MG-405 auxiliary windows (undock/redock), MG-3081 zoom frame budget. No unpassed predecessor.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended reversible default, not an owner approval.

- Q: On which songs is zoom measured, and how many samples? → A: On the same MG-543 stress cases and with the same per-run click count as click select, alternating zoom in and zoom out so the view stays in range.
- Q: Which points does the hit-test parity probe? → A: Every note centre visible in the 1200x600 view (capped at 500) plus a fixed 20 x 10 grid of points between notes, the same list on each backend.
- Q: Does a missed 100 ms target fail the CTest smoke? → A: No. As in MG-545 and MG-3803, the checker judges the report's structure and effects, never speed; a miss is reported as "missed".
- Q: How is the editor undocked and redocked? → A: Through the studio's own commands: View > Undocked views > Editor window opens the detached editor; closing that window returns it. Each sample ends at the first painted frame of the editor in its new place.
- Q: What report version carries the new rows? → A: The interaction-latency report schema moves from v2 to v3; v1 and v2 reports keep passing under their own rules.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Zoom is measured like every other interaction (Priority: P1)

A musician zooms the piano roll (Ctrl and the mouse wheel, or Ctrl+= / Ctrl+-) on a large song. The latency report already lists click select, drag preview, commit and durable flush; it now also lists zoom, measured the same honest way: a real input event delivered to the real roll, timed until the roll has drawn the zoomed frame, with the effect checked (the zoom level really changed).

**Why this priority**: AC-1. Zoom is the most frequent navigation action and was not in the MG-545 report.

**Independent Test**: Run the latency benchmark's smoke pass: the report contains a `zoom` row per case with samples, p50, p95, max and met/missed for the 100 ms target; every sample's effect (zoom changed) is verified. With the planted fault (zoom row removed, as in MG-545), the report checker fails.

**Acceptance Scenarios**:

1. **Given** a stress case shown in the roll, **When** a zoom-in wheel event is delivered, **Then** the time until the zoomed frame is drawn is one sample and the zoom level differs from before.
2. **Given** a zoom that hits the zoom limit (no change), **Then** that sample is marked "no effect" and is not counted as a fast sample.
3. **Given** the report, **Then** the zoom row carries the same fields and the same 100 ms target as the other feedback rows.

---

### User Story 2 - Feedback time is reported apart from saving (Priority: P1)

The person feels the drawn result, not the save. The report states, for each edit, the feedback time (input to drawn result) separately from the durable commit time (until the version is stored), and judges only the feedback time against the 100 ms target; the durable time is reported with its own label and no target claim.

**Why this priority**: drafted AC (backlog.r8_290.ac01). MG-545 reports both rows, but nothing guarantees a reader cannot mistake one for the other.

**Independent Test**: The report checker refuses a report whose feedback row includes the durable store time, or whose durable row carries a met/missed verdict against 100 ms. Planted fault: the commit row's interval extended to the store's return makes the check fail.

**Acceptance Scenarios**:

1. **Given** a report, **Then** each edit has a feedback row and a durable row, each named, and only feedback rows carry the 100 ms verdict.
2. **Given** a report that merges them, **Then** the checker fails naming the row.

---

### User Story 3 - Each render backend is measured, and hits are the same on both (Priority: P2)

The roll can draw in software or, where available, accelerated. The report shows, per backend actually available on the host, the latency of undocking the editor into its own window and docking it back (time from the command to the first drawn frame in the new place), and a hit-test parity result: the same clicks land on the same notes in both backends. A backend that is not available on the host is listed as "not measured" with the reason (for example "remote session" or "software renderer"), never as a number.

**Why this priority**: AC-2. Undock and redock create new surfaces; parity guards against a backend drawing notes where clicks do not find them.

**Independent Test**: Smoke pass offscreen: the software backend row has undock and redock samples and parity "same hits on N of N probes"; the accelerated row reads "not measured: <reason>" under the offscreen platform. With the planted fault (a hit-test offset applied only on one path), parity fails.

**Acceptance Scenarios**:

1. **Given** the software backend, **When** the editor is undocked and redocked through the real commands, **Then** each move is one sample ending at the first drawn frame of the moved editor, and the effect (window state changed) is verified.
2. **Given** both backends available, **When** the same probe points are clicked on each, **Then** the hit note ids are identical on every probe.
3. **Given** a backend not available, **Then** the report lists it as not measured with the reason from the render-path decision.

### Edge Cases

- A single undock, redock or zoom sample that takes longer than 60 seconds stops that row for the case: the row keeps the samples it has, states the stop reason ("sample over 60 s") and never fills missing samples.
- Probes that fall between notes must produce "no note" on both backends; that counts as a match. A probe that hits a note on one backend and none on the other is a mismatch.
- Reports written before this feature (no zoom, backend or parity rows) still pass the checker in their own version; the new rows are required only in the new report version.
- Results describe this host only; no reference-host claim.
- The benchmark never touches the person's files (temporary workspace) and makes no network or provider call.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The latency report MUST include a zoom row per stress case (same cases and sample count as click select, alternating zoom in and out), measured from a real zoom input event to the drawn zoomed frame, with each sample's effect (zoom level changed) verified.
- **FR-002**: A zoom sample without effect (at a limit) MUST be marked and excluded from the percentile figures.
- **FR-003**: Each edit MUST be reported as a feedback row (input to drawn result) and a durable row (until the version is stored); only feedback rows MAY carry the 100 ms met/missed verdict.
- **FR-004**: The report checker MUST refuse a report that merges feedback and durable time in one row or puts a 100 ms verdict on a durable row.
- **FR-005**: For each render backend available on the host, the report MUST include undock and redock latency samples (the studio's Editor window command and closing that window, each to the first drawn frame of the moved editor), each effect-checked.
- **FR-006**: The report MUST include a hit-test parity result between backends: the same probe points (visible note centres, at most 500, plus a fixed 20 x 10 grid) produce the same hit (note id or none) on each available backend, and each backend's widget hits equal the path-independent core hit test of the same view (so a host with one backend still gets a parity result); a backend that is not available is "not measured" with its stated reason.
- **FR-007**: The report schema MUST move from v2 to v3 for the new rows; v1 and v2 reports keep passing the checker under their own rules. The checker judges structure and effects, never speed: a missed target is reported, not failed.
- **FR-008**: Input MUST be real events delivered through the toolkit's dispatch to the real widgets; no internal shortcut calls are timed.
- **FR-009**: The benchmark MUST stay offline, use a temporary workspace, change no product behaviour, and run its CTest smoke pass offscreen.

### Key Entities

- **LatencyRow**: case, interaction (click_select, drag_preview, commit, durable_flush, zoom, undock, redock, ...), kind (feedback | durable | core), backend, samples, p50, p95, max, verdict (feedback only), no-effect count.
- **BackendEntry**: backend (software | accelerated), measured or not, reason.
- **ParityResult**: probes, matches, first mismatch (probe point, hit on each backend).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of report cases have a zoom row with verified effects.
- **SC-002**: 0 durable rows carry a 100 ms verdict; every edit has both rows.
- **SC-003**: Every backend is either measured (undock and redock samples present) or listed as not measured with a reason; 0 backends silently missing.
- **SC-004**: Hit-test parity matches on 100% of probes when two backends are available.
- **SC-005**: Each planted fault (zoom row missing; merged feedback and durable; one-path hit offset) makes the smoke check fail.

## Assumptions

- The 100 ms feedback target is MG-545's design target, unchanged; results describe this host only.
- Under the offscreen platform the accelerated path is normally unavailable, so the CTest smoke covers the software path and the "not measured" route; the accelerated rows are filled on a desktop run of the evidence tool.
- No metric registry rows are added (decision 325); this is a performance report, not a musical metric.
- Tests `backlog.r8_290.ac01` and `backlog.r8_290.ac02` are the ledger's acceptance tests.

## Notes

- Estimate about 3 h. If it runs over, split: MG-2563a zoom and feedback/durable separation (US1, US2) and MG-2563b backends and parity (US3).
