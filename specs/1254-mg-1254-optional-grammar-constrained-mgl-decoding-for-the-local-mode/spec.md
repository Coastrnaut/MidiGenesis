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
the studio refuses the request before anything is recorded or sent and says why (FR-010). The option is off by default, and with it off nothing about requests changes.

## Clarifications

### Session 2026-12-12

Resolved autonomously with reversible documented defaults (owner standing rule: work autonomously; no questions held).

- Q: Which backends support it? → A: A local server on this computer that the person says takes a GBNF grammar in the
  request field `grammar`. The llama.cpp server documents that field. LM Studio's documentation (checked 2026-12-12)
  describes only JSON-schema output for its OpenAI-compatible route and no grammar field, so LM Studio is not marked as
  supporting it. Nothing is probed. Claude and remote servers never support it. (Connect work, 2026-12-12; sources: the
  llama.cpp `grammars/README.md` and lmstudio.ai/docs/developer/openai-compat/structured-output.)
- Q: Where does a person switch it on? → A: In the AI settings page, group "Local model": "This server accepts a GBNF
  grammar" and "Constrain plans to the MGL grammar". Both are saved and both are off by default. A new server address
  clears the first, because it was said about the old server.
- Q: Which requests are constrained? → A: The plan request of the AI song flow and its one repair request: the only
  studio requests that ask a local model for a whole MGL plan. A constrained reply that was cut off is not continued,
  because the grammar describes a whole plan and not the rest of one.
- Q: What happens when the option is on and the connected model takes no grammar? → A: The studio refuses the plan
  request before anything is recorded or sent, says why and what to do, and offers the usual choices. It does not send
  the request without the grammar, and it does not change the provider or the model.
- Q: Which grammar is sent? → A: The MG-724 grammar, id `midigenesis.mgl.grammar.v1`, in the format the backend takes:
  GBNF for the local server, ISO 14977 EBNF otherwise (mock backends). Both are generated from the one production table.
  Its SHA-256 goes with it, so the run record can name exactly which text was used.
- Q: Is there a command-line option? → A: No. No `studio` command asks a local model for an MGL plan.
- Q: What does the run record hold? → A: `constrained` = `on` (grammar sent), `off` (option off) or `unsupported` (option
  on, backend without support: no grammar sent), plus the grammar id and SHA-256 when on, and the announcement text when
  unsupported.
- Q: How is "no silent switch" met? → A: In the studio by the refusal above. In the library function, for other callers,
  with the option on and no backend support the run continues unconstrained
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

The record that says `off` is the library function's; the studio stores no record for a request without a grammar (FR-013).

**Independent Test**: With the option off (default) the prepared request is byte-for-byte the request without this
feature: its audit digest equals the digest of the same request built without the option, and the existing request
body goldens still pass (AC-2).

**Acceptance Scenarios**:

1. **Given** the default option, **When** the request is prepared for any backend, **Then** no grammar is attached, the
   record says `off` and the request digest is unchanged.

---

### User Story 3 - Unsupported backend is announced (Priority: P2)

This story is about the library function; the studio refuses (FR-010).

**Independent Test**: The option on with a mock backend without support: no grammar in the request, the record says
`unsupported` with the announcement "Grammar-constrained decoding is not available on this model server; this run is not
constrained.", and the request went to the same backend (AC-3).

### Edge Cases

- Option on and a cloud provider (Claude), a server on another computer or the offline route: treated as a backend without support
  (refused in the studio, no grammar); the offline route sends nothing anyway.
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
- **FR-004**: With the option on and a backend without support, the studio MUST refuse (FR-010). A caller of the library function that goes
  on without the grammar MUST announce it, and the request MUST carry no grammar. Neither may switch provider.
- **FR-005**: The run record (`mg.grammar_decoding/1`) MUST state `constrained` = `on` with grammar id and SHA-256; it MUST NOT hold the
  grammar text. The states `off` and `unsupported` (with the announcement) belong to the library function: the studio stores no record
  for a request without a grammar (FR-013), and a refused request has no record. (Narrowed 2026-12-30: the studio refuses instead of
  going on without the grammar, so it never writes `unsupported`.)
- **FR-006**: The audit request digest MUST include the grammar's SHA-256 only when a grammar is attached.
- **FR-007**: Only the OpenAI-compatible route to a server on this computer may advertise grammar support, and only when
  the person has stated it. Without an attached grammar the request body MUST stay byte for byte as before.
- **FR-009**: Both settings MUST be saved with the local model's settings, MUST default to off, and MUST add nothing to the
  stored settings while off. A changed server address MUST clear the statement about the server.
- **FR-010**: With the option on and a model that takes no grammar, the studio's plan route MUST refuse before anything is
  recorded or sent, and MUST NOT run without the grammar or on another provider or model.
- **FR-011**: A provider MUST refuse a request that carries a grammar of a format it does not take.
- **FR-012**: The GBNF text MUST be generated from the MG-724 production table and MUST accept every sentence of that
  table. It may accept more than the parser does, so a constrained reply is still parsed and validated.
- **FR-013**: The workspace record of a constrained plan request MUST hold the record of FR-005; an unconstrained one
  stays as before.
- **FR-008**: The core part stays free of Qt and network code; tests use mock backends only.

### Key Entities

- **Grammar option**: on/off per run, default off.
- **Attached grammar**: id, format (`iso-14977-ebnf` or `gbnf`), text, SHA-256.
- **Constrained-decoding record**: constrained state, grammar id and SHA-256 (on), announcement (unsupported).
- **Backend grammar support**: a capability the backend advertises (default not supported).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With support and the option on, 1 of 1 requests carries the grammar whose text equals the generated MGL
  grammar, and the record says on (AC-1).
- **SC-002**: With the option off, 100% of prepared requests have the unchanged digest and the existing body goldens
  pass (AC-2).
- **SC-003**: With the option on and no support, the studio sends 0 requests and shows 1 refusal; the library function
  gives 0 requests with a grammar and 1 announcement. 0 provider switches occur in both (AC-3).

- **SC-004** (AC-4): The GBNF text accepts 100% of the plan sentences of the production table, read by a checker that is
  independent of the generator, and refuses text around a plan.
- **SC-005** (AC-5): With the option on and no support, the studio sends 0 requests and records 0; with support, the request
  carries the GBNF text and the workspace record names it.

## Assumptions

- Not verified: no real server was contacted for this feature. The request field follows llama.cpp's documentation. The
  first run against a real server is the person's, and a server that ignores the field would answer unconstrained; the
  reply is parsed and validated either way.
- Grammar support is the person's statement. MidiGenesis cannot tell whether a server obeys the field.
