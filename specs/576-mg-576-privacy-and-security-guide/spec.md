# Feature Specification: MG-576 Privacy and security guide

**Feature Branch**: `576-mg-576-privacy-and-security-guide`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-576 Privacy and security guide: Update provider data flow, transcript retention, archive exclusions and credential controls. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Threat model and tests aligned; no blanket retention promises. Preserve existing functionality and approved Round 3 decisions."

## Divergence note

MG-576 names MG-575 as its predecessor (done in this branch, not yet recorded); the formal chain runs through MG-571,
which is not recorded. This documentation feature uses only behaviour implemented and tested on main. It updates the
existing MG-144 threat register (new Round 3 threats with existing tests) instead of writing a second threat model,
and updates `docs/security.md` with a pointer instead of duplicating it.

## Clarifications

### Session 2026-12-01

Resolved autonomously with documented, reversible defaults; no owner blocker.

- Q: Where does the guide live, and does it replace docs/security.md? → A: `docs/guides/privacy-security.md`; `docs/security.md` keeps its Round 1/2 reference content and gains one Round 3 section linking the guide.
- Q: Which threats count as "Round 3 threats" the guide must list? → A: Every register threat with id T26 or higher (all added by this feature), plus the existing privacy threats T09, T10, T11 and T25 that the guide's sections rely on.
- Q: How does the checker match guide test citations to the register? → A: A `## Threat model alignment` table (Threat | What could go wrong | Tests); each backticked test in the Tests cell must appear in that threat's register mitigations.
- Q: Which phrases count as retention promises? → A: The provider-privacy blanket list plus "permanently deleted", "permanently erased", "completely erased", "cannot be recovered", "no copies remain", "no copy remains", "gone forever", "securely erased", "erased everywhere", "deleted everywhere", allowed only on a line containing "not", "can remain", "may remain" or "cannot reach".
- Q: How are open (planned) threats shown? → A: Listed as open with the feature that owns them; the guide never calls them mitigated.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Know where my data goes when I use a provider (Priority: P1)

A musician enabling Claude or a local server wants to see, step by step, what leaves the computer, what is redacted,
what is kept locally and by whom.

**Why this priority**: The scope names the provider data flow first; it is the basis of informed consent.

**Independent Test**: The data-flow section lists the pipeline steps in the order the factory builds them, and what
is sent and never sent; each step is backed by a source fact that the checker resolves.

**Acceptance Scenarios**:

1. **Given** the guide, **When** the reader follows a request, **Then** the order of layers matches the provider factory
   and each layer's effect is stated.
2. **Given** the guide, **When** the reader asks what is never sent, **Then** keys, audio, project files and paths are
   listed, and private tracks or regions are stated as withheld.

---

### User Story 2 - Control transcripts and know what retention really means (Priority: P1)

A musician wants to switch transcripts on or off, set retention and delete them, and understand that deletion in
MidiGenesis cannot reach copies in earlier backups, exports or the provider's own systems.

**Why this priority**: Acceptance requires no blanket retention promises.

**Independent Test**: The retention section states default off, the 1..365 day range, expiry fixed at save, what
deletion does and what it cannot do, for both transcript mechanisms; the checker rejects blanket retention promises.

**Acceptance Scenarios**:

1. **Given** transcripts are deleted, **When** the reader asks whether the text is gone everywhere, **Then** the guide
   says copies can remain in earlier backups or exports and on the provider's side under its own terms.
2. **Given** the guide, **When** a sentence promises permanent erasure or zero retention, **Then** the checker fails.

---

### User Story 3 - Share a project without leaking transcripts or credentials (Priority: P1)

A musician exports a portable archive or backup to share and wants to know what is excluded.

**Independent Test**: The archive section names the excluded tables rule and the archive transcript policy with tests.

**Acceptance Scenarios**:

1. **Given** a default archive, **When** it is shared, **Then** the guide states it carries no transcript and no
   credentials, and how a protected archive keeps ciphertext only.

---

### User Story 4 - Manage credentials safely (Priority: P2)

A musician stores a Claude key in Credential Manager or a key file and wants to know where keys live, how they are
masked and redacted, and that projects never hold them.

**Independent Test**: The credential section's statements are backed by source facts.

**Acceptance Scenarios**:

1. **Given** the guide, **When** the reader checks the workspace, **Then** it states no credentials, keys, account
   e-mail addresses or personal paths are stored there.

---

### User Story 5 - Reviewer checks the threat model against tests (Priority: P2)

A reviewer wants every Round 3 privacy and security threat to map to existing automated tests.

**Independent Test**: The guide's threat table lists register threat IDs; each cited test is one of that threat's
register tests; the Round 3 threats added to the register all appear in the guide; the register's own checker passes.

**Acceptance Scenarios**:

1. **Given** the threat register, **When** a Round 3 threat is added without a guide row, **Then** the guide checker fails.
2. **Given** the guide, **When** it cites a test the register does not list for that threat, **Then** the checker fails.

### Edge Cases

- Cipher unavailable (core-only build): nothing is stored, no plaintext fallback.
- Roaming Windows profile: ciphertext may open on another computer of the same account; stated, not hidden.
- Open threats (planned mitigations) are shown as open, not as mitigated.
- Older MG-179 transcript files in the application data folder are a separate mechanism with their own controls.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The guide MUST describe the provider data flow in factory order, what is sent, what is never sent and
  where each piece is kept (MidiGenesis, local server, provider).
- **FR-002**: The guide MUST describe transcript retention for both mechanisms (workspace vault and older per-session
  files): default off, retention range, expiry, deletion, encryption scope and what deletion cannot reach.
- **FR-003**: The guide MUST describe archive, backup and export exclusions (transcript tables, credentials) and the
  protected-archive option.
- **FR-004**: The guide MUST describe credential controls: Credential Manager, key file, precedence, masking, redaction,
  no credentials in projects, settings migration.
- **FR-005**: The guide MUST describe audit records (hash-only, append-only, no text) and their limits.
- **FR-006**: The guide MUST contain a threat table of register threat IDs with tests; the checker MUST verify each ID
  exists, each cited test is listed for that threat in the register, and every Round 3 threat of the register appears.
- **FR-007**: The threat register MUST gain Round 3 threats (workspace transcripts, archive exclusion, reopen without
  requests or consent, durable budget, in-app tool use, workspace audit, context minimization) whose mitigations cite
  existing registered tests; the generated threat model MUST be regenerated.
- **FR-008**: The register checker MUST recognise tests registered in `tests/*.cmake` and workspace QtTest stems.
- **FR-009**: The guide MUST NOT contain blanket retention or privacy promises; the checker MUST reject
  retention-promise phrases ("permanently deleted", "cannot be recovered", "no copies remain", ...) unless the same
  line qualifies them.
- **FR-010**: Every source fact (file, symbol, test, code) MUST resolve, with a negative self-test per rule.
- **FR-011**: `docs/security.md` MUST link the guide; no duplicated content.

### Non-functional requirements

- **NFR-001**: Plain language; offline standard-library checks; no product code change.
- **NFR-002**: Existing threat checker negative tests keep passing.

### Non-goals

- No new mitigations or code; no new provider statements (the privacy notice remains the source of provider terms).
- No legal or compliance claims.

### Error states the guide must explain

`privacy.raw_media`, `payload.mismatch`, `response.injection`, `response.unexpected_tool`, `consent.revoked`,
`net.offline`.

### Data ownership

The person owns the workspace and its transcripts; MidiGenesis keeps nothing remotely; provider-side retention is the
provider's.

### Key Entities

- **Guide**: `docs/guides/privacy-security.md`.
- **Threat row**: ID, threat summary, tests (subset of register tests).
- **Register threat** (existing schema): id, STRIDE category, area, asset, entry point, threat, likelihood, impact,
  mitigations with tests.

## Success Criteria *(mandatory)*

- **SC-001**: Checker 0 defects; all facts resolve.
- **SC-002**: 100% of Round 3 register threats appear in the guide with at least one test each.
- **SC-003**: `governance.threat_model` passes with the regenerated model; 0 stale lines.
- **SC-004**: 0 blanket retention promises in the guide (checker).
- **SC-005**: Negative self-test detects every seeded defect class, including the threat and retention classes.

## Assumptions

- Threat IDs continue from T26; existing T01..T25 are unchanged.
- No external sources are needed (facts from code and the existing privacy notice); S960..S969 unused unless needed.
