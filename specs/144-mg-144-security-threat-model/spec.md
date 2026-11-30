# Feature Specification: MG-144 Security threat model

**Feature Branch**: `main` (spec directory `144-mg-144-security-threat-model`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-144 Security threat model: model untrusted prompts, tool responses, provider redirects, secrets, local filesystem and hostile extensions. Acceptance: threat register and mitigations tested; no unrestricted shell/file/network tools."

## Clarifications

### Session 2026-11-30

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: How is a "registered automated test" identified in the register? → A: By its CTest name (for example `test_netpolicy`, `governance.active_scope`); the checker confirms the name is registered in the test build definitions.
- Q: Which code paths does the surface policy scan? → A: `src/mgl`, `src/orchestration`, `src/mcp`, `src/qt` (provider, worker, extension code), `src/ai` and their headers; process launches are allowed only for the sandboxed worker host and extension host files named in a justified allowlist.
- Q: What likelihood and impact scale is used? → A: Three levels each (low, medium, high), recorded as defaults for prioritising; they are not a quantitative risk score.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A threat register tied to tests (Priority: P1)

The owner and reviewers need one register of threats to MidiGenesis — hostile prompts and model
output, malicious tool requests and responses, provider redirects, secret leakage, filesystem abuse
and hostile extensions — where every threat lists its mitigation and the automated test that proves
the mitigation, or states plainly which future feature will deliver it.

**Why this priority**: Round 2 adds network providers, tool servers and multi-agent orchestration; security claims must be traceable to tests, not prose.

**Independent Test**: Run the register checker: it passes on the repository, and fails when a mitigation marked implemented cites a test that does not exist, or when a planned mitigation cites a feature identifier that is not in the plan.

**Acceptance Scenarios**:

1. **Given** the register, **When** the checker runs, **Then** every entry has category, asset, entry point, threat, likelihood, impact, mitigation and status, and every implemented mitigation cites at least one existing automated test.
2. **Given** an entry marked implemented whose cited test does not exist, **When** the checker runs, **Then** it fails naming the entry and test.
3. **Given** an entry marked planned, **When** the checker runs, **Then** it requires a valid future feature identifier.

---

### User Story 2 - No dangerous tool surface (Priority: P1)

The owner needs assurance that no code path a model or tool caller can influence offers arbitrary
command execution, arbitrary file access outside allowed roots, or raw network access.

**Why this priority**: Prompt injection through model output or tool responses is the dominant risk once models drive tools.

**Independent Test**: The surface policy check passes on the repository and fails on a scratch copy that adds a shell call or an unrestricted process launch to tool/orchestration code.

**Acceptance Scenarios**:

1. **Given** tool, orchestration, MGL, provider and extension code, **When** the surface policy runs, **Then** it finds no shell invocation, no process launch with a caller-supplied program, and no raw socket use outside the network-policy-guarded transport.
2. **Given** a scratch file in those paths calling a command shell, **When** the policy runs, **Then** it fails naming the file and the call.

---

### User Story 3 - A readable threat model (Priority: P2)

A contributor reads one document explaining trust boundaries (user, project files, local model,
remote provider, tool clients, extensions), the main threats per boundary and where each is handled.

**Independent Test**: The document is generated from the register, so it cannot drift; a staleness check passes.

**Acceptance Scenarios**:

1. **Given** the register, **When** the document is regenerated, **Then** it matches the committed version.

### Edge Cases

- Existing, legitimate process launches (sandboxed workers and extensions started from validated, manifest-approved local paths) must be allowed only through an explicit, justified allowlist naming file and reason.
- A threat may have several mitigations with different statuses; the entry's status is the weakest one.
- Tests cited by name must exist as registered automated tests, not merely as files.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The project MUST maintain a machine-readable threat register covering at least: untrusted prompts, model output, tool requests and responses, provider redirects and endpoints, secrets and logs, local filesystem paths, hostile extensions and workers, malformed project/MIDI/JSON input, and supply-chain/model downloads.
- **FR-002**: Each entry MUST record category (spoofing, tampering, repudiation, information disclosure, denial of service, elevation of privilege), asset, entry point, threat, likelihood, impact, mitigations and status (implemented or planned).
- **FR-003**: Every implemented mitigation MUST cite at least one registered automated test that exists; every planned mitigation MUST cite a valid future feature identifier (MG-137..MG-301).
- **FR-004**: An automated checker MUST enforce FR-002 and FR-003 and regenerate/verify the human-readable threat model.
- **FR-005**: An automated surface policy MUST forbid command-shell execution, process launches outside an explicit justified allowlist, and raw socket APIs outside the guarded transport in tool, orchestration, MGL, provider and extension code.
- **FR-006**: The register MUST state which risks remain open and which features will close them, without claiming protections that are not implemented.

### Key Entities

- **Threat entry**: id, category, asset, entry point, threat, likelihood, impact, mitigations[{description, status, tests[] | feature}].
- **Surface allowlist entry**: file, call, justification.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: At least 20 threat entries spanning all 6 categories and all FR-001 areas.
- **SC-002**: 100% of implemented mitigations cite existing registered tests.
- **SC-003**: Each seeded surface violation (shell call, unallowlisted process launch, raw socket) is detected, 3 of 3.
- **SC-004**: The human-readable threat model matches the register (staleness check passes).

## Assumptions

- Credentials (MG-169), endpoint SSRF/DNS checks (MG-170), consent (MG-171), MCP permissions (MG-196) and tool fuzzing (MG-199) are future mitigations and appear as planned entries.
- The register is about this product's own attack surface; operating-system hardening is out of scope.
