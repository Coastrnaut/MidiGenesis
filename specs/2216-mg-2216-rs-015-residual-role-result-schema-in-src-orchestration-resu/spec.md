# Feature Specification: MG-2216 Claims in the role result (RS-015 residual)

**Feature Branch**: `feat/r7-g046-mgl` (spec directory `2216-mg-2216-rs-015-residual-role-result-schema-in-src-orchestration-resu`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-2216: RS-015 residual: the role result schema has no claims field. A versioned role result schema mg.role.result/2 adds an optional `claims` list (a statement the role makes about its own result, the evidence it cites, an optional bar and track), validated and cleaned like findings and returned with the ingested result; mg.role.result/1 stays byte-identical, and a /1 result that carries claims is still refused as an unknown field. Offline."

## Clarifications

### Session 2026-12-21

Autonomous run: answers are documented reversible defaults chosen under the owner's standing instruction, not owner approvals.

- Q: Do claims change the accepted result's hash? → A: No; the result hash stays the hash of the note patch, because claims change no note (FR-005).
- Q: Are claims written into the task result event journal in this feature? → A: No; they are returned with the ingested result only; journaling them is a later change with its own id (Assumptions).
- Q: Which test name stands for the ledger's planned `backlog.cap_0575.ac01`? → A: `core.mg2216_role_result_claims`, a Qt-free core test named for the id; the ledger's planned name is a placeholder (SC-004).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A role states what its change achieves, with its evidence (Priority: P1)

A musician asks a role agent (for example the bass specialist) to change a section. Besides the summary, findings and note patch, the role can now state claims about its own result ("the bass lands on the kick in bars 5-8") and cite the evidence it relied on ("kick positions read from the drum track"). The claims arrive cleaned and bounded with the accepted result, so the musician can see what the role asserts and check it, instead of the assertion being lost or mixed into the free-text summary.

**Why this priority**: RS-015 found that the role result schema has nowhere to put a claim; the schema is the only channel the role answers through.

**Independent Test**: `core.mg2216_role_result_claims` ingests planted /2 results with and without claims.

**Acceptance Scenarios**:

1. **Given** a /2 result with two claims inside the task scope, **When** it is ingested, **Then** it is accepted (or summarized when the patch is empty) and the result carries the two claims, text and evidence cleaned like finding messages, in the order given.
2. **Given** a /2 result without a `claims` field, **When** it is ingested, **Then** it is handled exactly as the same /1 result (same outcome, patch, findings and result hash) and carries no claims.
3. **Given** a /2 claim naming a bar or track outside the task scope, an empty or over-long text or evidence, or more than 64 claims, **When** it is ingested, **Then** the result is quarantined with an `ingest.claim` issue (or `ingest.oversized` for the count) that points at the claim.

---

### User Story 2 - Existing results and prompts keep their bytes (Priority: P1)

Existing providers, prompts and stored experiments use mg.role.result/1. Nothing they send or receive changes.

**Why this priority**: Prompts that embed the /1 schema are part of recorded runs; changing their bytes would break reproduction.

**Independent Test**: same test: the /1 schema text hash is unchanged and a /1 result with `claims` is refused.

**Acceptance Scenarios**:

1. **Given** the published /1 schema, **When** its canonical text is hashed, **Then** the hash equals the value recorded before this feature.
2. **Given** a /1 result that carries a `claims` field, **When** it is ingested, **Then** it is quarantined with `ingest.schema` (unknown field, closed object), as before.

### Edge Cases

- Unknown schema id (neither /1 nor /2): `ingest.schema`, as before.
- A claim with no bar and no track: allowed (about the whole result).
- An empty `claims` array: allowed, handled exactly like an absent field (no claims returned).
- A claim bar, when present, must be inside the task scope like a finding bar; there is no "no bar" sentinel value.
- Control characters in text or evidence: cleaned like finding messages.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST publish a role result schema `mg.role.result/2`: the /1 fields unchanged plus an optional `claims` array of closed objects `{text, evidence, bar?, track?}`; `text` and `evidence` are required strings.
- **FR-002**: The /1 schema text MUST stay byte-identical; a /1 result with `claims` MUST be refused as before.
- **FR-003**: Ingestion MUST choose the schema by the result's `schema` value and validate the claims: at most 64 claims (`ingest.oversized` at `/claims`), `text` and `evidence` 1..500 bytes each, `track` at most 64 bytes, and bar and track inside the task scope like findings (`ingest.claim` at `/claims/<i>/<field>`).
- **FR-004**: Accepted and summarized results MUST return the claims cleaned like finding messages, in order; quarantined results return none.
- **FR-005**: A /2 result without claims MUST give the same outcome, findings, patch and result hash as the same content under /1; claims never enter the result hash.
- **FR-006**: Offline, Qt-free core; no provider.

### Key Entities

- **Claim**: a statement a role makes about its own result (`text`), the evidence it cites (`evidence`), an optional bar (1-based) and track.
- **Role result /2**: the /1 role result plus the optional claims.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 valid /2 cases (with claims, without claims, claims with neither bar nor track) are accepted with the expected claims.
- **SC-002**: 5 of 5 invalid claim cases (bar out of scope, track out of scope, empty text, over-long evidence, 65 claims) are quarantined with the named issue code and path.
- **SC-003**: The /1 schema hash is unchanged and 1 of 1 /1-with-claims case is refused.
- **SC-004**: A planted fault (claims dropped from the accepted result) fails the test.

## Assumptions

- Claims are recorded and shown, not checked against the song in this feature (checking a claim's truth would be a later id).
- Prompts and the GUI keep asking for /1; adopting /2 in a prompt is a later change with its own id.
- Claims are not written to the task result event journal in this feature.
