# Feature Specification: MG-495 Provider privacy review

**Feature Branch**: `495-mg-495-provider-privacy-review`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-495 Provider privacy review (moved forward with recorded divergence; documentation + notice only, no code paths changed): verify current Anthropic API data retention and commercial terms pages and LM Studio local server behaviour (official docs, read-only); disclose actual data recipients and unknown retention; no blanket privacy or zero-retention claim. Deliverables docs/round3/research/provider-privacy-review.md, provider-specific notice docs/guides/provider-privacy-notice.md, and a checker test refusing blanket claims ('zero retention', 'never stored', 'fully private') unless quoted as a provider statement with a source ID. Sources S414-S419."

## Divergence note

MG-495 depends on MG-494 in the AutoCreator order. The lead moved it forward (2026-11-30) as documentation and a
user-facing notice only: no provider code path, consent flow or in-app disclosure text is changed here, because
another agent is changing provider code (MG-482..MG-484) concurrently. Code follow-ups found by this review are
listed for the owning features instead of being implemented.

## Clarifications

### Session 2026-11-30

Resolved autonomously with documented, reversible defaults.

- Q: What exactly makes a blanket phrase acceptable? → A: Only on a line that also carries a source ID (S\d{3}) and attributes the words to the provider ("Anthropic states", "LM Studio states" or a quotation), or inside the review's `## Forbidden claims` section; everything else fails.
- Q: How is the conflict between the API retention page (S414) and the commercial article (S415) handled? → A: Both are disclosed side by side as provider statements; the effective retention for a MidiGenesis request is stated as unknown to MidiGenesis.
- Q: Does the notice appear in the app? → A: Not in MG-495 (no code change); the notice is a guide page and the review lists the in-app follow-ups (MG-487 payload inspector, MG-486 consent gate, MG-576 privacy guide).
- Q: What content does MidiGenesis send to a provider? → A: As documented in provider-operations.md (MG-179) and src/qt/claude.cpp read-only: the role prompt with the redacted minimal musical summary, the user's brief, structured-output schema and tool definitions; never API keys in the body, audio, project files or user-profile paths.
- Q: Which check date and re-check cadence? → A: 2026-11-30; users are told to re-check the linked pages; the lead re-verifies at MG-496 provider integration gate.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Musician reads who receives their data (Priority: P1)

Before enabling Claude or a local Qwen server for a role, a musician opens the provider privacy notice and learns,
per provider, exactly who receives what (destination host, what content is sent, what is never sent), what the
provider says it keeps (as attributed provider statements with source and date), and what MidiGenesis does not know.

**Why this priority**: Consent is only meaningful if recipients and retention limits are disclosed honestly.

**Independent Test**: Read the notice; each provider section names the recipient, content sent, provider
statements with source IDs, the unknowns, and user actions; the checker passes.

**Acceptance Scenarios**:

1. **Given** the Claude section, **When** read, **Then** it names Anthropic (api.anthropic.com) as recipient,
   lists the request content categories, cites S414/S415/S416 with the check date, and states that effective
   retention for a given request is unknown to MidiGenesis.
2. **Given** the local server section, **When** read, **Then** it states that loopback requests go to whatever
   server listens on that address, that LM Studio's own statements (S417..S419) are the provider's claims, that
   network/MCP settings may forward data, and that local server retention is unknown.
3. **Given** the offline/native section, **Then** it states no provider receives data.

---

### User Story 2 - Maintainer cannot ship a blanket claim (Priority: P1)

A maintainer edits the notice, guides or review; the checker fails if a blanket phrase ("zero retention", "zero
data retention", "never stored", "never retained", "fully private", "completely private", "100% private", "no data
ever leaves", "nothing is stored") appears unless it is inside a quotation attributed to a provider with a source
ID on the same line, or explicitly negated as a non-claim in the review's forbidden-claims list.

**Independent Test**: Negative self-test plants each phrase unquoted, quoted without source ID, and quoted with a
source ID; only the last passes.

---

### User Story 3 - Lead tracks code follow-ups (Priority: P2)

The review lists discrepancies between current provider documentation and the in-app retention disclosure
(src/ai/privacy.cpp, MG-179 wording) and between documented local behaviour and the in-app "stays on this
computer" summary, each with an owning feature, without changing code.

**Independent Test**: The review's follow-up table has at least one row per discrepancy with an owner MG-ID and
"not changed in MG-495".

### Edge Cases

- Provider statements conflict (API retention page says not retained by default; commercial article says deleted
  within 30 days): disclose both; effective retention "unknown".
- User selects a Covered Model: 30-day retention requirement disclosed as provider statement.
- Local endpoint on another computer (approved LAN profile): data leaves this computer; recipient is that host.
- A proxy or different server listens on 127.0.0.1:1234: MidiGenesis cannot verify the server identity.
- Pages change after the check date: notice carries the date and tells users to re-check the linked pages.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The notice MUST have one section per provider kind: Claude (Anthropic API), local
  OpenAI-compatible server on this computer (LM Studio/Qwen example), approved server on another computer, and
  offline native algorithms.
- **FR-002**: Each provider section MUST state: recipient, what is sent, what is never sent, provider statements
  (each with source ID S414..S419 and check date 2026-11-30), what MidiGenesis does not know (word "unknown"),
  and what the user can do.
- **FR-003**: The notice and review MUST NOT contain blanket privacy or zero-retention claims except as quoted
  provider statements carrying a source ID on the same line, or inside the review's `## Forbidden claims` section.
- **FR-004**: The review MUST record, per source, what was verified, locator, date, and limitations; and a
  data-recipient table (provider, destination, content, retention as stated, retention known to MidiGenesis).
- **FR-005**: The review MUST list follow-ups (discrepancies with in-app text or code) with owning features and
  must not change any code (divergence note).
- **FR-006**: A checker MUST validate notice and review structure, source IDs (present in register, informing
  MG-495), the date, the "unknown" disclosures, and the blanket-claim rule. Existing guides are not rewritten
  here; the review audits docs/guides/provider-operations.md and docs/guides/api-mcp-setup.md for blanket
  wording and lists any hits as follow-ups for MG-576 (privacy and security guide).
- **FR-007**: A negative self-test MUST plant each defect class; both registered in CTest under `governance.`.
- **FR-008**: Sources S414..S419 MUST be registered with full Round 3 fields.

### Key Entities

- **Provider notice section**: provider kind, recipient, sent, not sent, provider statements, unknowns, actions.
- **Provider statement**: quoted or paraphrased text, source ID, check date.
- **Follow-up**: discrepancy, location, owning feature, status.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4/4 provider sections contain all required parts (checker 0 defects).
- **SC-002**: 0 unattributed blanket claims in the notice and the review; every blanket-style line in the two
  audited guides is listed as a follow-up.
- **SC-003**: Self-test detects 100% of planted defects (at least 10 kinds).
- **SC-004**: 6/6 sources S414..S419 registered and cited.

## Assumptions

- Read-only page fetches on 2026-11-30 are the verification; no API or LM Studio request is made.
- "Local Qwen" means the owner's LM Studio server with qwen/qwen3.8-27b (owner choice) on 127.0.0.1:1234.
- The in-app disclosure (MG-179) stays unchanged until the owning provider features update it.
