# Feature Specification: Provider guide says that no switch is silent (MG-3529)

**Feature Branch**: `feat/mg-3529-3533-docs`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger row MG-3529 (source RP-740, lead list of 2026-12-12). Scope: "docs/lab/reference/guides/
provider-operations.md lines 358 to 362 describe an automatic change to a local model". Acceptance AC-1: "The guide says
that the offline fallback is always announced and that the studio never changes from one remote provider to another by
itself; it names the code or test that shows it."

## Background

The reference file named in the ledger no longer exists: the provider operations text was folded into the AI composer
guide (`docs/guides/ai-composer.md`, section "Reference: Provider operations"). That section and the guide's opening
already say that the offline fallback is announced and that there is no automatic switch from one provider to another.
What is missing is the second half of AC-1: the guide does not name the code or the test that shows either rule. Its
"Source facts" table names `chooseOffline` (the person's choice to continue offline) but neither the refused automatic
switch nor the announced fallback. This feature is documentation only.

## Clarifications

### Session 2026-12-18

Autonomous run (lead-agent defaults, reversible):

- Q: Does "remote provider" in AC-1 exclude a switch to a local model? → A: No. The guide says no provider change of any
  kind happens by itself (remote or local), because the ledger scope is exactly an automatic change to a local model and
  the code refuses every automatic switch.
- Q: Should the Source facts rows name a registered test or a test function? → A: The test function
  (`<file>::<function>`), which the guide fact check accepts and which points to the exact case; the registered test
  that runs it is `core.online_offer`.
- Q: Where do the statements go? → A: In the "What is the same for all of them" paragraph of the provider operations
  section, which already states both rules; it gains a pointer to the two Source facts rows instead of a new paragraph.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader checks that no switch is silent (Priority: P1)

A person who uses a cloud or local model reads the provider operations part of the AI composer guide to learn what
happens when a provider cannot be used. They find, in plain words, that the studio goes offline only with a message
naming the reason, and that it never moves the work to another provider on its own. A reviewer who wants proof finds
the code and the test that show each rule in the guide's Source facts table.

**Why this priority**: it is the whole feature (AC-1).

**Independent Test**: read the section; run the guide fact check (`docs.guide_ai_composer`) and the offer policy docs
check (`docs.online_offer_policy`), which confirm that the named file, symbol, test and code exist.

**Acceptance Scenarios**:

1. **Given** the AI composer guide, **When** a reader looks in the provider operations section, **Then** it states that
   the offline fallback is always announced with its reason, and that the studio never changes from one provider
   (remote or local) to another by itself; only the person switches, with the new provider's consent.
2. **Given** the guide's Source facts table, **When** a reviewer looks for these two rules, **Then** each has a row
   naming the code file and symbol, and the test that shows it; the switch row also names the refusal code
   `offer.switch_refused`.
3. **Given** the maintained guides under `docs/guides`, **When** they are searched for a description of an automatic
   change to a local model (or any other provider), **Then** none is found.
4. **Given** a planted row whose test or code does not exist, **When** the guide fact check runs, **Then** it fails
   (the check's existing rule; this feature adds rows that it verifies).

### Edge Cases

- A person's own switch to another provider is allowed only with that provider's recorded consent; the guide must not
  read as if no switch is ever possible.
- The pause choices after a rate or spend limit ("switch provider") are the person's choice; they stay described as
  such.
- A rejected key moving to the next key-file account of the same provider is not a provider switch; the existing
  sentence that says so stays.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The provider operations section of `docs/guides/ai-composer.md` MUST state that the offline fallback is
  always announced with its reason (never silent).
- **FR-002**: The same section MUST state that the studio never changes from one provider to another by itself, remote
  or local, and that only the person switches, with the new provider's consent.
- **FR-003**: The guide's Source facts table MUST gain a row for the refused automatic switch that names
  `include/midigenesis/ai/online_offer.h`, the symbol `requestSwitch`, the test
  `tests/core_standalone/online_offer_check.cpp::switches` and the code `offer.switch_refused`.
- **FR-004**: The table MUST gain a row for the announced fallback that names `include/midigenesis/ai/online_offer.h`,
  the symbol `fallback(FallbackReason r)` and the test `tests/core_standalone/online_offer_check.cpp::fallbackAnnounced`.
- **FR-005**: No sentence in `docs/guides/*.md` may describe an automatic change from one provider to another, including
  to a local model.
- **FR-006**: No product code, test or build file changes.

### Key Entities

- **Source facts row**: one claim of a guide with the file, symbol, test and refusal code that back it; checked by the
  guide fact check.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Both rules of AC-1 are stated in the provider operations section (2 of 2).
- **SC-002**: The Source facts table has 2 new rows, and the guide fact check passes with them (0 findings).
- **SC-003**: A search of `docs/guides/*.md` for an automatic provider change finds 0 sentences that describe one as
  happening.
- **SC-004**: The offer policy docs check and the jargon check pass with 0 findings.

## Assumptions

- The ledger's reference file was folded into `docs/guides/ai-composer.md`; that section is "the guide" of AC-1.
- "Remote provider" in AC-1 is read as any provider; the code refuses every automatic switch (remote to remote, remote
  to local, local to remote), so the guide says so.
- The guide fact check (`mg_repo_check guide-facts`) already verifies that each Source facts row's file, symbol, test
  and code exist; no new check is needed.
- The documentation count does not change (no new file).
