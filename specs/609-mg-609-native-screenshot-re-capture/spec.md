# Feature Specification: Native screenshot re-capture

**Feature Branch**: `609-mg-609-native-screenshot-re-capture` (spec directory; work happens on the agent worktree branch)

**Created**: 2026-12-02

**Status**: Draft

**Input**: Plan entry MG-609 in docs/round4/round4-plan.md: "Native screenshots of every page, tab and dialog for docs
and the owner visual review. Acceptance: Hash manifest; coverage reasons for anything missing; owner review pending."
Lead brief 2026-12-02: extend the MG-302 screenshot inventory tool and its manifest script for Round 4 (start screen,
Connect Claude dialog, local model offer, connection status and announced fallback, Studio pages Create/Edit/Arrange/
Review with the Review sections, Panels tab with its groups and anchors, command palette, Settings window sections,
Simple and Professional level, guided tour steps, AI activity view, contextual AI actions menu, composer session with
the MG-611 tools checkbox, Roles panel cost note; light, dark and high-contrast where the tool already does themes);
cross-check coverage against the Round 3 inventory and the Round 4 IA catalogue; keep the manifest format, size budget,
path-leak checks and registry snapshot/restore; let the check verify a Round 4 manifest location and keep the MG-302
one valid. The agent must NOT run the capture (it shows windows on the owner's Remote Desktop screen); the lead runs it
later with the owner's agreement.

## Context

MG-302 (with MG-431) built a native screenshot inventory: a tool that shows the real studio windows on the desktop and
captures every window state, dock and reachable dialog, and a script that turns the raw capture into a hash manifest
with a recorded reason for every inventoried dock or dialog that one unattended run cannot reach. Round 4 added a start
screen, a one-step Claude connection, a local model offer, a connection indicator with an announced offline fallback,
four Studio pages with a Review hub, a Panels tab, a command palette, a Settings window, a guided tour, an AI activity
view, contextual AI actions and role tool sets. None of these are in the MG-302 capture. This feature extends the same
tool and script so the lead can produce one Round 4 capture whose manifest covers every Round 4 page, tab and dialog,
gives a reason for everything not captured, and leaves the owner's visual review pending.

## Clarifications

### Session 2026-12-02

Resolved autonomously with reversible documented defaults (owner rule: work autonomously; no questions held).

- Q: Where does the Round 4 manifest live and does it replace the MG-302 one? → A: A new folder
  `.autonomy/evidence/MG-609/native-<UTC stamp>/`; the MG-302 manifest is kept and still checked; the Round 4 capture
  also re-captures the MG-302 window, dock and dialog states (same run), so the MG-609 manifest is self-contained.
- Q: Is a missing MG-609 manifest a check failure? → A: No. Until the lead runs the capture, the check passes for
  MG-302 and prints "MG-609 capture pending (lead run with owner agreement)"; once an MG-609 manifest exists it must be
  fully valid.
- Q: How are connection states reached without network? → A: Injected mocks only: a scripted local detection runner
  (found: a mock loaded model; not found: no server) and a scripted model-list port that fails (connection refused,
  mock); the Connect Claude dialog is captured with an empty key and the result state after the mock failure; no
  socket, no loopback server.
- Q: Which catalogue kinds must be covered by the Round 4 coverage rows? → A: Studio 2.0 items of kind page, tab,
  panel, dock and dialog (not retired); menus, areas and actions are not screenshot subjects and are summarized as
  covered by the window captures (menus, areas) or not applicable (actions), with that reason.
- Q: Is the dry-run a CTest? → A: Yes: `ux.screenshot_inventory_plan` runs the tool (via the script's `plan-run`) with `--dry-run --round4-only` (forces the
  offscreen platform, writes `plan.json`, no PNG) and the script's `plan-check` over it; the native capture itself is
  never a CTest.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Lead plans and verifies the Round 4 capture without showing anything (Priority: P1)

Before asking the owner for a capture slot, the lead (or CI) runs the tool in a dry-run mode that never shows a window.
It walks every planned Round 4 state, records the list of planned captures (name, kind, subject, state, theme) and the
script checks that list against the Round 4 IA catalogue and the Round 3 inventory: every page, panel tab and dialog
is either planned or has a recorded reason.

**Why this priority**: The real capture puts windows on the owner's screen and can be run only on purpose; the plan
must be proven complete and reachable before that slot is used.

**Independent Test**: Run the dry-run mode on the offscreen platform and the plan check; both pass without any window
appearing and without any network connection.

**Acceptance Scenarios**:

1. **Given** a Release build, **When** the dry-run mode runs, **Then** it refuses any platform other than offscreen,
   writes a plan file with every planned capture and no image, and exits 0.
2. **Given** the plan file, **When** the plan check runs, **Then** every Round 4 surface named in the brief is planned
   and every catalogue page, tab, panel and dialog in the Studio 2.0 shell is planned or has a reason.
3. **Given** a plan with a surface removed, **When** the plan check runs, **Then** it fails naming that surface.

---

### User Story 2 - Lead runs the real capture and builds the Round 4 manifest (Priority: P1)

With the owner's agreement, the lead runs the capture command once. Real windows appear on the desktop, are captured
and closed; the per-user registry keys are snapshotted and restored when changed. The build step writes a manifest
under the MG-609 evidence folder with every capture's name, size, SHA-256, window/state, theme and DPI, copies the PNGs
that fit the size budget, and records the coverage against both catalogues.

**Why this priority**: This is the acceptance artefact (hash manifest with coverage reasons).

**Independent Test**: Build a manifest from a synthetic raw capture (generated PNGs and a capture record) into a
temporary folder and run the check on it.

**Acceptance Scenarios**:

1. **Given** a raw capture folder, **When** the build step runs with the MG-609 profile, **Then** the manifest names
   feature MG-609, labels every shot actual, keeps the MG-302 fields and adds Round 4 coverage rows.
2. **Given** a raw capture whose PNG bytes do not match the recorded hash, **When** the build runs, **Then** it stops
   with a hash mismatch.
3. **Given** captures larger than the budget, **When** the build runs, **Then** a representative set within the budget
   is committed and the rest is listed by hash only.

---

### User Story 3 - The check keeps both manifests honest (Priority: P2)

The governance check verifies the existing MG-302 manifest exactly as before and, when a Round 4 manifest exists, also
verifies it (hashes, sizes, budget, labels, path leaks, coverage rows, Round 4 surfaces and themes, owner review
pending). Before the capture is run there is no Round 4 manifest; the check reports that the capture is pending rather
than failing.

**Why this priority**: Keeps evidence trustworthy and keeps CI green before and after the lead's capture.

**Independent Test**: Run the check against synthetic MG-609 manifests: a valid one passes; each injected defect (hash
mismatch, missing reason, absolute path, owner review not pending, missing Round 4 surface, missing theme) fails.

**Acceptance Scenarios**:

1. **Given** the committed MG-302 manifest, **When** the check runs, **Then** it passes unchanged.
2. **Given** no MG-609 manifest, **When** the check runs, **Then** it passes for MG-302 and states the Round 4 capture
   is pending the lead's run.
3. **Given** an MG-609 manifest saying the owner review passed, **When** the check runs, **Then** it fails.

---

### Edge Cases

- A surface cannot be reached in a state (e.g. the local model offer needs a model; the Connect Claude result needs a
  key): mocks are used (scripted detection result, scripted model-list failure, no key); nothing real is contacted and
  the state names say mock.
- A capture is a single colour (desktop not rendered, e.g. a minimised Remote Desktop window): recorded as blank and
  never committed.
- The tool hangs on a dialog: the watchdog ends the process; the capture script's hard timeout ends it too.
- A file picker would show the person's folders: it is pointed at an empty neutral folder before capture (MG-302 rule).
- A catalogue item that is a menu, action or area: it is not a page, tab or dialog; menus and areas are covered by the
  window captures and listed with that reason; actions are not screenshot subjects.
- An unreachable catalogue item (reachable_today false): listed with that reason.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The capture tool MUST add a Round 4 pass in the Studio 2.0 shell capturing: the start screen (offer
  pending, and with the announced fallback after a mock connection failure), the Connect Claude dialog (empty key,
  nothing sent), the local model offer (mock detection found) and the start screen state after a mock not-found
  detection, the connection status indicator, the four Studio pages in Simple and Professional level, every Review
  section, the Panels tab once per group with its first anchor open, the command palette, every Settings window
  section, every guided tour step, the AI activity view, the contextual AI actions menu and toolbar, the AI song flow panel (File > Compose with AI, Brief step), the composer
  session with the tools checkbox, and the Roles panel role settings with the cost note.
- **FR-002**: Window and page captures MUST be taken in the light, dark and high-contrast themes; Round 4 dialogs MUST
  be captured in all three themes; per-section and per-step captures MAY be light only (size budget).
- **FR-003**: Every capture record MUST keep the MG-302 fields (file, bytes, SHA-256, shell, kind, subject, state,
  theme, method, width, height, device pixel ratio, label "actual") and carry the catalogue id it covers when there is
  one.
- **FR-004**: The tool MUST offer a dry-run mode that forces the offscreen platform, never writes images, walks the
  same states and writes a plan file listing every planned capture; it MUST refuse to run the real capture on the
  offscreen platform (MG-302 rule kept).
- **FR-005**: The tool MUST use only mocks for providers: an empty in-memory credential store, a scripted model-list
  port and a scripted local detection result; no network object may exist in the window at the end of a run, and no
  socket is opened by the Round 4 pass.
- **FR-006**: The script's build step MUST accept a feature profile (MG-302 default, MG-609) and write the manifest
  with coverage rows for the Round 3 inventory docks and dialogs (as before) and for every Studio 2.0 catalogue item
  of kind page, tab, panel, dock and dialog, each captured or with a recorded reason.
- **FR-007**: The build MUST keep the 5 MB committed PNG budget, re-hash every PNG, never commit blank captures and
  keep the uncommitted ones identified by hash.
- **FR-008**: The check MUST verify the MG-302 manifest as before and the latest MG-609 manifest found under
  `.autonomy/evidence/MG-609/native-*/` (absent: reported as pending, not a failure), including the Round 4 surface list, themes, catalogue coverage, path leaks,
  README statements and `human_visual_review` = "owner-pending (MG-609)".
- **FR-009**: The script MUST offer a plan check over a dry-run plan file (completeness against the Round 4 surface
  list and the catalogue with reasons) and a self-test that injects defects into synthetic MG-609 manifests.
- **FR-010**: The capture step MUST keep the registry snapshot/restore and the 15-minute hard timeout.
- **FR-011**: Documentation (`docs/round4/screenshots.md`) MUST give the lead's exact capture, build and check
  commands, state that the capture needs the owner's agreement and that the owner visual review stays pending.

### Key Entities

- **Planned capture**: name, kind (window, page, dialog, panel-tab, section, step, menu, indicator), subject, state,
  theme, catalogue id; produced by the dry-run.
- **Shot**: a planned capture plus file, bytes, SHA-256, size, DPI, method, label "actual", blank flag, committed flag.
- **Coverage row**: catalogue or inventory id, kind, captured flag, files, reason.
- **Manifest**: feature, platform, Qt, screen/DPI, isolation statement, registry restore result, counts, shots,
  coverage (Round 3 inventory and Round 4 catalogue), owner review state.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the Round 4 surfaces in the brief (18 surface groups) appear in the dry-run plan.
- **SC-002**: 100% of Studio 2.0 catalogue pages, tabs, panels, docks and dialogs are planned or carry a non-empty
  reason in the plan check and in the manifest.
- **SC-003**: The dry-run completes within 10 minutes and shows zero windows on screen (offscreen platform only).
- **SC-004**: The check detects 100% of the injected defects in the self-test.
- **SC-005**: The committed MG-302 manifest still passes the check unchanged.
- **SC-006**: The owner visual review is recorded as pending in every Round 4 artefact; no artefact claims a human
  result.

## Assumptions

- The real capture is run later by the lead with the owner's agreement; until then no MG-609 manifest exists and the
  check reports the capture as pending (not a failure).
- Mocks are acceptable for connection states because the screenshots document the interface, not a real provider
  result; every mock state is named as such.
- Light-only captures for per-section, per-group and per-step views keep the committed set within the budget; the
  three themes are captured for windows, pages and every Round 4 dialog.
- The existing studio2 and classic passes stay unchanged so the MG-302 coverage remains comparable.

## Non-goals

- No human or owner visual review result; no claim about how people perceive the screenshots.
- No new capture tool; no capture on the offscreen platform presented as native.
- No real provider contact, no key, no download.
- No change to the ledger, the governance count guards or CLAUDE.md.
