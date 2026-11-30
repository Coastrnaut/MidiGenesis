# Feature Specification: MG-483 Provider profile IDs

**Feature Branch**: `483-mg-483-provider-profile-ids`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-483 Provider profile IDs: Store nonsecret stable provider profile, model and capabilities. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Project stores opaque ID, no keys; missing profile actionable on import. Preserve existing functionality and approved Round 3 decisions."

**Dependency and divergence**: The predecessor is MG-482 (unified provider factory), which was implemented just before this feature in the same agent branch. MG-482's own predecessor, MG-481, is still pending. Both are moved forward as P0 provider-pipeline prerequisites under autocreator.md section 7. The durable workspace that will later store profile references (MG-317+) does not exist yet. This feature therefore delivers the Qt-free contract and settings persistence now; workspace storage reuses the same reference format when it lands.

## Clarifications

### Session 2026-11-30

Resolved autonomously as documented, reversible defaults. None of them is an owner approval.

- Q: Should profile IDs be random (one per computer) or derived from kind, origin and model? → A: Derived (truncated SHA-256 over a versioned canonical string). A song opened on another computer with the same provider configured then resolves without user action, and the ID still reveals nothing secret. Random IDs would make every import "missing".
- Q: Should the API workspace id (MG-172) or the key-file account be part of the profile? → A: No. They are account-specific: the workspace id is nonsecret but per account, and the account is an e-mail. The profile names destination and model only. Account choice stays a per-computer setting.
- Q: What does a missing profile do to work that referenced it? → A: Resolution reports it and the work stays offline. Nothing is substituted. Reassigning roles is the user's choice (MG-484).
- Q: Which capabilities are stored? → A: remote, toolUse, structuredOutput, streaming, maxOutputTokens, contextTokens (0 = unknown), from the user's configuration. They are informational. The adapter still validates every request.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song remembers which provider and model were used, never the key (Priority: P1)

A musician configures Claude with a model, or a local Qwen server on this computer. MidiGenesis records a provider profile for that choice. The profile holds an opaque, stable ID plus the provider kind, the endpoint origin, the model and its capabilities. Anything that later refers to "the provider used" (tasks, dispatch records, the future workspace) stores only the opaque ID and the descriptive, nonsecret fields. It never stores the API key, a bearer token, an e-mail address or a file path.

**Why this priority**: Round 3 requires that the song belongs to the user and never to a provider. Projects must be shareable without leaking credentials.

**Independent Test**: Build profiles from typical settings and serialize them. Check that the output contains the ID, kind, origin, model and capabilities, and no key-shaped text, e-mail or path, even when the settings or key file hold a (fake) key. Any attempt to put secret-like text into a profile field is refused.

**Acceptance Scenarios**:

1. **Given** Claude configured with model M at the official endpoint, **When** its profile is created, **Then** the profile ID is opaque (`pp_` + 16 lowercase hex), and the serialized profile contains kind `claude`, origin `https://api.anthropic.com`, model M and the capabilities. It contains no key.
2. **Given** the same kind, origin and model on another computer, **When** the profile is created there, **Then** it has the same ID (deterministic and stable).
3. **Given** a model field or label that contains key-like text or an e-mail, **When** a profile is created, **Then** it is refused with a typed error.

---

### User Story 2 - Importing a song whose provider is not configured tells the user what to do (Priority: P1)

A musician opens a song (or imports profile references) that names a profile not configured on this computer. MidiGenesis does not fail silently and does not switch to another provider. For each missing profile it lists the provider kind, the endpoint origin and the model, and states the action: configure that provider and model in the Provider studio, or reassign the affected roles to another provider or to offline. Affected work stays offline until then.

**Independent Test**: Resolve a list of references against a registry that lacks one of them. The result lists exactly that one as missing, with an actionable message naming its kind, origin and model, and resolves the others.

**Acceptance Scenarios**:

1. **Given** references to profiles A (configured) and B (not configured), **When** they are resolved, **Then** A resolves, B is reported missing with kind, origin and model, and the message names the action.
2. **Given** a malformed or tampered reference (bad ID format, an ID that does not match its fields, secret-like text), **When** imported, **Then** the import fails with a typed error naming the problem, and nothing is resolved from it.

---

### User Story 3 - Profiles persist in user settings (Priority: P2)

When the user saves provider settings, the current provider's profile is added to the per-user profile registry in settings. Profiles survive a restart, and the registry never contains secrets.

**Independent Test**: Choose Claude with a model in the Models panel and restart. The registry contains the profile, and the settings file has no key text in it.

### Edge Cases

- Offline (algorithmic) has a built-in profile with a fixed ID, so references to offline never go missing.
- Endpoint origins are normalized: scheme and host lower-case, the default port omitted, and no path, query, fragment or user info. Two spellings of the same origin give the same ID.
- An empty or invalid model is refused (`profile.model`).
- Unknown JSON fields on import are ignored. Fields whose names look like secrets (key, token, secret, password, authorization) are refused.
- The registry is bounded at 256 profiles. A larger import is refused (`profile.too_many`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A Qt-free profile contract MUST exist in the composition core: profile (ID, kind, endpoint origin, model, capabilities, optional label), reference, registry, JSON round trip and reference resolution.
- **FR-002**: The profile ID MUST be `pp_` followed by 16 lowercase hex digits. It is derived deterministically from kind, canonical origin and model, so it is opaque, stable across machines and contains no secret.
- **FR-003**: Profile creation and import MUST refuse secret-like text, e-mail addresses and file paths in every field, and fields whose names look like secrets.
- **FR-004**: Import MUST verify that a reference's ID matches its descriptive fields (tamper and mismatch detection).
- **FR-005**: Resolving references MUST report each missing profile with kind, origin, model and an actionable message. It MUST NOT substitute another profile.
- **FR-006**: An offline profile with a fixed ID MUST always resolve.
- **FR-007**: A Qt-layer adapter MUST derive the current profile from the provider settings (Claude or local) and persist the registry in per-user settings, versioned and without secrets.
- **FR-008**: The Models panel MUST register the current provider's profile when provider settings are saved. Behaviour that the user sees is otherwise unchanged.

### Key Entities

- **Provider profile**: ID, kind (offline | local-compatible | claude), endpoint origin, model, capabilities (remote, tool use, structured output, streaming, maximum output tokens, context tokens), label.
- **Profile reference**: what a project stores: ID, kind, origin, model. It is descriptive, so a missing profile can be explained.
- **Registry**: the profiles configured on this computer.

## Success Criteria *(mandatory)*

- **SC-001**: In 100% of serialization tests, including ones with fake keys present in settings, the output contains no key-shaped text, e-mail address or path.
- **SC-002**: The same kind, origin and model always give the same ID (deterministic tests across different origin spellings).
- **SC-003**: Every missing profile on import yields one actionable message naming its kind, origin and model, and 0 substitutions.
- **SC-004**: Existing provider-settings and Models-panel suites pass unchanged.

## Assumptions

- Capabilities come from the user's configuration (MG-172/MG-178 settings), not from querying a provider. Nothing is contacted.
- Workspace storage (MG-317+) is out of scope. The reference JSON is the format it will store.
- Changing the model or origin yields a new profile ID. That is intentional: a profile names one exact configuration.
- No UI control is added, so there is no keyboard or accessibility impact. No score, lock or revision is touched.
