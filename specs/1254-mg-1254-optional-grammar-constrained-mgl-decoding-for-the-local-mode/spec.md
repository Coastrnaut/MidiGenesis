# Feature Specification: Optional grammar-constrained MGL decoding for the local model

**Feature Branch**: `1254-mg-1254-optional-grammar-constrained-mgl-decoding-for-the-local-mode` (spec directory; work
happens on the group branch `feat/mg-1227-1254-provider-audit`)

**Created**: 2026-12-12

**Status**: Draft

**Input**: Ledger MG-1254 (owner 2026-12-11 22:07 EST via PM, "Allocate as backlog now (Recommended)"; started in group
G-D on 2026-12-12): "Optional grammar-constrained decoding of MGL for the local model where the backend supports it
(grammar generated from MG-724), announced and off by default; the run record states on/off." Source group PG-30.
Nearest: MG-173 (local model), MG-724 (machine-readable MGL grammar).

## Context

A local model sometimes writes MGL that does not parse; each repair costs time. Some local inference servers can
restrict what the model writes to a grammar. MG-724 already generates the MGL text grammar from one production table.
This feature lets a person switch on grammar-constrained decoding for a local model run: when the server says it can
use a grammar, the request carries the generated MGL grammar and the run record says `constrained: on`; when it cannot,
nothing is added and the run says so. The option is off by default, and with it off nothing about requests changes.

## Clarifications

### Session 2026-12-12

Resolved autonomously with reversible documented defaults (owner standing rule: work autonomously; no questions held).

- Q: Which backends support it today? → A: None of the shipped routes advertise grammar support; only a mock backend
  does (the ledger names "mock backend only"). The live local route's request body is therefore not changed by this
  feature; a later feature can let a real server advertise support after its format is verified.
- Q: Which grammar is sent? → A: The MG-724 grammar, id `midigenesis.mgl.grammar.v1`, as its ISO 14977 EBNF text,
  together with its SHA-256 so the run record can name exactly which grammar was used.
- Q: What does the run record hold? → A: `constrained` = `on` (grammar sent), `off` (option off) or `unsupported` (option
  on, backend without support: no grammar sent), plus the grammar id and SHA-256 when on, and the announcement text when
  unsupported.
- Q: How is "no silent switch" met? → A: With the option on and no backend support the run continues unconstrained
  only after announcing it (the announcement is part of the run record and the run's messages); it never switches to
  another provider to find one that supports grammars.
- Q: Does the grammar change the request fingerprint? → A: Only when sent: the audit request digest includes the
  grammar's SHA-256 only when a grammar is attached, so every digest of a request without a grammar is unchanged.
- Q: Where does the person see the record and the announcement? → A: The run record is returned with the prepared
  request as JSON (`mg.grammar_decoding/1`: `constrained`, `grammar_id`, `grammar_sha256`, `announcement`); a run
  that uses the option writes it into its run output and shows the announcement line; the record never holds the grammar
  text itself (it is named by id and hash).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Constrain a local run to MGL (Priority: P1)

A person runs the local model with grammar-constrained decoding switched on and a backend that supports it. The request
carries the MGL grammar and the run record says `constrained: on` with the grammar id and hash.

**Independent Test**: A mock backend advertising grammar support records the request: it carries the grammar text equal
to the generated MGL grammar, and the run record says on (AC-1).

**Acceptance Scenarios**:

1. **Given** the option on and a backend that advertises grammar support, **When** the request is prepared, **Then** it
   carries grammar id `midigenesis.mgl.grammar.v1` with the generated text and SHA-256, and the record says `on`.

---

### User Story 2 - Off by default, nothing changes (Priority: P1)

**Independent Test**: With the option off (default) the prepared request is byte-for-byte the request without this
feature: its audit digest equals the digest of the same request built without the option, and the existing request
body goldens still pass (AC-2).

**Acceptance Scenarios**:

1. **Given** the default option, **When** the request is prepared for any backend, **Then** no grammar is attached, the
   record says `off` and the request digest is unchanged.

---

### User Story 3 - Unsupported backend is announced (Priority: P2)

**Independent Test**: The option on with a mock backend without support: no grammar in the request, the record says
`unsupported` with the announcement "Grammar-constrained decoding is not available on this model server; this run is not
constrained.", and the request went to the same backend (AC-3).

### Edge Cases

- Option on and a cloud provider (Claude) or the offline route: treated as a backend without support (announced, no
  grammar); the offline route sends nothing anyway.
- Option on and a mock backend with support: the record's announcement is absent, but a mock never counts as a real
  model (constitution); any evidence that names the record states the backend was a mock.
- The grammar text is large (the full EBNF); it is attached once per request, never to an offline route.
- A request that already carries a grammar is not given a second one (the option replaces nothing it did not set).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The option MUST default to off.
- **FR-002**: With the option on and a backend that advertises grammar support, the request MUST carry the generated
  MGL grammar (id, ISO 14977 EBNF text equal to the MG-724 export, SHA-256 of that text).
- **FR-003**: With the option off, the request MUST be identical to the request without this feature (no grammar, same
  audit digest, same body bytes).
- **FR-004**: With the option on and a backend without support, the request MUST carry no grammar and the run MUST
  announce it; it MUST NOT switch provider.
- **FR-005**: The run record (`mg.grammar_decoding/1`) MUST state `constrained` = `on` | `off` | `unsupported`, with
  grammar id and SHA-256 when on and the announcement when unsupported; it MUST NOT hold the grammar text.
- **FR-006**: The audit request digest MUST include the grammar's SHA-256 only when a grammar is attached.
- **FR-007**: No shipped route advertises grammar support in this feature; the live request body builders stay unchanged.
- **FR-008**: The core part stays free of Qt and network code; tests use mock backends only.

### Key Entities

- **Grammar option**: on/off per run, default off.
- **Attached grammar**: id, format (`iso-14977-ebnf`), text, SHA-256.
- **Constrained-decoding record**: constrained state, grammar id and SHA-256 (on), announcement (unsupported).
- **Backend grammar support**: a capability the backend advertises (default not supported).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With support and the option on, 1 of 1 requests carries the grammar whose text equals the generated MGL
  grammar, and the record says on (AC-1).
- **SC-002**: With the option off, 100% of prepared requests have the unchanged digest and the existing body goldens
  pass (AC-2).
- **SC-003**: With the option on and no support, 0 requests carry a grammar, 1 announcement is recorded, 0 provider
  switches occur (AC-3).

## Assumptions

- The person-facing control (a checkbox in the local model settings and a CLI option) is a follow-up; the option and the
  record are the seam they will use.
- Real local servers' grammar formats (for example GBNF) differ from ISO EBNF; translating to one is out of scope until a
  real backend is verified.
