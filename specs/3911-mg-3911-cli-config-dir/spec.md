# Feature Specification: CLI config folder pass-through (MG-3911)

**Feature Branch**: `feat/factory-reset-and-config-dir` (spec directory `3911-mg-3911-cli-config-dir`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-3911 (lead brief 2026-12-22): "Claude Code CLI runs pass CLAUDE_CONFIG_DIR through, and a factory run
never changes its config folder silently". The owner has a second Claude Code login. Claude Code keeps each login in its
own config folder, chosen with the environment variable `CLAUDE_CONFIG_DIR`. The product drops that variable today, so
every factory uses the first login. A second factory should run on the second login, and no run may change logins without
the person knowing.

## What already exists (MG-1205, MG-3656, MG-3675, MG-3908)

- Claude Code is started with a short list of allowed environment variables; every other variable is dropped. A set API-key
  variable refuses the start. Sends and usage reads use the same list.
- `factory consent` records the approved plan in `consent.json`. The consent is checked at the start of a run and again
  before every send.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended, conservative and reversible default (lead decision).

- Q: When is the folder recorded, at plan or at consent time? → A: At consent. The plan's hash stays the same, and the consent is what ties a person to an account.
- Q: Does a difference of only upper and lower case count as another folder? → A: Yes. A false refusal costs one new approval; a false match could use the wrong account.
- Q: May the product look up the folder to compare two spellings of one place? → A: No. Only the text of the path is compared.
- Q: Can a person switch a planned run to the other login? → A: Yes, by approving the plan again in a terminal with the new setting; that is a visible act, and each attempt names its folder.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A second factory on the second login (Priority: P1)

A person opens a second terminal, sets `CLAUDE_CONFIG_DIR` to the second login's folder, plans, approves and runs a batch.
Its songs and its usage readings belong to the second login. The first factory runs on as before.

**Why this priority**: this is the reason for the feature.

**Independent Test**: a planted stand-in for Claude Code records the environment it receives.

**Acceptance Scenarios**:

1. **Given** the variable is set, **When** a song is sent, **Then** Claude Code receives the same value.
2. **Given** the variable is set, **When** usage is read, **Then** Claude Code receives the same value, so the usage guard
   watches the login that is used.
3. **Given** the variable and an API-key variable are set, **When** a run starts, **Then** it is refused as today.

### User Story 2 - A run never changes logins silently (Priority: P1)

The person approves a run on one login. Later the same run is started from a terminal with another setting. It is refused.

**Why this priority**: songs, usage and consent belong to one account.

**Independent Test**: approve under one folder, run under another; count the stand-in's starts.

**Acceptance Scenarios**:

1. **Given** a consent recorded with folder A, **When** the run is started with folder B or without the variable, **Then**
   it is refused with `factory.config_dir_changed` and nothing is started or sent.
2. **Given** a consent recorded without the variable, **When** the run is started with it, **Then** it is refused in the
   same way.
3. **Given** a refused run, **When** the person approves the plan again under the new folder, **Then** the run goes on
   with that folder and later attempts name it.

### User Story 3 - The folder's contents stay private (Priority: P1)

**Why this priority**: the folder holds the login's credentials.

**Independent Test**: a planted credentials file in the folder stays unread, unchanged and absent from every output.

**Acceptance Scenarios**:

1. **Given** a folder with a credentials file, **When** a batch is planned, approved and run, **Then** the file is
   unchanged and its text is in no output, record or log.

### User Story 4 - Nothing changes without the variable (Priority: P1)

**Why this priority**: running and past batches must stay valid.

**Independent Test**: the existing factory tests pass unchanged; `consent.json` and the attempt records have no new field.

**Acceptance Scenarios**:

1. **Given** the variable is not set, **When** a batch is planned, approved and run, **Then** the environment, `run.json`,
   `consent.json` and the attempt records have the same fields and values as before.

### Edge Cases

- The variable is set but empty: treated as not set, and not passed.
- The value is a relative path: consent and run are refused with `factory.config_dir_invalid`, because it would name
  another folder from another place.
- The value ends with a slash or holds `.` or `..` parts: compared after tidying the text; the folder is not looked up.
- The value differs only in upper and lower case: treated as another folder (refused; approve again).
- The value names the default folder that Claude Code uses without the variable: still set against unset, so refused.
- The folder does not exist: not checked; Claude Code itself says so.
- One login met its session limit and the plan is approved again for the other one: that login's cells go on; the refused cell still needs a rerun.
- The consent is replaced during a run by one for another folder: the next send is refused and the run pauses.
- `--detach`: the folder is checked before the background runner starts.
- An interleaved batch: every run folder is checked before the first send.
- A mock arm: has no login, so nothing is recorded or checked.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Claude Code MUST receive `CLAUDE_CONFIG_DIR` with the value of the product's own environment for sends and
  for usage reads alike. An empty value MUST NOT be passed. Every other variable that was dropped MUST still be dropped.
  A usage reading that runs share (MG-3929) MUST NOT serve a run on another folder.
- **FR-002**: `factory consent` for a Claude Code arm MUST record the folder's path in `consent.json` when the variable is
  set, and print it. Every attempt record of the run MUST name the same path.
- **FR-003**: A run or rerun whose folder differs from its consent, set against not set included, MUST be refused with
  `factory.config_dir_changed` (exit 2) before anything is started, sent or written in the run's cells. The message MUST
  name both sides and say how to approve again. The same check MUST be made before a background runner starts, for every run
  of an interleave before its first send, before each send, and after a wait for a usage reset (MG-3910); in a running
  batch a difference pauses the run with the same code.
- **FR-010**: A session limit that an attempt on one folder met (MG-4047) MUST NOT hold a run that was approved again for another folder.
- **FR-004**: A relative path MUST be refused at consent and at run with `factory.config_dir_invalid` (exit 2).
- **FR-005**: The product MUST NOT open, list, copy, create or log anything inside the folder, and MUST NOT check that it
  exists. Only its path is kept.
- **FR-006**: An API-key variable MUST still refuse the run, with the folder set or not.
- **FR-007**: Without the variable every environment, record field and output MUST be as before, and an earlier
  `consent.json` stays valid.
- **FR-008**: `docs/cli/README.md` MUST describe how to run a second factory on a second login and both codes.
- **FR-009**: Tests MUST use the planted stand-in only.

### Key Entities

- **Config folder**: the path in `CLAUDE_CONFIG_DIR`; names the login a run uses.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of planted sends and usage reads receive the set folder.
- **SC-002**: In every planted difference, 0 programs are started.
- **SC-003**: The planted credentials text appears in 0 outputs, records and logs, and its file is unchanged.
- **SC-004**: Every earlier factory and Claude Code test passes unchanged.

## Assumptions

Lead decisions (reversible):

- The folder is recorded at consent, not in the plan, so the same plan can be approved for either login and plan hashes do
  not change.
- The path is stored as text in the run folder. It names no secret, but it can hold the person's user name, as other paths
  there do.
- The studio's own Claude Code sends use the same environment list, so they follow the variable of the studio's process
  too. They do not record it; that is outside this feature.
- A usage reading typed in with `factory usage` names no login; the person enters the figures of the login the run uses.
  `--auto-usage` always reads the right one.
