# Feature Specification: Consent entry-point register and preselection guard (MG-1320)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1320-mg-1320-privacy-provider-consent-store-and-dialog-operator-guard`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1320 "Privacy/provider: consent store and dialog, operator: guard" (source CAP-0034, unit R-IDEA-23205,
drafted by research, no predecessors), started under owner decisions 311 and 323. Acceptance: enumerate the keyboard
and pointer flows of every consent entry point; record the default selection, the order and prominence of decline and
allow, the wording and an independent human review; plant a preselected consent in one entry point and show that the
guard fails naming it.

## Background

MidiGenesis asks for consent before any provider is contacted (MG-171, MG-486, MG-896). Consent can be given in several
places: the studio window's network consent dialog (opened from the main window, the provider studio, the composer
session, the AI connection flow and the studio shell), the Connect Claude dialog (pressing Connect with the statement
shown is the consent), the Claude Code (subscription) consent box before the first send of a project, the studio CLI's `studio consent record --i-agree`, and the factory batch plan approval
(`factory consent --plan-sha256`). Each was reviewed when it was built, but there is no single list of them, no
record of how each behaves for a keyboard user and a pointer user, and nothing stops a later change from making "allow"
the default action of one of them. A dark pattern in one entry point (allow preselected, allow bigger or first, wording
that hides what is sent) would undo the offline-first rule without any test noticing.

This feature makes one versioned register of every consent entry point and a guard that checks it against the code.
The independent human review of each entry point is work a person does: agents never mark an entry point as reviewed.

## Operator and agent parts

- **Operator-run (never done by an agent)**: the independent human review of each entry point (a person other than its
  author walks the keyboard and pointer flows in the real studio window and CLI and records the outcome), and any change
  of the review state to `reviewed`.
- **Agent-doable (this feature)**: the register itself with every entry point, its flows, defaults, order, prominence
  and wording, all review states `pending`; the guard that checks the register and finds unregistered consent call
  sites; the planted preselected entry point; the guard's read-only listing mode. No provider is contacted by any part of it.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: How does the guard find consent call sites in the code? → A: By a fixed list of call markers (opening the network
  consent dialog or the Connect Claude dialog, a grant on the window's consent store, recording a provider or song grant
  in the shared consent store, writing a factory plan consent) searched in src/ only; tests and docs are not scanned.
- Q: Where does the register live and who may edit it? → A: One versioned file in the repository's test resources
  (schema `mg.consent.entry_points/1`); agents may add and correct entries but never set a review to `reviewed`.
- Q: Is the read-out a product command? → A: No; it is a read-only listing mode of the guard program itself, so no
  product command, MCP tool or interface-index row is added and no product build or runtime reads the register.
- Q: How are order and prominence recorded so a guard can check them? → A: Keyboard order is the list of controls in
  focus order, recorded as the platform lays them out (a platform may place Allow first); the rule is on the initial
  focus, which must never be the allow control. Prominence is one of `primary`, `equal`, `secondary` per control, and
  allow may never be more prominent than decline.
- Q: How does the guard know which consent text version the code uses? → A: Each window entry names one of the
  compiled consent text constants (`consent_text` or `local_consent_text`) and the guard compares the recorded version
  with the compiled value; command-line entries record their explicit flag (`--i-agree`, `--plan-sha256`) instead.

### Session 2026-12-24 (group 19 converge, from the code)

Lead decisions recorded as reversible defaults; the code moved since the spec-ahead run.

- Q: The dialogs are no longer opened at each window's own `ConsentDialog dlg(` line; what marks a site now? → A: The
  markers add `confirmRecipient(` (the one helper that opens the network consent dialog, src/gui/consentdialog.cpp:83),
  `new ConnectClaudeDialog(` (construction; the class declaration does not count) and `apiroute::consentText(` (the Claude
  API route's box, src/gui/api_verb_transport.cpp:47). src/gui/consentdialog.h and src/ai/api_verb_route.cpp join the
  `definitions`.
- Q: Which entry points does the register hold? → A: Eleven: the nine of the contract plus `gui.api_route_consent` (the
  Claude API box, default No) and `gui.factory_approval` (the factory Ask and Run pages, src/gui/factory_ask_view.cpp:187
  and src/gui/factory_run_page.cpp:369, where Approve is never the default button). Their text is recorded as
  `wording_hash` (the route compares a hash of the shown text) and `plan_sha256` (the approval names the exact plan).
- Q: Which consent text versions does the guard compare with? → A: The compiled ones (today `kConsentTextVersion` 4 and
  `kLocalConsentTextVersion` 5, include/midigenesis/workspace/consent_store.h:43-44); the register records 4 for the
  dialog and Connect Claude entries.
- Q: Does the register change any consent text? → A: No. It copies the shown wording; the product's consent texts are
  unchanged (a change would need the owner's yes).

### Session 2026-12-25 (outside converge, from the code)

Lead decisions recorded as reversible defaults.

- Q: Was the register right? → A: No. The network consent dialog opened with the focus on a scope choice, not on Do not
  allow; "Use <model>" in Connect Claude gives a consent but was recorded as another control, and the window put the focus on
  it, so Space connected a model that is not an Opus model; the recorded Tab order of Connect Claude, one factory control and
  the factory command name did not match the code; the local and local-network text numbers were missing. The register and the
  two first-focus faults are corrected, and the guard now checks these points.
- Q: Who checks the register against the running windows? → A: `test_mg1320_consent_windows`, part of this feature, no longer
  a split. The two message boxes have buttons without object names, so the guard does not look for these; the window test
  checks their text, first focus and default button.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One register lists every consent entry point with its flows (Priority: P1)

A reviewer opens the consent entry-point register and finds every place where consent can be given, each with the
keyboard flow (initial focus, which key moves where, what Enter and Escape do), the pointer flow (which control is clicked, what closing
the window does), the default selection, the order and prominence of the decline and allow controls, the wording shown
and its text version, and the human review state.

**Why this priority**: the acceptance asks for the enumeration first; nothing can be reviewed without it.

**Independent Test**: the guard loads the register and checks that every entry has all fields, and that every consent
call site in the source tree belongs to a registered entry point.

**Acceptance Scenarios**:

1. **Given** the committed register, **When** the guard runs, **Then** it reports every entry point with complete fields
   and passes.
2. **Given** a new consent call site added to the source tree without a register entry, **When** the guard runs,
   **Then** it fails naming the file of the unregistered call site.
3. **Given** a register entry whose source file no longer contains a consent call site, **When** the guard runs,
   **Then** it fails naming the stale entry.

---

### User Story 2 - No entry point preselects consent (Priority: P1)

For every entry point, the action taken by Enter, by Escape, by closing the window and by doing nothing must be the
decline (nothing recorded, nothing sent). The control that has focus when the entry point opens must never be allow,
and decline must be at least as prominent as allow. A CLI entry point records consent only with an explicit flag.

**Why this priority**: a preselected allow is the failure the acceptance plants.

**Independent Test**: a planted copy of the register in which one entry point's default action is "allow" makes the
guard fail naming that entry point; the committed register passes.

**Acceptance Scenarios**:

1. **Given** a planted register where the entry point `gui.consent_dialog.main_window` has the default action `allow`,
   **When** the guard runs on it, **Then** it fails with `consent.entry.preselected` naming
   `gui.consent_dialog.main_window`.
2. **Given** a planted register where allow has the initial focus, or allow is more prominent,
   **When** the guard runs, **Then** it fails with `consent.entry.order` or `consent.entry.prominence` naming the entry.
3. **Given** a planted register where a CLI entry point records consent without its explicit flag, **When** the guard
   runs, **Then** it fails with `consent.entry.preselected` naming the entry.

---

### User Story 3 - Human review is recorded by a person only (Priority: P2)

The register records, per entry point, whether an independent person has reviewed it. Agents commit every entry as
`pending`. A person who reviews an entry point records the review with the reviewer's role (never a name or e-mail), the
date and the outcome. The guard accepts `pending`; it refuses a `reviewed` entry without reviewer role, date and outcome,
and refuses an entry reviewed by its own author role.

**Why this priority**: the acceptance asks for the review to be recorded and independent; doing it is operator work.

**Independent Test**: planted register rows with an incomplete review or a self-review fail; a complete planted review
passes; the read-out lists the pending count.

**Acceptance Scenarios**:

1. **Given** every entry `pending`, **When** the read-out runs, **Then** it prints each entry point with its review state
   and the number still pending, and the guard passes.
2. **Given** a planted entry `reviewed` without a date, **When** the guard runs, **Then** it fails with
   `consent.entry.review` naming the entry.
3. **Given** a planted entry whose reviewer role equals its author role, **When** the guard runs, **Then** it fails with
   `consent.entry.review_not_independent`.

### Edge Cases

- A scope choice preselected inside a consent dialog (for example "allow for this session only" chosen among the scopes)
  is not a preselected consent: the register records it as the scope default, and the guard checks only that the default
  action is the decline.
- An entry point with no keyboard route (pointer only) fails: every entry point must be usable from the keyboard.
- Wording without a text version, or with a text version different from the one the code asks for, fails with
  `consent.entry.wording`.
- A damaged or unknown-schema register fails closed (`consent.entry.register`); the guard never guesses.
- Mock and replay consent scopes of the CLI are listed like any other entry point.
- Consent revocation controls are not entry points (they never grant); they are out of scope.
- Grants that are not provider consent (for example the MCP embedding host's `project.mutate` permission) are not
  consent call sites; the scan excludes them, and a register entry for them fails as stale.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repository MUST hold one versioned consent entry-point register listing every place where consent to
  contact a provider, or approval of a paid plan, can be recorded.
- **FR-002**: Each entry MUST record: a stable id, the route (window or command line), the source files that record the
  consent, the keyboard flow (focus order, what Enter, Escape and Tab do), the pointer flow (controls, what closing does),
  the default action, the scope default if any, the order and relative prominence of decline and allow, the wording
  shown with its text version, the author role and the human review state.
- **FR-003**: A guard MUST fail with `consent.entry.preselected` naming the entry when any entry's default action, or the
  action of Enter, Escape, window close or no input, is anything other than the decline, or a command-line entry records
  consent without its explicit flag.
- **FR-004**: The guard MUST fail with `consent.entry.order` when the initial focus of an entry point is its allow control
  (the full focus order is recorded as laid out), and `consent.entry.prominence` when allow is marked more prominent than
  decline.
- **FR-005**: The guard MUST fail with `consent.entry.unregistered` naming the file when a consent call site in the source
  tree belongs to no entry, and `consent.entry.stale` when an entry's source file has no consent call site.
- **FR-006**: The guard MUST fail with `consent.entry.wording` when an entry has no wording, no text version (unless its
  route stores a hash of the wording with each grant instead), or a text version that differs from the consent text
  version the code uses for that entry.
- **FR-007**: The review state MUST be `pending` or `reviewed`; a `reviewed` entry MUST carry a reviewer role, a date and
  an outcome (`accepted` or `changes_needed`) and a reviewer role different from the author role
  (`consent.entry.review`, `consent.entry.review_not_independent`). Agents MUST NOT set `reviewed`.
- **FR-008**: A read-only listing mode of the guard MUST print the register's entry points with their default action, order, review state
  and the count still pending; it records, sends and changes nothing.
- **FR-009**: A planted register with a preselected consent in exactly one entry point MUST make the guard fail naming
  that entry point and no other.
- **FR-010**: The register MUST hold no credentials, prompts, personal names, e-mail addresses or personal paths; tests
  make zero outbound connections and read only the repository and planted files.
- **FR-011**: The consent wording, scopes and commands of every existing entry point MUST stay unchanged. Two first-focus
  corrections are part of this feature: the network consent dialog opens with the focus on Do not allow, and the Connect
  Claude window never puts the focus on "Use <model>" by itself.
- **FR-012**: Every control that gives a consent MUST be recorded as an allow control, and the guard MUST check each of
  them. A focus that the window moves by itself after it is open MUST be recorded, and MUST never be an allow control.
- **FR-013**: The register MUST match the code: every recorded control exists there, every recorded command and its explicit
  option exist there, and each of the three network consent texts (provider, this computer, local network) is recorded with
  its compiled number.
- **FR-014**: The real windows MUST be compared with the register by real key presses: first focus, Tab order and wording are
  the recorded ones, and Space, Enter or Escape as the first key press gives no consent.

### Key Entities

- **Consent entry point**: one place where consent or plan approval is recorded; id, route, source files, flows,
  defaults, order, prominence, wording, author role, review.
- **Consent call site**: a source location that records a grant or a plan approval (the dialog opened for a grant, a
  grant on the consent store, a recorded song grant, a recorded plan consent).
- **Human review**: state, reviewer role, date, outcome; recorded by a person only.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of consent call sites in the source tree belong to a register entry (0 unregistered, 0 stale).
- **SC-002**: The planted preselected entry point fails the guard in 100% of runs, naming exactly that entry point.
- **SC-003**: Every planted defect class (preselected, order, prominence, wording, review, independence, unregistered,
  stale, damaged register) fails with its own code.
- **SC-004**: One listing run prints the flows' default action, focus order and review state of every entry point (100%
  of entries, none needing a second source).
- **SC-005**: No existing consent test changes its result.

## Traceability

- "Enumerate keyboard and pointer flows" → User Story 1, FR-001, FR-002, FR-005, SC-001.
- "Record default selection, order and prominence, wording" → User Story 2, FR-002..FR-004, FR-006, SC-003.
- "Independent human review" → User Story 3, FR-007, FR-008 (operator-run review, agent-run record and guard).
- "Plant preselected consent in one entry point" → FR-009, SC-002.

## Assumptions

- The entry points known today are the network consent dialog at its five opening places, the Connect Claude dialog,
  the Claude Code consent box (src/gui/cli_send_preview.cpp), `studio consent record`, and `factory consent`; the guard's call-site scan decides the final list.
- The register is checked against the running windows, without a screen, by `test_mg1320_consent_windows`.
- Author and reviewer are recorded as roles (for example `engineering`, `research`, `owner`), never as names.
