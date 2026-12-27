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
- Q: Is that so for every option of every command? → A: Yes. Each command has its whole list; what it does not read is refused.
- Q: `resolve` acts on `--choice`; which option decides about the approval? → A: The same one. Retry, its default, needs the approval;
  abandon does not. `--retry` had no effect and no longer exists.
- Q: May a practice run (`--mock yes`) with the command-line backend start any program that is named? → A: No. It needs no approval, so it
  starts only the project's stand-in. A dry run starts nothing and may name the real program.
- Q: Does the old smoke tool `provider_smoke` need an approval? → A: Yes, the same check, before it reads the key file, for exactly the
  model it uses. Whether the tool is retired is decided later.
- Q: How often may one approval be used with `provider_smoke`? → A: Once. It books no spend, so its cap would otherwise hold per start only.
- Q: Which test covers the fault of 8 December 2026 (`fullsong --dry-run yes` sent 44 requests)? → A: One test runs every command that can
  send, without an approval and as a dry run, and counts requests and connections.
- Q: What does `--preflight Yes` do? → A: It is a usage error. It used to count as "no", so an approved run would have sent.
- Q: What if a later command forgets the approval check? → A: It asks by itself: only the five commands named as contacting nobody do not.
- Q: Is a new sentence shown to a person in the studio? → A: No. This is a developer tool; its messages keep their present form.

### Session 2026-12-26

- Q: Do the new tests also run on the program as it was before this change? → A: No (ruling 372). An older program is never compiled or started; the planted faults alone show that the tests turn red.
- Q: Which other options take only their own words? → A: `--consent` granted or denied, `--finish-offline` yes, `--album` auto or no, and `--ack`, `--billable`, `--a4` and `--acknowledge-duplicate-charge` yes or no. Any other word, also an empty one, is a usage error.
- Q: What happens with a number that cannot be read, or an option whose value is missing? → A: Both are usage errors. The number never becomes the default, and the next option is never taken as the value.
- Q: May a practice run and a real run use the same work folder or checkpoint? → A: No, in neither direction. What carries no practice mark counts as real.
- Q: What does a second `aisong` start in a used work folder do? → A: It is refused, unless it names that run's own checkpoint and so continues that run.
- Q: Which approval does a result name? → A: The record of this run, by its id, or that there was none. Never an approval of an earlier day.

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
4. **Given** any command without `--mock yes`, **When** `--now-utc`, `--vault-prefix` or `--key-ring-ledger` is given, **Then** the same,
   except `spend-total`, which reads the ledger that is named.
5. **Given** `--mock yes --backend cli`, **When** `--cli-program` or `--cli-loop-program` names a program that is not the project's stand-in,
   **Then** it is a usage error (exit 2) and no program is started.

---

### User Story 4 - Giving up a held request is always possible (Priority: P2)

**Why this priority**: The person must be able to end a stuck campaign without a valid paid approval.

**Independent Test**: Hold a request, then give it up without a record and with consent denied.

**Acceptance Scenarios**:

1. **Given** a held request, **When** `production --resolve ID --choice abandon` runs without a record, **Then** the decision is recorded,
   no lane is built and nothing is sent.
2. **Given** a held request, **When** `--choice retry` is given without a record, **Then** it stops with auth.missing.

### User Story 5 - The smoke tool asks too (Priority: P1)

**Why this priority**: `provider_smoke` sent to Claude with a key file and no approval record.

**Independent Test**: Run it against two counting servers on this computer with records that do not fit.

**Acceptance Scenarios**:

1. **Given** no record, or one for another model, share, command, time or a cap below 0.50 USD, **When** it starts, **Then** it stops with an
   auth code and exit 3, the key file is not read, no folder is made and neither server is asked.
2. **Given** a fitting record, **When** only a dated snapshot of the approved model is listed, **Then** no plan request is sent.
3. **Given** `--skip-claude`, **When** it starts, **Then** it needs a record for the local model.

### Edge Cases

- `resolve --choice` with another word than retry or abandon: usage error, never taken for retry.

- `--resolve ID --choice abandon` for a work folder without a campaign: refused with exit 3, no campaign is made.
- A record that is given is always checked, also for a dry run. Giving up a request does not look at it, so an expired one never blocks it.
- `production` with only one of `--resolve` and `--choice`, or with another word: usage error before any lane is built.
- A `--provider` value other than claude or local is a usage error for every command, so it cannot count as local.
- An `aisong` work folder made by an older program has no mark. It is refused; the same checkpoint with a new work folder replays the answers.
- A `production` or `fullsong` folder, or a checkpoint, made by an older program's practice run counts as real, so a practice run cannot use it.
- `fullsong` still rebuilds its study project in a used folder of the same kind (practice or real).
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
  `--mock` on `resume` (it has no stand-ins), and `--variant` on every command except `fullsong`, are usage errors. A value of
  `--dry-run`, `--mock`, `--preflight`, `--require-authorization`, `--claude` or `--local` other than yes or no MUST be a usage error
  (exit 2) on every command that takes the option, before anything reads it. The same holds for a `--variant` that is not one of the four
  names. A word that is not recognised is never read as "no" and never as "yes".
  The same holds for `--consent` (granted, denied), `--finish-offline` (yes), `--album` (auto, no), and for `--ack`, `--billable`, `--a4` and
  `--acknowledge-duplicate-charge` (yes, no); an empty value is a wrong word too.
- **FR-010**: Each command MUST accept exactly the options it reads and refuse every other one (exit 2) before a key, a file or a
  provider is touched.
- **FR-011**: `resolve` MUST need the approval for `--choice retry` (its default) and MUST NOT need it for `--choice abandon`.
- **FR-012**: `--now-utc`, `--vault-prefix` and `--key-ring-ledger` MUST be usage errors without `--mock yes`, except on `spend-total`.
- **FR-013**: A `--mock yes` run that is not a dry run MUST start only the project's stand-in programs (claude, tool loop, tool bridge), checked
  before any start.
- **FR-014**: `provider_smoke` MUST check an approval record for command provider-smoke, exactly the model it uses, the given share and a cap of
  at least 0.50 USD before it reads the key file or sends anything.
- **FR-015**: `provider_smoke` MUST mark a paid approval as used, by its id, before its first request and refuse it at the next
  start, also as a copy under another file name (auth.already_used).
- **FR-016**: Every command that can send MUST be in one test that proves 0 requests and 0 connections without an approval and in its dry
  run; `fullsong` in each variant that sends. The check MUST apply to every command that is not on the short list of commands that
  contact nobody. A test MUST read the command names from the program and fail for a name it does not know.
- **FR-017** (ruling 372): There MUST be a test for each of resume, production, bench, aisong, connect, fullsong, resolve, provider_smoke
  and a run with `--cli-program`, and in each for `--dry-run`, `--mock`, `--preflight`, `--variant` and `--consent`, and for `--finish-offline` and `--album` on
  production and `--billable` and `--ack` on resolve, with yes, Yes, YES, true, 1, an empty
  value and an unknown word. A word that is not recognised is refused before a key is read, and the counting server sees 0 connections.
  For the seven commands the tests put their own key store into the program; it counts 0 reads, and no `--key-file` is opened. The same
  counter is shown to count when `--preflight yes` looks for a key. Limit of the proof: provider_smoke is started as a program, which takes
  no store from a test. It knows only `--key-file`; there the proof is that the file does not exist and the usage text is the answer.
- **FR-018** (ruling 372): Programs built before this change stay forbidden for good. With a program built from main after this change,
  only the runs that send nothing are free; a paid run needs the owner's approval and its record.
- **FR-019**: A number that cannot be read MUST be a usage error (exit 2) before a key, a file or a provider is touched, never the default. An
  option whose value is the name of an option of any command MUST be a usage error (`real.missing_value`).
- **FR-020**: A practice run MUST NOT open the work folder or checkpoint of a real run, and a real run not those of a practice run; both are
  refused with exit 2 (`real.practice_mixed`) before anything is written. The same holds for the rows of `bench` in its result folder. What
  carries no practice mark counts as real; every `fullsong` and `aisong` run writes its own mark. Dry runs and `--preflight yes` open none of them.
- **FR-021**: An `aisong` start in a work folder that holds a song project MUST be refused with exit 2 (`real.work_folder_used`) before
  anything is written, unless it names the checkpoint of the run that made the project, that checkpoint is still there, and the
  brief, seed, model and the other settings of the song are the same.
- **FR-022**: A result MUST name the approval record of its own run by its id, or say that the run had none. A `fullsong` run with stand-ins
  MUST NOT be reported as performed with a real provider.
- **FR-008**: A `--provider` value other than claude or local MUST be a usage error.
- **FR-009**: Tests MUST use stand-in models and invented records only. In the test program of the approval check a run without stand-ins
  MUST end before a share, a key or a request, whatever the checks let through. And a planted return of each fault MUST turn them red.
  No test and no proof compiles or starts an older version of these programs. With a planted fault in place, nothing may leave the
  computer and no real key may be read. Every run of these tests has MG_NO_LIVE_CALLS=1, which stops a request to anything but a registered
  stand-in; the counting server is registered, and one allowed run shows that it counts.

### Key Entities

- **Approval record**: what a person allowed: mode, provider, model, share, cap, commands and a time window.
- **Held request**: a request whose outcome is unknown; the person decides whether it is sent again or given up.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 requests and 0 lanes for each refused start.
- **SC-002**: The cap of an approved run is at most the cap of the record in every tested combination.
- **SC-003**: Each of the 32 planted faults turns the one test named for it red; without the fault every test passes.
- **SC-004**: Every command that can contact Claude refuses a real start without an approval.

## Assumptions

- No real run was started to show the fault; it is shown with stand-in models.
- `connect` without `--share` can no longer run for real, because every paid record names a share. The key ring route is the usual one.
- `resolve` cannot tell from its store which model the request went to. It sends nothing; the `resume` that would send asks for its own
  approval, for its own provider and model.
- docs/lab/engineering/rounds/round6/x38/run-plan.md shows a real `production` command without an approval. No record names the file's
  hash, so a warning now stands above it; the command itself is unchanged and stops with auth.missing, or with auth.mismatch for a
  local record.
- docs/lab/engineering/runs/o-wrap.sh is unchanged: o-run.sh and the records of lane O name its hash. The warning is in
  docs/lab/engineering/runs/cli-backend-runbook.md.
- `mg_real_run` calls the same entry point as `real_validation`, so the one check covers both.
- `provider_smoke` remembers used approvals by their id in one folder of the Windows user. Another user, another computer or a deleted
  folder does not know them.
- `provider_smoke` books nothing in the spend ledger; 0.50 USD is above the cost of its two requests at the present price.
- Messages, codes and the record's format stay as MG-1078 defined them.
