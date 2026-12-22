# Feature Specification: MG-2798 Local Qwen is not shown as licence blocked in the Models dock (extends MG-117)

**Feature Branch**: `feat/r7-g007-privacy` (spec directory `2798-mg-2798-extends-mg-117-model-manager-privacy-provider-consent-or-spe`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2798 (extends the passed MG-117 model manager). AC-1: the Models dock lists local Qwen as licence
blocked though local Qwen is an approved provider; fix the entry state. Test backlog.r8_525.ac01 [fails when MG-117 behaviour is
reverted]. The model manager never downloads a model; it only lists and manages what the person already has."

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults (lead decision under owner decisions 311 and 323), no owner question.

- Q: Which words count as a "licence blocked" text? → A: a shown text that contains "blocked" (any case) together with
  "licen" (licence or license) or "qwen", or any table header "License status"/"Licence status"; matched case-insensitively.
- Q: Should the dock gain a new "local Qwen" row or label? → A: no; the existing "Local OpenAI-compatible server" provider choice is
  the local Qwen entry (no new control, so no UX catalogue change); product code changes only if a check fails.
- Q: Which texts are collected? → A: every descendant QLabel text, QAbstractButton text, QComboBox item text, QListWidget item
  text, table header and cell text, and every widget tooltip, plus the local gate reason in three states.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Local Qwen reads as an approved provider (Priority: P1)

A person who runs Qwen in a local OpenAI-compatible server (for example LM Studio on this machine) opens the Models dock. The
dock offers the local server as a provider choice they can select, and nowhere says that the local model is blocked by its
licence. The MG-117 Round 3 screenshot showed a read-only "model manifest" table whose only row was a Qwen candidate marked
"blocked: ..." under a "License status" column; that table contradicted the approved local Qwen route (CLAUDE.md: local Qwen
optional, LM Studio on loopback).

**Why this priority**: it is the whole AC-1.

**Independent Test**: open the Models dock off screen with fresh settings; collect every text it shows (labels, table headers
and cells, list items, combo items, tooltips); none combines a blocked state with a licence or with Qwen; the local
OpenAI-compatible provider item is present and selectable; selecting it and setting a loopback endpoint gives a gate reason that
never mentions a licence.

**Acceptance Scenarios**:

1. **Given** fresh settings, **When** the Models dock opens, **Then** no shown text says a model or Qwen is licence blocked, and
   there is no "License status" column.
2. **Given** the provider choices, **When** the person opens the provider list, **Then** "Local OpenAI-compatible server" is
   listed and enabled.
3. **Given** the local provider with a loopback endpoint in offline mode, **When** the gate reason is shown, **Then** it names the
   real cause (offline mode, missing model id or consent) and never a licence.
4. **Given** the Models dock, **When** it opens, **Then** no download is offered or started and no network object is created.

### Edge Cases

- A person-approved local-network server profile is listed as approved; it is never shown as licence blocked either.
- The Claude provider stays unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The Models dock MUST NOT show any entry whose state is "blocked" for a licence reason, and MUST NOT show a licence
  status column for local models.
- **FR-002**: The local OpenAI-compatible provider (the route for local Qwen) MUST be listed and selectable in the provider choice.
- **FR-003**: The local endpoint gate reasons MUST name only the real gates (loopback address, network mode, model id, consent),
  never a licence.
- **FR-004**: Opening the Models dock MUST NOT download anything or open a network connection.
- **FR-005**: CTest `backlog.r8_525.ac01` MUST check FR-001..FR-004 and MUST reject two planted faults: the MG-117 manifest table
  with a "blocked" Qwen licence row added back to the dock, and the local provider item disabled.

### Key Entities

- **Provider entry**: a provider choice in the dock (offline, local OpenAI-compatible, Claude), with an enabled state.
- **Gate reason**: the sentence that says why the local endpoint cannot be used yet.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 texts in the opened dock combine "blocked" with a licence word or with "Qwen".
- **SC-002**: The local provider choice is present and enabled (1 of 1).
- **SC-003**: 0 gate reasons mention a licence across the checked states (offline, local only without model, local only with model).
- **SC-004**: Both planted faults are rejected.

## Assumptions

- Residual feature: the manifest table and the blocked Qwen row were removed on 2026-12-03 (commit 02e3566725, owner decision);
  this feature proves the fixed state with a named test and adds product code only if a check fails.
- "Local Qwen" means a Qwen model served by a local OpenAI-compatible server; the dock never names a specific model by default
  (MG-178: no built-in default model).
- No model files, weights or downloads are involved.
