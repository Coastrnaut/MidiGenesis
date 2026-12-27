# Feature Specification: Recovery messages for invalid brief and export failure

**Feature Branch**: `round8/mg-1074-1077-taskpaths` (group G17; spec folder
`specs/1077-mg-1077-recovery-messages-invalid-brief-export`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1077 (Round 8, handle F23-4, group G17, wave 3). Plan entry "MG-1077 — F23-4" in
`docs/lab/engineering/rounds/round8/round8-plan.md`; master plan §R8F23 and §6 R8F23-AC05 ("Invalid brief or export
failure; recover. Expect cause/action clear, project intact. Negative: no hidden resend. Evidence: fault test").
Predecessors MG-1041 (bundle staging, replace consent, repeat export) and MG-1076. Later-id ordering MG-1091 is kept out
of the dependency line (its text may refine wording later; this feature owns the catalogue).

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended reversible default (no blocking questions).

- Q: Which wizard refusals are in scope? → A: The quick-start wizard's person-facing brief and title refusals
  (`composer.brief.empty`, `composer.brief.limit`, `composer.brief.artist_reference`, `composer.quickstart.title`,
  `composer.quickstart.limit`) are added to the catalogue; internal codes (json, schema, stored, save, state, unknown)
  use the generic sentences.
- Q: Where is the message shown? → A: In each route's existing status line (Compose page state, wizard status, export
  assistant status, status bar for File export actions) as "<cause> <action>"; no new modal dialog is added.
- Q: Where does the full detail (internal code, full path) go? → A: Into the status line's tooltip and accessible
  description and the application log (MG-535 pattern), never into the visible sentences.
- Q: How is "no partial output" decided? → A: The destination folder's listing (names and sizes) is identical before
  and after the failed export, and no staging folder of the writer remains beside it.
- Q: How is "exactly one attempt" observed? → A: Each export route goes through one counted entry point per command;
  the test reads the count, and a failure never schedules another call (no timer, no retry loop).

### Session 2026-12-23

Repairs of the independent checklist reader (reader ae11, 2026-12-23; decision 446, A3), no questions asked.

- Q: What is the visible cause for an unknown export code? → A: Exactly "The export did not finish."; the reason goes only
  to the detail (tooltip, accessible description, log). (User Story 3, contracts/recovery-catalogue.md)
- Q: How is the detail of FR-005 checked? → A: User Story 2 scenario 5: for any refusal the status line's tooltip and
  accessible description and the application log hold the code and the full path, and the visible text holds neither.

## User Scenarios & Testing *(mandatory)*

The users are people whose song brief is refused or whose export fails, and who need to know what went wrong, that
their song is safe, and what to do next.

### User Story 1 - An invalid brief says what is wrong and how to fix it (Priority: P1)

A person writes a brief the studio cannot use (empty, too long, unknown style, tempo or length out of range, invalid
key, or the planner cannot plan it). The studio says, in two plain sentences, what is wrong and what to change, keeps
everything typed, and changes nothing in the song.

**Why this priority**: the first contact with refusal; today some refusals show only an internal message.

**Independent Test**: for every brief refusal kind, the Compose page and the quick-start wizard show the cause and
action sentences from one catalogue; the typed text and settings stay; the song and its revision are unchanged.

**Acceptance Scenarios**:

1. **Given** an empty brief, **When** the person asks to create, **Then** the page says the brief is empty (cause) and
   to describe the song or choose a setting (action), and the description field gets focus.
2. **Given** a tempo outside 40-200, **Then** the message names the value and the allowed range and says to choose a
   tempo in range; the typed brief is kept.
3. **Given** any brief refusal, **Then** the song content and revision are byte-identical before and after.

---

### User Story 2 - A failed export says why, keeps the song, leaves nothing half-written (Priority: P1)

A person exports (File export actions, the Compose page Export MIDI, or the guided export assistant) and it fails: the
folder is missing, the destination already exists, the disk refuses a write, or a move into place fails. The studio
says what happened and what to do, the song is unchanged, no partial files are left as the result, and nothing is tried
again by itself.

**Why this priority**: export is the last step of every task; a silent or cryptic failure loses trust and work.

**Independent Test**: fault injection (missing folder, existing destination, a write failure injected after the first
file, a read-only folder) through each export route; each shows the catalogue's cause and action; the song hash and
revision are unchanged; the destination holds no partial output; exactly one export attempt was made per command.

**Acceptance Scenarios**:

1. **Given** a missing destination folder, **Then** the message says the folder does not exist and to choose an
   existing folder; nothing is written.
2. **Given** an existing destination, **Then** the message says nothing was replaced and to choose another folder or
   name (or, for the bundle route, to confirm replacing as MG-1041 offers).
3. **Given** a write failure after some files, **Then** the message says the export stopped, that nothing was left
   behind and the song is unchanged, and to check free space and permissions and export again; the destination has no
   new folder and the staging folder is gone.
4. **Given** any export failure, **Then** the export ran exactly once; it is never retried or resent without a new
   command from the person.
5. **Given** any refusal, **Then** the status line's tooltip and accessible description and the application log hold the
   code and the full path, and the visible text holds neither.

---

### User Story 3 - One catalogue for every route (Priority: P2)

The cause and action wording lives in one catalogue keyed by the refusal code, so the same failure reads the same on
the Compose page, in the wizard, in the File export actions and in the export assistant. An unknown code still gets a
generic cause (exactly "The export did not finish.") and action, never a raw internal code alone; the reason goes only to
the detail (tooltip, accessible description, log).

**Why this priority**: consistency and testability of every message.

**Independent Test**: a Qt-free check walks every known brief and export code and asserts a non-empty cause and action
sentence, no internal code text in the sentences, and the generic fallback for an unknown code.

**Acceptance Scenarios**:

1. **Given** each listed code, **Then** the catalogue returns two sentences, each ending with a period, without
   internal ids or file system paths.
2. **Given** an unknown code, **Then** the generic sentences are returned and the code is kept only for the log.

### Edge Cases

- Several problems in one brief: the first in the fixed check order (empty, too long, style, tempo, length, key, plan)
  is shown; fixing it shows the next.
- The export assistant fails only on audio previews: the MIDI export already finished and is complete, so it is
  reported written and kept; only the previews are missing, and the preview failure gets its own cause and action. This
  is not a partial MIDI export (FR-004 applies to the MIDI files, which are written atomically).
- A failure message would contain a full path: only the folder or file name is shown; the full path stays in the log.
- A provider is configured: export and brief refusals never contact it and never fall back to it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A single recovery catalogue MUST map each brief refusal code (`shell.simple.empty_brief`,
  `prompt_too_long`, `genre`, `tempo`, `length`, `key`, `plan`) and each export failure code (`production.no_parent`,
  `production.empty`, `production.exists`, `production.io`, `production.clip_range`, `bundle.no_parent`,
  `bundle.unsafe_name`, `bundle.exists`, `bundle.io`, `bundle.swap`, `bundle.cancelled`, and `bundle.injected`, the
  test hook's write failure, which reads as `bundle.io`) and each person-facing wizard
  refusal (`composer.brief.empty`, `composer.brief.limit`, `composer.brief.artist_reference`,
  `composer.quickstart.title`, `composer.quickstart.limit`) to one cause sentence and one action sentence; unknown and
  internal codes MUST get generic sentences.
- **FR-002**: The Compose page, the quick-start wizard, the File export actions, the Compose page Export MIDI and the
  export assistant MUST show the catalogue's cause and action for a refusal or failure, keep what the person typed or
  chose, and move focus to the field to fix (brief) or keep it on the command (export).
- **FR-003**: A brief refusal or an export failure MUST leave the song content and revision unchanged.
- **FR-004**: A failed export MUST leave the destination folder's listing (names and sizes) unchanged and no staging
  folder; it MUST be attempted exactly once per command (one counted entry point per route) and never retried, resent or sent elsewhere automatically.
- **FR-005**: Messages MUST appear in the route's existing status line as "<cause> <action>", show no internal codes and
  no full paths (folder or file names only); the full detail MUST go to the status line's tooltip and accessible
  description and the application log.
- **FR-006**: An automated fault test MUST cover each brief code and the four export fault kinds (missing folder,
  existing destination, injected write failure, read-only folder) through each export route and record the outcome per
  case (message, song unchanged, no partial output, attempts = 1) as JSON (`midigenesis.recovery_report/1`) at the path
  in `MG_RECOVERY_REPORT` when set; a case the platform cannot simulate is recorded "not run" with its reason.

### Key Entities

- **Recovery message**: code, cause sentence, action sentence, focus target (brief field or command).
- **Fault case**: route, fault kind, expected code, shown message, song unchanged, partial output absent, attempts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of listed codes have a cause and an action sentence; 0 messages show an internal code or full path.
- **SC-002**: In every fault case the song is unchanged and no partial output remains (0 exceptions).
- **SC-003**: Every failed export command made exactly 1 attempt.
- **SC-004**: Every brief refusal keeps 100% of the typed brief and settings.

## Assumptions

- The writers already stage and clean up (MG-295, MG-1041); this feature verifies it per route and adds the wording.
- Read-only folders are simulated where the platform allows (a read-only attribute on Windows, permissions on POSIX);
  where it cannot be simulated the case is recorded as "not run" with the reason, never as passed.
- Wording quality for people (whether the sentences are understood) is "not evaluated" here.
