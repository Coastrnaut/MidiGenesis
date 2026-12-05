# Feature Specification: Audit telemetry fields and audit export

**Feature Branch**: `feat/mg-677-audit-telemetry`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-677 (R6-043), preamble S1. Audit telemetry fields and audit export. Why: theme T9 (Telemetry and budget); informs paper reasons C11-R3, C11-R4 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: telemetry needed by E13 exists (C11-R3). Acceptance scenarios: new fields present for mock calls; export contains no prompt text or credentials; `studio audit export` gives byte-identical output twice and exits 3 on an unwritable path. Failure that must be detectable: any field missing or export leaks content."

## Context

The session audit already records, per provider call, the measured latency, the provider's own stop reason and the
cache-creation and cache-read token counts (audit format 2). Experiment E13 (telemetry and stored-attempt mining, owned
by R6-046) also needs to know, for local models, which runtime served the call, in which weight format and at which
quantisation, and it needs the audit as a content-free, machine-readable export with one summary row per model
configuration. This feature adds exactly that and nothing else: it contacts no provider and changes no offline behaviour.

## Clarifications

### Session 2026-12-05

- Q: Content in export? → A: Never; counts and codes only (FR-008: no prompt or answer text, tool names or arguments,
  transcript, request id, hash or credential).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD (FR-013, SC-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Local-model telemetry on every audit record (Priority: P1)

An experiment runner records a session (mock, replay, local or cloud provider). Every audit record now also says the
provider class (`mock`, `replay`, `local`, `cloud` or `offline`), which runtime served the call, the weight format and
the quantisation of the model. For a local model these are the values the
run declared; for a mock, replay or cloud provider they are `not_applicable`; for a local model whose values were not
declared they are `unknown`. Nothing is probed or guessed, and no request is sent to learn them.

**Why this priority**: E13 cannot compare local configurations without these fields; they are the missing telemetry of
C11-R3.

**Independent Test**: `core.r6_audit_fields` records mock calls through the audit recorder and checks every field on
every record, the write/read round trip and the values for each provider class.

**Acceptance Scenarios**:

1. **Given** a session recorded over a mock provider, **When** the audit is written, **Then** every record carries
   `provider_class` `mock` and `runtime`, `weight_format` and `quantisation`, each `not_applicable`, beside all format 2 fields unchanged
   (latency, raw stop reason, cache-creation and cache-read tokens).
2. **Given** a session over a local provider whose run declared runtime `llama.cpp`, weight format `gguf` and
   quantisation `Q4_K_M`, **When** the audit is written, **Then** every record carries exactly those three values.
3. **Given** a session over a local provider with no declaration, **When** the audit is written, **Then** the three
   fields are `unknown` (never empty, never a guess).
4. **Given** an audit written before this feature (no such fields), **When** it is read, **Then** it is accepted,
   the three telemetry fields read as `unknown` and the provider class is derived from the stored provider kind, mock
   flag and provider name; the audit format version is unchanged (2).
5. **Given** a declared value that contains a secret-like string or a personal path, **When** the audit is written,
   **Then** the value is redacted before it is stored.
6. **Given** sessions over a replayed audit, a cloud provider and the offline provider, **When** the audits are
   written, **Then** their records carry `provider_class` `replay`, `cloud` and `offline` respectively and the three
   telemetry fields `not_applicable`, even when a local-model declaration is set.

---

### User Story 2 - Content-free audit export with a per-configuration summary (Priority: P1)

A person or agent runs `studio audit export <audit file> --out <file>` and gets the audit as JSON lines: one line per
call (provider, provider class, model, runtime, weight format, quantisation, stop reason, failure code, token counts,
cost in USD, milliseconds), followed by one summary line per configuration (calls, failures, token totals, cost and
time totals). The export carries counts and codes only: never prompt or answer text, tool arguments, transcripts,
request ids, hashes or credentials, even when the audit holds an opt-in transcript. The command answers with the
studio JSON envelope whose result holds the same calls and summary rows and the output's size and sha256.

**Why this priority**: E13 reads the export; without it the new fields are not usable by experiment runners.

**Independent Test**: `cli.r6_audit_export` runs the shipped command on a committed audit fixture twice and compares
bytes, scans the output for planted content, and checks the exit codes.

**Acceptance Scenarios**:

1. **Given** an audit file with mock calls, **When** `studio audit export AUDIT --out F --json` runs, **Then** it exits
   0, F holds one JSON line per call sorted by sequence number followed by summary lines sorted by configuration, and
   the envelope result lists `calls` with `provider`, `class`, `stop_reason`, `tokens`, `usd` and `millis` and a
   `summary` array.
2. **Given** the same audit, **When** the export runs twice to two output files, **Then** the two files are
   byte-identical and the two envelopes are identical.
3. **Given** an audit whose records include an opt-in transcript with planted prompt text, answer text, tool arguments
   and an API-key-like string, **When** it is exported, **Then** none of the planted strings appears in the output file
   or in the envelope.
4. **Given** an output path whose folder does not exist, **When** the export runs, **Then** it exits 3 and writes
   nothing.
5. **Given** no audit file argument, **When** the export runs, **Then** it exits 2 (usage).
6. **Given** an audit file that does not exist or is encrypted for a Windows user, **When** the export runs, **Then**
   it exits 3; **Given** a file that is not a session audit, **Then** it exits 4 (parse).
7. **Given** mock or replay calls, **When** exported, **Then** their `usd` is 0; **Given** a cloud or local call with
   no price supplied, **Then** its `usd` is `null` (unknown, never zero); **Given** a price supplied for its model,
   **Then** `usd` is the user-priced estimate.
8. **Given** an output file that already exists, **When** the export runs without `--overwrite`, **Then** it exits 7
   and the file keeps its bytes; **Given** `--dry-run`, **Then** it exits 0, writes nothing and reports the bytes and
   sha256 it would write.

### Edge Cases

- An audit with zero records exports an empty call list and an empty summary (exit 0); the file is empty.
- An output file that already exists is refused (exit 7, existing target) unless `--overwrite` is given, as for every
  studio output.
- `--dry-run` runs every check and writes nothing; the result still reports the bytes and sha256 that would be written.
- Failed calls appear as call lines with their failure code and count as failures in the summary.
- An audit whose record cap overflowed exports the stored records and reports the overflow count in the result and
  as a warning.
- Unknown latency (format 1 audits) is exported as `null` and left out of the time total, which states how many calls
  it covers.
- The export needs no song: `--project` and `--input` are optional for this command.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every session audit record MUST carry the fields `provider_class`, `runtime`, `weight_format` and
  `quantisation`, always written, never empty. `provider_class` is `replay` for a replayed session, `mock` for any
  other mock, `local` for a loopback local-compatible provider, `cloud` for Claude and approved remote compatible
  endpoints, and `offline` for the offline provider.
- **FR-002**: The values MUST be the run's declared local-model configuration for local providers, `not_applicable` for
  mock, replay and cloud providers, and `unknown` for a local provider without a declaration; no request MAY be sent to
  find them.
- **FR-003**: Declared values MUST be secret-redacted and path-redacted before they are stored.
- **FR-004**: All audit format 2 fields MUST keep their names, meanings and values; the format version stays 2 and
  audits without the new fields MUST still be read (fields `unknown`).
- **FR-005**: The privacy guide's recorded-field table MUST list the new fields so that `docs.audit_fields` stays green.
- **FR-006**: `studio audit export <audit file> --out <file>` MUST write the audit as JSON lines: call lines (sorted by
  sequence number) then per-configuration summary lines (sorted by the canonical JSON text of their configuration),
  each line canonical JSON with sorted keys and a newline after every line.
- **FR-007**: A configuration MUST be the tuple provider, provider class, model, runtime, weight format, quantisation.
- **FR-008**: The export MUST contain counts, codes and identities only (provider and model names, stop reason and
  failure codes, the four telemetry fields), each copied string secret- and path-redacted and at most 64 characters:
  no prompt or answer text, tool names or arguments, transcript, request id, hash or credential.
- **FR-009**: The export MUST be deterministic: the same audit gives byte-identical files and envelopes.
- **FR-010**: The command MUST answer with the studio JSON envelope; result: `calls`, `summary`, `output`
  ({format, bytes, sha256, written}) and `outcome` `exported`.
- **FR-011**: Exit codes MUST come from the one studio exit-code table: 0 ok, 2 usage, 3 I/O (unwritable output,
  missing or encrypted audit), 4 parse (not a session audit), 7 existing output; no new code.
- **FR-012**: Cost MUST be 0 USD for mock and replay calls and `null` (unknown) for others unless prices are supplied
  with the request; a supplied price gives the user-priced estimate.
- **FR-013**: The feature MUST stay offline: zero outbound connections, 0 USD, no provider contacted.
- **FR-014**: Committed fixtures, goldens and evidence MUST hold no credential, key-like literal or user home path
  (planted key-like strings are assembled at test run time).

### Key Entities

- **Audit record**: one provider call of a session audit; gains provider class, runtime, weight format and quantisation.
- **Local model declaration**: the runtime, weight format and quantisation a run declares for its local model.
- **Export call line**: content-free view of one audit record.
- **Configuration summary**: aggregate over all calls of one configuration.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of audit records written in `core.r6_audit_fields` carry the four new fields and every format 2
  field (0 missing).
- **SC-002**: 0 planted content strings (prompt, answer, tool argument, key-like string) appear in the export file or
  envelope in `cli.r6_audit_export`.
- **SC-003**: Two exports of the same audit are byte-identical (sha256 equal) in `cli.r6_audit_export`.
- **SC-004**: The export to an unwritable path exits 3 and writes 0 bytes in `cli.r6_audit_export`.
- **SC-005**: 0 outbound connections and 0 USD spent by `core.r6_audit_fields` and `cli.r6_audit_export` (mock
  providers and local files only).

## Assumptions

- The local-model declaration comes from the host that sets up the run (for example from the local server's model
  listing it already showed the person); this feature stores it but does not read it from any server.
- Cloud providers have no user-visible runtime or quantisation, hence `not_applicable`.
- Evidence logs for the two named tests go under `.autonomy/evidence/MG-677/`.
- Predecessors R6-001 (bootstrap) and R6-061 (studio CLI core) are on main.
