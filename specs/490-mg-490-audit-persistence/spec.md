# Feature Specification: MG-490 Audit persistence

**Feature Branch**: `worktree-agent-afb2dbbf6867cc385` (spec directory `490-mg-490-audit-persistence`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-490 Audit persistence: store provider/model, request IDs/hashes, tool names, usage, outcome and candidate ID without raw transcript in the workspace (migration 0003_provider_audit; never editing 0001/0002; through the store port / writer queue). Acceptance: audit survives restart and links the exact musical result. Builds on MG-180 hash-only audit records and MG-485 provider attempts."

**Design basis**: autocreator.md section 5 ("Save all validated musical candidates, role decisions, task data, user
musical brief and minimal usage/provenance independent of optional provider transcripts"; "no transcript requirement
for restoration; hashes alone cannot replay AI outputs") and section 6 ("source provider and model" visible per
contribution). Builds on MG-180 (in-memory session audit: provider, model, schema/request/response hashes, tool
names, request id, usage, stop reason, failure) and MG-485 (provider attempts in the workspace).

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Which request is hashed: the one the caller built or the redacted one sent? → A: The same request the MG-180
  audit hashes (the layer sits at the MG-180 audit position, before privacy redaction), so the in-memory and the
  workspace records agree; the hash reveals nothing about the text.
- Q: What counts as "the exact musical result"? → A: The content-addressed result blob (score bytes) that the
  exchange produced; optionally the candidate row (MG-363) and the revision committed from it. Linking requires the
  blob to be stored.
- Q: Can an audit entry be deleted or edited? → A: No; entries are append-only minimal provenance (deleting a
  transcript in MG-492 never touches them). Only the one-time link is added later.
- Q: What outcome values exist? → A: completed, failed (provider or transport failure), refused (stopped before
  sending: budget, consent, validation, cancellation before the request).
- Q: What if the audit write fails? → A: The provider response is returned unchanged; the failure is counted and
  reported by the layer (`auditFailures()`), never hidden.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Know which model produced this music, days later (Priority: P1)

The musician reopens a song and looks at a passage an AI role wrote last week. The workspace still records which
provider and model answered, the request and response fingerprints, which tools were offered, the usage reported,
how the exchange ended, and the exact musical result it produced (the candidate or accepted version). None of the
prompt or answer text is stored for this.

**Why this priority**: The acceptance criterion; provenance must not depend on an optional transcript.

**Independent Test**: Record audited exchanges in a workspace file, link one to a committed version's score, close,
reopen and look the entry up by that score; the linked score is byte-identical.

**Acceptance Scenarios**:

1. **Given** audited exchanges in a workspace, **When** it is closed and reopened, **Then** every entry is present
   with identical fields and order.
2. **Given** an entry linked to a musical result, **When** the result is looked up, **Then** the entry is found from
   the result and the result's stored content matches its fingerprint exactly.
3. **Given** an audit entry, **When** its fields are inspected, **Then** no prompt text, answer text, credential,
   account e-mail or path is present.

---

### User Story 2 - Every provider exchange is audited automatically (Priority: P1)

Every request that goes through the shared provider pipeline with a workspace audit binding is written to the
workspace when it finishes, including refusals and failures, and is tied to its budget attempt when one exists.

**Acceptance Scenarios**:

1. **Given** a chain with a workspace audit binding, **When** a request succeeds, fails or is refused by the budget,
   **Then** one audit entry is stored per exchange with the outcome and failure code.
2. **Given** a chain that also has a workspace budget, **When** an exchange is audited, **Then** the entry names the
   provider attempt it belongs to.

---

### User Story 3 - Linking is strict (Priority: P2)

A result can be linked only to an audit entry that exists, only once, and only to musical content that is actually
stored; a link to missing content is refused.

### Edge Cases

- Linking an entry twice: refused (the first link stands).
- Linking to a result fingerprint that is not stored, a revision that does not exist, or a candidate that does not
  exist: refused, nothing changed.
- A request id that looks like a key is redacted before storage (MG-180 rule).
- More than 64 tool names, or over-long labels: refused (bounded rows) rather than truncated silently; the provider
  call itself is not affected by an audit storage failure, which is reported.
- Read-only workspace: auditing fails visibly; the exchange result is still returned to the caller.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The workspace MUST store one audit entry per provider exchange: session label, role, provider profile
  id, provider name and kind, mock flag, model, redacted request id, request-schema hash, request hash, response hash
  (success only), tool names, stop reason, outcome (completed, failed, refused), failure kind/code/status, reported
  usage (or that usage is unknown), optional provider attempt id, creation time.
- **FR-002**: Audit entries MUST NOT contain prompt text, response text, tool arguments, credentials, account e-mail
  or paths; there is no transcript field.
- **FR-003**: An entry MUST be linkable once to its musical result: a stored result fingerprint, plus optionally the
  candidate id and/or the committed revision id; every referenced item must exist.
- **FR-004**: Entries MUST be retrievable after restart in creation order, by session, by result fingerprint and by
  sequence number.
- **FR-005**: The schema change MUST be a new numbered migration (0003) with a pinned hash; 0001 and 0002 stay
  unchanged; version-2 workspaces upgrade in place.
- **FR-006**: The unified provider factory MUST be able to add a persistent-audit layer that writes each exchange
  through a port (writer queue in the studio), naming the MG-485 attempt when the chain also has a workspace budget.
- **FR-007**: Audit storage failures MUST NOT alter or block the provider response and MUST be reported to the host.

### Key Entities

- **Provider audit entry**: sequence, fields of FR-001, optional link (result hash, candidate id, revision id,
  link time).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of audited exchanges are present and identical after close and reopen.
- **SC-002**: For a linked entry, looking up by the result returns it and the stored result content re-hashes to the
  linked fingerprint (exact match).
- **SC-003**: 0 occurrences of prompt or answer text in the stored audit rows (checked against a known marker).
- **SC-004**: 100% of exchanges through an audited chain (success, failure, budget refusal) produce exactly one entry.

## Assumptions

- The musical result is identified by its content-addressed blob (MG-321) and optionally the revision committed from
  it; candidate rows come with MG-363 (task results), so candidate linking is supported by the schema and checked
  against the candidates table, but the studio does not create candidates yet.
- Audit is minimal provenance; raw transcripts are a separate opt-in feature (MG-491).
- Mock providers only in tests.
