# Feature Specification: Authorization record and real dry-run

**Feature Branch**: `round8/mg-1078-1101-paidroute` (group G18; spec folder `specs/1078-mg-1078-authorization-record-real-dry-run`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1078 (Round 8, handle F39-A, group G18, wave 4, start X06: built and tested on the branch only, never on
the frozen build, merged after the X06 closeout rules allow). Master plan `round8-master-plan.md` section R8F39 (consent,
no-send, budgets and privacy) and acceptance R8F39-AC01 (dry-run) and R8F39-AC04 (consent); workload item W01
(zero-transport dry-run defect). Predecessors: MG-1024 (exact JSON integers, UTF-8 check), MG-1043 (the evidence kit
refuses `paid` and `local_model` with `evidence.kit.authorization_missing` until an authorization record exists). Files:
`tests/tools/real_validation.*`, `src/ai/consent_policy.cpp`, `src/qt/consent.cpp`, `src/qt/transport_counters.cpp`.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: Which option names does every command accept, beside its own? → A: A common set accepted by every command (`out`,
  `work`, `share`, `mock`, `preflight`, `key-ring-ledger`, `authorization`, `require-authorization`, `cap`,
  `spend-file`, and `dry-run` where the command has a dry run); the CLI contract holds the same list; every other name must be in the command's own list.
- Q: What does a `fullsong --dry-run yes` with `--variant offline` report? → A: Zero provider windows, a run worst case of
  0 USD, verdict accepted (exit 0); the spy still reads 0.
- Q: How do tests read the spy counts? → A: In process (the tool is a library): the spy is reset at the start of each
  command run and its counts are also written into `dry-run.json` and `result.json` as a `transport_spy` object.
- Q: Which timestamp form does the record use? → A: UTC in the form `YYYY-MM-DDTHH:MM:SSZ` (optional `.mmm`
  milliseconds); any other form, offset or local time is `auth.malformed`.
- Q: Is a record whose `cap_usd` equals the share accepted? → A: Yes; only a cap above the share is refused
  (`auth.over_share`), and the comparison is in exact micro-USD integers, never floating point.

## User Scenarios & Testing *(mandatory)*

The users are the operators of paid and local-model runs (the engineering lead and the PM session running the
`real_validation` developer tool) and the reviewers who must be able to trust that a "dry run" sends nothing and that a
paid send only happens under a written, checkable authorization. Today `real_validation fullsong --dry-run yes` ignores
the dry-run option and sends real requests (the master plan forbids using it as a no-send probe for that reason), the
tool accepts any `--name value` pair (a misspelt `--dry-rn yes` is silently ignored and the run goes live), and the only
authorization for a paid run is the presence of a share flag.

### User Story 1 - A dry run sends nothing, on every command (Priority: P1)

An operator asks for a dry run of a full-song run before spending money. The tool prices the run (the worst case of every
window and of the whole run) and stops; no provider is built, no request leaves the process and no spend file, key-ring
ledger or checkpoint is written.

**Why this priority**: R8F39-AC01 and W01: a dry run that sends is the most dangerous defect on the paid route; every
later safety feature (MG-1079..MG-1081, MG-1101) assumes a working no-send mode.

**Independent Test**: a synthetic full-song dry run on a mock provider with the transport spy installed; the spy and the
process transport counters must both read zero, and `dry-run.json` must hold a per-window and a per-run worst case.

**Acceptance Scenarios**:

1. **Given** a synthetic full-song request with `--dry-run yes` and the mock provider, **When** the command runs, **Then**
   it exits 0 (accepted) or 3 (refused by the price table or a cap), writes `dry-run.json` with schema
   `mg.real.dry_run/1`, one worst case per provider window and the run's total, and the spy counts 0 sends, 0 chain builds
   and 0 transport attempts.
2. **Given** the same dry run, **When** it finishes, **Then** no spend file, key-ring ledger, checkpoint or wire log
   exists in the output or work folder.
3. **Given** a planted defect that sends one request from the dry-run path (a test-only switch), **When** the same test
   runs, **Then** the spy counts 1 send and the dry-run check reports failure (`real.dry_run_send`), proving the check
   catches a send.
4. **Given** `--dry-run` on the commands that already support it (`bench`, `aisong`, `production`), **When** they run
   under the spy, **Then** they also count 0 sends (regression guard for the existing dry runs).

---

### User Story 2 - A paid or local-model send needs a valid authorization record (Priority: P1)

Before the tool sends any request to Claude (paid) or to a local model, it reads an authorization record (`mg.auth/1`)
named on the command line. The record says who approved what: the mode, provider, model, spending share, the most this
run may spend, the window of time it is valid in, the commands it covers and the approval quote with its time. A missing,
malformed, expired, mismatched or over-cap record stops the run before any provider is built, with a reason that names
the failing field.

**Why this priority**: R8F39 "separate execution/auth from input definition"; MG-1043's kit waits for this record. Without
it a paid send is authorized only by a share flag that any command line can carry.

**Independent Test**: planted records (valid, missing, malformed, unknown field, expired, not yet valid, wrong provider,
wrong command, cap above the owner's share) against the mock provider with the spy; only the valid one reaches the mock
adapter.

**Acceptance Scenarios**:

1. **Given** a mock-mode paid-route run with no `--authorization` record, **When** it starts, **Then** it exits 3 with
   `auth.missing`, the spy counts 0, and nothing is written except the refusal record.
2. **Given** a record whose `provider` is `local` and a command line with `--provider claude`, **When** it starts, **Then**
   it exits 3 with `auth.mismatch` naming `provider`.
3. **Given** a record whose validity window ended one second before now (an injected clock), **When** it starts, **Then**
   it exits 3 with `auth.expired`; a window starting in the future gives `auth.not_yet_valid`.
4. **Given** a record with a field the schema does not define, **When** it is read, **Then** it is refused with
   `auth.unknown_field` naming the field.
5. **Given** a record whose `cap_usd` is above the configured share for its `share`, **When** it is read, **Then** it is
   refused with `auth.over_share` (a study or run file cannot raise an owner-only cap).
6. **Given** a valid record, **When** the mock run starts, **Then** the run's `result.json` names the record's
   `authorization_id` and its SHA-256, and the spy counts the mock sends the run makes.
7. **Given** `--mock yes`, an offline variant, or `--dry-run yes`, **When** the run starts without a record, **Then** no
   record is required (nothing paid or local is sent).

---

### User Story 3 - Unknown command-line names are refused (Priority: P2)

An operator mistypes an option (`--dry-rn yes`, `--shares research`). Today the tool ignores it and runs live. With this
feature every command has a fixed list of names it accepts; any other name stops the run before anything else happens.

**Why this priority**: a silently ignored safety option turns a no-send intent into a send; R8F39 scope item "unknown keys
refused".

**Independent Test**: each command with one unknown name; the exit code is the usage code and the spy counts 0.

**Acceptance Scenarios**:

1. **Given** `fullsong --dry-rn yes`, **When** the tool starts, **Then** it exits 2 with `real.unknown_option` naming
   `dry-rn`, before the share is resolved, the run lock is taken or any file is written.
2. **Given** a name accepted by one command but not by another (for example `--pin-model` on `fullsong`), **When** that
   command starts, **Then** it is refused the same way.
3. **Given** a name repeated twice, **When** the tool starts, **Then** it exits 2 with `real.duplicate_option`.

---

### User Story 4 - Denied consent or a local choice never falls back to the cloud (Priority: P1)

An operator chooses the local model, or refuses cloud consent. The run must never switch to Claude (or from one remote
provider to another) to keep going; it stops with a clear reason instead.

**Why this priority**: R8F39-AC04 and the constitution's offline-default rule (no silent remote fallback, no silent
provider switch).

**Independent Test**: the mock provider factory with a local adapter that fails and a cloud adapter that must never be
built; and a consent store that denies the cloud destination.

**Acceptance Scenarios**:

1. **Given** `--provider local` and a local mock adapter that fails every request, **When** the run proceeds, **Then** the
   windows fail with the local failure code, the cloud adapter is built 0 times, and the result names the reason.
2. **Given** `--provider claude` and a consent store that has denied the Claude destination, **When** the run starts,
   **Then** it exits 3 with `consent.denied`, no adapter of any kind is built, and the spy counts 0.
3. **Given** an authorization record for provider `claude` and model A, **When** the chain would use model B or another
   provider (a planted swap), **Then** the send is refused with `auth.provider_swap` before transport, and the spy counts
   0 for the swapped send.

### Edge Cases

- A record file that is not valid UTF-8, not JSON, has a duplicate key, a non-integer where an integer is required or a
  number outside the exact integer range is refused with `auth.malformed` (MG-1024 JSON rules).
- A record larger than 64 KiB is refused with `auth.malformed` without being parsed.
- A record that names `mode: local_model` with provider `claude` (or `paid` with `local`) is refused with
  `auth.mismatch` naming `mode`.
- `--dry-run yes` together with `--authorization`: the record is validated and its verdict reported in `dry-run.json`,
  but nothing is sent (an operator can check a record without spending).
- `--preflight yes` (chore C27) keeps its current no-send behaviour and also reports the record verdict.
- The clock used for the validity window is the system UTC clock in real runs and an injected clock in tests; a record
  is never accepted when the clock cannot be read (`auth.clock_unavailable`).
- `fullsong --dry-run yes --variant offline` reports zero provider windows and a 0 USD worst case (exit 0).
- `spend-total` (read-only) needs no record and accepts only its own names.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `real_validation fullsong` MUST honour `--dry-run yes`: price every provider window and the run (worst case
  from the price table, `--max-tokens` and the input estimate), write `dry-run.json` (`mg.real.dry_run/1`) and stop
  before any provider, chain, key, spend file, key-ring ledger, opening-balance file, run lock, checkpoint or wire log
  is opened, taken or created. Exit 0 when
  accepted, 3 when refused.
- **FR-002**: The tool MUST provide a transport spy for tests: it counts provider chain builds, adapter sends and the
  process transport counters (attempts, host lookups, network objects) for one command run (reset at the start of the
  run, readable in process), and the run's result or dry-run record MUST report those counts as `transport_spy`. In a dry run every count MUST be 0; a non-zero count MUST fail the run with
  `real.dry_run_send`.
- **FR-003**: A test-only planted-send switch MUST exist that makes the dry-run path send exactly one request to the mock
  adapter, so the spy check can be shown to fail; it MUST be unreachable from the command line.
- **FR-004**: An authorization record `mg.auth/1` MUST be a JSON object with exactly these fields: `schema`
  (`mg.auth/1`), `authorization_id` (1..64 ASCII letters, digits, `-`, `_`), `mode` (`paid` or `local_model`),
  `provider` (`claude` or `local`), `model` (exact model id), `share` (`research` or `engineering` for `paid`; `none` for
  `local_model`), `cap_usd` (decimal string with at most 6 fraction digits, > 0 for `paid`, `0` for `local_model`),
  `commands` (non-empty list of command names), `not_before_utc` and `not_after_utc` (UTC timestamps,
  `not_before < not_after`, form `YYYY-MM-DDTHH:MM:SSZ` with optional `.mmm`), `approved_by` (1..64 characters), `approval_quote` (1..2000 characters) and
  `approved_utc`. Any other field MUST be refused (`auth.unknown_field`), any missing field MUST be refused
  (`auth.missing_field`).
- **FR-005**: Every command that can send to Claude or to a local model (`fullsong`, `bench`, `aisong`, `production`,
  `resume`, `resolve` with its retry decision, `connect`) in a non-mock, non-dry-run, non-offline, non-preflight run MUST
  require `--authorization <file>` and MUST validate the record before the run lock, share resolution, key access or chain
  building; a refusal MUST exit 3 with one of `auth.missing`, `auth.malformed`, `auth.unknown_field`,
  `auth.missing_field`, `auth.mismatch`, `auth.expired`, `auth.not_yet_valid`, `auth.over_share`,
  `auth.clock_unavailable`, naming the field.
- **FR-006**: Mock runs MUST validate a record when one is given and MUST require one when `--require-authorization yes`
  is given, so every refusal is testable on the mock adapter without a real key.
- **FR-007**: A record MUST NOT be able to raise a cap: `cap_usd` above the configured share for `share` MUST be refused
  (`auth.over_share`; equal is accepted; compared in exact micro-USD integers); the run's effective cap is the minimum of the record's `cap_usd`, `--cap` and the share.
- **FR-008**: The run's `result.json` (and `dry-run.json`) MUST name the record's `authorization_id`, its SHA-256 over
  the exact file bytes and the verdict; the record's approval quote MUST NOT be copied into wire logs.
- **FR-009**: Every command MUST accept only the common option names (Clarifications) and its own option names; an unknown name MUST exit 2 with
  `real.unknown_option` and a repeated name with `real.duplicate_option`, before any other action.
- **FR-010**: A run MUST NOT fall back from a local provider to Claude, nor switch between remote providers or models: a
  provider or model different from the one named on the command line and in the record MUST be refused before transport
  with `auth.provider_swap`.
- **FR-011**: A denied cloud consent MUST stop the run with `consent.denied` before any adapter is built; the consent rule
  (`consentRequired`) MUST keep failing closed for an unknown provider kind, with a unit test for each provider kind and
  action.
- **FR-012**: A single Qt-free validator for `mg.auth/1` MUST live in the composition core so the evidence kit (MG-1043)
  and the developer tool use the same rules; it MUST take the clock as a parameter.
- **FR-013**: All tests MUST use mock adapters, planted records with obviously fake values and an injected clock; no test
  reads a key file, a credential store or a key environment variable, and no test opens a network connection. The
  evidence is the CTest logs of `core.auth_record_parse`, `core.auth_record_check`, `core.consent_policy_table` and
  `test_real_validation_authz`.

### Key Entities

- **Authorization record (`mg.auth/1`)**: the written approval for one paid or local-model run: identity, mode,
  provider, model, share, cap, commands, validity window, approver, quote and approval time.
- **Authorization verdict**: `accepted` or a refusal code with the failing field; reported in the run record with the
  record id and SHA-256.
- **Transport spy counts**: chain builds, adapter sends, transport attempts, host lookups and network objects observed
  during one command run.
- **Dry-run record (`mg.real.dry_run/1`)**: the command, per-window and per-run worst cases, reasons, spy counts and
  authorization verdict when a record was given.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** (R8F39-AC01): a synthetic full-song dry run counts 0 sends, 0 chain builds and 0 transport attempts in 4 of
  4 commands with a dry-run option (`fullsong`, `bench`, `aisong`, `production`), and its record holds one worst case per
  provider window plus the run total.
- **SC-002** (R8F39-AC01 negative): with the planted send switch on, the dry-run check fails in 1 of 1 runs with
  `real.dry_run_send`.
- **SC-003**: 9 of 9 planted invalid records (missing, malformed, unknown field, missing field, wrong provider, wrong
  command, expired, not yet valid, over share) are refused with the expected code and 0 sends; 1 of 1 valid record is
  accepted and named in the result.
- **SC-004**: an unknown or repeated option is refused with exit 2 and 0 sends on every command (8 of 8 commands: resume, resolve, fullsong, bench,
  connect, aisong, production, spend-total).
- **SC-005** (R8F39-AC04): a failing local provider leads to 0 cloud adapter builds; a denied cloud consent leads to 0
  adapter builds; a planted provider or model swap is refused with 0 sends of the swapped request.
- **SC-006**: no test in this feature reads a key, a credential or a key environment variable, and the process transport
  counters stay 0 in every test (checked by each test).

## Assumptions

- The share amounts and caps stay as configured today (`real_validation.h`); MG-1079 makes them configurable. This
  feature only refuses a record above them.
- The authorization record is a file prepared by the operator and quoted from the owner's approval; this feature checks
  its form and limits, not the truth of the quote (that stays a human review step).
- The evidence kit adopts the validator in its own feature (MG-1044 or later); this feature does not edit
  `tools/evidence/kit` (another slot's files). The kit keeps refusing `paid` and `local_model` until then.
- The paid lane runs on frozen binaries; nothing here changes them. The new requirement for `--authorization` applies to
  builds from this branch only, after X06.
- `--key-file` remains unread in key-ring runs (chore C15); this feature does not change key handling.
