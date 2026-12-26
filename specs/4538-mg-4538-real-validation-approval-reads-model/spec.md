# Feature Specification: A paid production run needs a paid approval for the model it uses

**Feature Branch**: `fix/mg-4538-production-approval`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4538 (money). The approval check of `real_validation production` looked at options that the command never uses, so an
approval for a free local model with a cap of 0 USD let a paid Claude run through.

## Clarifications

### Session 2026-12-25

- Q: What is a paid approval for `production`? → A: A record with mode paid, provider claude, the model of `--claude-model` (or its
  default), the share of `--share` and the command production. Its cap binds the run.
- Q: A record names one model, production also uses a local one. Which counts? → A: The paid Claude model. The record also covers the
  run's local model on this computer, and the result names that model.
- Q: Does "consent denied" finish the song offline or with the local model only? → A: No. Neither lane is built and nothing is asked.
- Q: Does `connect` count? It only lists models and books no money. → A: Yes, it contacts Claude with the key. It is a Claude command
  unless `--claude no` is given.
- Q: Does giving up a held request need an approval? → A: No. It sends nothing. An expired record must not block it.
- Q: Does `--finish-offline yes` need an approval? → A: Yes, as today. The run opens both lanes before it stops at its first request.
- Q: What about options that a command accepts but does not read? → A: They are usage errors. `--variant offline` and `--dry-run yes`
  switched the approval off for commands that then ran for real.
- Q: Is a new sentence shown to a person in the studio? → A: No. This is a developer tool; its messages keep their present form.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No paid run on a free approval (Priority: P1)

The owner approves a run in a record. The tool starts a paid run only when that record is for this paid run.

**Why this priority**: Without it real money can be spent that nobody approved.

**Independent Test**: Start `production` with stand-in models, require an approval, and give it records that do not fit.

**Acceptance Scenarios**:

1. **Given** a record for a local model with cap 0, **When** `production` starts with it, **Then** it stops with exit 3, code
   auth.mismatch and field mode, before the share, the key or any file of the campaign is touched.
2. **Given** a paid record for model A, **When** `production --claude-model B` starts, **Then** it stops with field model.
3. **Given** a fitting paid record with cap 2.00 USD, **When** `production` runs with or without a higher `--cap`, **Then** the cap of the
   run is 2.00 USD and the result says that the record was accepted and names the local model.

---

### User Story 2 - "Denied" means nothing is sent (Priority: P1)

**Why this priority**: A "no" that is passed over breaks the consent rule.

**Independent Test**: Run `production` and `connect` with `--consent denied` and count what the stand-ins were asked.

**Acceptance Scenarios**:

1. **Given** `--consent denied`, **When** `production` starts, **Then** it stops with consent.denied and exit 3, and neither the paid nor
   the local model is asked, and no song is finished offline.
2. **Given** `--consent denied`, **When** `connect` starts without `--claude no`, **Then** it stops in the same way.
3. **Given** `--consent denied --claude no`, **When** `connect` starts, **Then** it goes on, because it does not contact Claude.

---

### User Story 3 - An option that is not read cannot switch the check off (Priority: P1)

**Why this priority**: `resume --provider claude --dry-run yes` asked for no approval and then sent for real.

**Independent Test**: Give each command an option it does not read.

**Acceptance Scenarios**:

1. **Given** `production`, **When** `--provider`, `--model` or `--variant` is given, **Then** it is a usage error (exit 2) and nothing is
   written or sent.
2. **Given** `resume`, `resolve` or `connect`, **When** `--dry-run` or `--variant` is given, or `--mock` for `resume`, **Then** the same.
3. **Given** `bench` or `aisong`, **When** `--variant` is given, **Then** the same.

---

### User Story 4 - Giving up a held request is always possible (Priority: P2)

**Why this priority**: The person must be able to end a stuck campaign without a valid paid approval.

**Independent Test**: Hold a request, then give it up without a record and with consent denied.

**Acceptance Scenarios**:

1. **Given** a held request, **When** `production --resolve ID --choice abandon` runs without a record, **Then** the decision is recorded,
   no lane is built and nothing is sent.
2. **Given** a held request, **When** `--choice retry` is given without a record, **Then** it stops with auth.missing.

### Edge Cases

- `--resolve ID --choice abandon` for a work folder without a campaign: refused with exit 3, no campaign is made.
- A record that is given is always checked, also for a dry run and for giving up a request.
- A `--provider` value other than claude or local is a usage error for every command, so it cannot count as local.
- A resumed campaign that was made under a higher cap: the cap of the present record binds.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For `production` the approval check MUST ask for mode paid, provider claude, the model of `--claude-model` (or its default),
  the share of `--share` and the command production. Another record MUST be refused with auth.mismatch before the share, the key or any
  file of the campaign is touched.
- **FR-002**: The run's cap MUST never be above the record's cap.
- **FR-003**: `--consent denied` MUST stop `production` with consent.denied and exit 3 before either lane is built. The local model MUST NOT
  be asked and the song MUST NOT be finished offline instead.
- **FR-004**: `production` MUST refuse `--provider`, `--model` and `--variant` as usage errors. The result MUST name the local model that the
  paid record covers.
- **FR-005**: `connect` MUST count as a Claude command unless `--claude no` is given. Its model for the check is `--pin-model`, else the text
  newest-opus. `--consent denied` MUST stop it in the same way.
- **FR-006**: `production --resolve ID --choice abandon` MUST need no approval, build no lane and send nothing. `--choice retry` MUST need the
  paid approval.
- **FR-007**: An option that a command does not read MUST NOT switch the approval off: `--dry-run` on `resume`, `resolve` and `connect`,
  `--mock` on `resume` (it has no stand-ins), and `--variant` on every command except `fullsong`, are usage errors.
- **FR-008**: A `--provider` value other than claude or local MUST be a usage error.
- **FR-009**: Tests MUST use stand-in models and invented records only, and a planted return of each fault MUST turn them red.

### Key Entities

- **Approval record**: what a person allowed: mode, provider, model, share, cap, commands and a time window.
- **Held request**: a request whose outcome is unknown; the person decides whether it is sent again or given up.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 requests and 0 lanes for each refused start.
- **SC-002**: The cap of an approved run is at most the cap of the record in every tested combination.
- **SC-003**: Each of the 7 planted faults turns at least one test red; without the fault every test passes.
- **SC-004**: Every command that can contact Claude refuses a real start without an approval.

## Assumptions

- No real run was started to show the fault; it is shown with stand-in models.
- `connect` without `--share` can no longer run for real, because every paid record names a share. The key ring route is the usual one.
- Messages, codes and the record's format stay as MG-1078 defined them.
