# Feature Specification: MG-321 Content-addressed storage

**Feature Branch**: `worktree-agent-abdf3ed4e67dba437` (spec directory `321-mg-321-content-addressed-storage`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-321 Content-addressed storage: Deduplicate immutable score/plan/patch payloads using validated hashes. Acceptance: Identical objects reuse blobs, corrupt blobs detected, no collision assumption used as authorization. Content-addressed blob layer interface (Qt-free) with validated hashes, dedupe, corruption detection; hashes never used as authorization."

**Sequencing divergence**: Executed after MG-320 and ahead of the research phase MG-302..MG-316 (autocreator.md
section 7). No dependency on MG-302..MG-316 outputs. Design basis: ADR R3-0001, section "Identity, hashing and
authorization".

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults chosen under the owner's standing instruction, not owner approvals.

- Q: Is the kind part of an object's name? → A: Yes (MG-320 contentHash header), so the same bytes stored as a score
  and as a plan are two objects; reads may additionally require an expected kind.
- Q: What happens when content is re-stored while the stored copy is corrupt? → A: The store refuses with
  `ws.blob.corrupt` (it never silently replaces or "dedupes" against damaged bytes); repair is a recovery feature.
- Q: How is a collision demonstrated without a real one? → A: With an injected test hasher that names every payload
  identically; production always uses contentHash. No real collision is claimed.
- Q: Are blobs ever deleted by this layer? → A: No delete operation in this feature (immutable, append-only); retention
  and garbage collection are later features with explicit user control.
- Q: Is the in-memory store a production component? → A: It is the Qt-free reference implementation used by core
  tests and as a staging cache; persistence is the SQLite adapter (MG-323) implementing the same interface.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Saving many versions does not multiply storage (Priority: P1)

A musician saves hundreds of versions while only touching one track. Unchanged scores, plans, constraints and locks
are stored once and reused by every version that contains them.

**Independent Test**: Store the components of a version twice (second time stores nothing new); change only the score
and observe exactly two new objects (score and version envelope).

**Acceptance Scenarios**:

1. **Given** an object already stored, **When** stored again, **Then** the existing object is reused and reported as
   such.
2. **Given** a version differing only in its score, **When** stored, **Then** only its score and envelope are new.

---

### User Story 2 - Damaged data is reported, never returned (Priority: P1)

If stored bytes are altered (disk fault, manual tampering), reading them reports corruption rather than returning the
altered content, and a full verification lists every damaged object.

**Acceptance Scenarios**:

1. **Given** an altered object, **When** read, **Then** a corruption error is returned and no bytes.
2. **Given** a store with one altered object, **When** fully verified, **Then** exactly that object is listed.
3. **Given** an altered stored object, **When** the original content is stored again, **Then** the store refuses
   rather than treating it as already present.

---

### User Story 3 - A hash is a name, not a key to anything (Priority: P1)

Knowing or presenting a hash never grants access or skips checks: a store answers only for objects it holds, a
caller-supplied hash is recomputed, and two different contents that happened to share a name would be refused rather
than merged.

**Acceptance Scenarios**:

1. **Given** a hash from another workspace, **When** requested, **Then** "not found".
2. **Given** bytes with a claimed hash that does not match, **When** stored, **Then** refused.
3. **Given** a simulated collision (different bytes, same name), **When** stored, **Then** refused; the original stays.

### Edge Cases

- Empty payloads are valid objects; payloads above 64 MiB are refused (matches the MG-319 schema bound).
- Same bytes under different kinds are different objects (kinds never alias).
- A read can require an expected kind; a mismatch is refused.
- Concurrent writers storing the same content produce exactly one object.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The blob layer MUST store each payload under contentHash(kind, bytes) (MG-320) and return a reference
  (hash, kind, size) plus whether it was newly inserted.
- **FR-002**: A dedupe hit MUST byte-compare the stored copy and kind; differing content under the same name MUST be
  refused (`ws.blob.collision`); a corrupt stored copy MUST be reported (`ws.blob.corrupt`).
- **FR-003**: Reads MUST validate the hash format, recompute the hash of the stored bytes and optionally the expected
  kind; errors `ws.blob.bad_hash`, `ws.blob.not_found`, `ws.blob.corrupt`, `ws.blob.kind`.
- **FR-004**: `putExpected` MUST recompute and compare a caller-supplied hash (`ws.blob.hash_mismatch`).
- **FR-005**: Full verification MUST list every stored object whose bytes no longer match its name.
- **FR-006**: Payload size MUST be bounded (default 64 MiB, `ws.blob.too_large`).
- **FR-007**: The interface MUST be Qt-free, network-free and filesystem-free in the core, with a thread-safe in-memory
  reference implementation; the SQLite adapter (MG-323) implements the same interface.
- **FR-008**: No API MUST accept a hash as proof of permission or approval; documentation and tests MUST state and
  show this.

### Key Entities

Blob reference, put result, blob store interface, in-memory store, verification problem.

## Success Criteria *(mandatory)*

- **SC-001**: Identical content stored N times occupies one object (0 extra objects across 8 concurrent writers).
- **SC-002**: 100% of altered objects detected on read and by full verification.
- **SC-003**: 100% of simulated collisions and mismatched claimed hashes refused.
- **SC-004**: Tests pass in full and core-only builds.

## Assumptions

- Garbage collection of unreferenced blobs and quotas are later features (no silent deletion of history).
- SHA-256 collision resistance is assumed for practical deduplication, but correctness never depends on it: dedupe hits
  are byte-compared.
