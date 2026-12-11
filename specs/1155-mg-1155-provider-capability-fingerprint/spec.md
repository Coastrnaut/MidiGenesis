# Feature Specification: Provider capability fingerprint

**Feature Branch**: `round8/specs-batch3` (spec folder `specs/1155-mg-1155-provider-capability-fingerprint`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1155 (allocated in 155f0642d from the engineering allocation draft; priority P2; kind new; batch S3; backlog
row 50, IDEA-13, "after MG-1031"). Scope as drafted: "Generic fingerprint of offered schema/settings per provider/model;
unsupported route refused. GEN census stays the study subset (IDEA-13). Prior art MG-588/657 (pass) record parameters,
not a fingerprint." Acceptance as drafted: `ai.capability_fingerprint`: changed model metadata changes the fingerprint;
unsupported tool setting refused before send; spy = 0. Predecessor: MG-1031 (boundary secret scanner replacing regex
redaction). Prior art: MG-588 derives provider parameters (context window, output limit, effort, structured output, tool
use) from model metadata; MG-657 writes the pinned model id and capability probe result into audit and run records.
Neither gives one comparable identity for "what this provider and model were offered and accept". The GEN adapter census
(MG-1145, study subset with projected-schema and handler digests) stays separate and is not replaced.

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: How is the fingerprint formed and versioned? → A: sha256 of the canonical JSON of the capability facts (sorted
  keys, no whitespace, UTF-8), recorded as `mg.capfp/1:<hex>`; a change to the fact list raises the version.
- Q: What happens if the fingerprint changes in the middle of a run? → A: Sends for that run stop with the reason
  "capability changed", both fingerprints are recorded, and nothing is resent automatically; the person (or the lead,
  for an experiment) starts a new run.
- Q: Is a fact that is unknown but not needed by the request a reason to refuse? → A: No. Only a request that asks for a
  setting whose fact is unsupported or unknown is refused; unknown facts are still recorded as "unknown" in the
  fingerprint input.

## User Scenarios & Testing *(mandatory)*

The users are a musician using Claude or a local model in the studio, CLI or MCP, and the engineering lead and research,
who need to know whether two requests ran against the same provider capabilities, and need a request that asks for a
setting the provider or model does not support to stop before anything is sent.

### User Story 1 - One fingerprint per provider and model (Priority: P1)

For each provider and model in use, MidiGenesis computes a capability fingerprint: a hash over the capability facts it
relies on (model id, context window, output limit, supported settings such as effort, structured output and tool use,
and the offered tool schema set). The fingerprint is written into the audit and run records next to the pinned model id.

**Why this priority**: lets records say "same capabilities" or "changed" without comparing many fields by hand.

**Independent Test**: with mock model metadata, the same metadata gives the same fingerprint twice; changing any one
capability fact (for example the output limit or tool-use support) changes it.

**Acceptance Scenarios**:

1. **Given** the same mock metadata twice, **When** fingerprints are computed, **Then** they are byte-equal.
2. **Given** metadata differing in one capability fact, **Then** the fingerprints differ.
3. **Given** a run with a real-looking mock provider, **Then** the audit and run records carry the fingerprint.

---

### User Story 2 - Unsupported settings are refused before send (Priority: P1)

A request asks for a setting the provider or model does not support according to its capability facts (for example
tool use on a model without tool support, structured output where it is unavailable, or an output limit above the
model's limit). MidiGenesis refuses the request with a named reason before anything is sent, and does not silently drop
the setting or switch provider.

**Why this priority**: a silent downgrade would change what a run measures; a silent switch breaks the no-silent-switch
rule.

**Independent Test**: with mock metadata lacking tool support and a transport spy, a request with tools is refused with a
named code and the spy counts 0 sends.

**Acceptance Scenarios**:

1. **Given** a model without tool support, **When** a request with tools is prepared, **Then** it is refused before send,
   the reason names the setting and the spy counts 0.
2. **Given** an output limit above the model's limit, **Then** it is refused before send with the limit named.
3. **Given** a supported request, **Then** it proceeds as today.

---

### User Story 3 - The study census is not replaced (Priority: P3)

The GEN adapter census (MG-1145) keeps its own study-subset digests. The general fingerprint is recorded beside it; one
never stands in for the other.

**Why this priority**: keeps the study route's evidence unchanged.

**Independent Test**: the GEN census output is byte-identical with and without this feature on the same fixture.

**Acceptance Scenarios**:

1. **Given** the GEN census fixture, **Then** its digests are unchanged by this feature.

### Edge Cases

- Metadata missing a capability fact: the fact is recorded as "unknown" in the fingerprint input; a request that needs
  that fact is refused as "capability unknown", never assumed supported.
- Metadata field order or whitespace differences: the fingerprint is computed over a canonical form, so they do not
  change it.
- Local models (LM Studio) with partial metadata: same rules; no request is sent to learn missing facts unless the
  person has already accepted that provider.
- No key or secret value is ever part of the fingerprint input; the input passes the MG-1031 scanner check.
- Tests use mock metadata and a transport spy only; no provider is contacted.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: MidiGenesis MUST compute a capability fingerprint per provider and model over a canonical form of exactly
  these capability facts (version 1): `provider`, `provider_kind`, `model_id`, `context_tokens`,
  `model_max_output_tokens`, `tool_use`, `structured_output`, `reasoning`, `effort_levels` (sorted), `streaming`,
  `system_prompt`, `remote` and `tool_schemas` (sorted `{name, schema_sha256}` of the offered tool set); each value is the
  known value or the string `unknown`.
- **FR-002**: The same facts MUST give a byte-equal fingerprint; any change of one fact MUST change it.
- **FR-003**: The fingerprint MUST be written into every audit record as the field `capability_fingerprint` beside
  `pinned_model` (MG-657; the value `none` for the offline provider) and into the run's `result.json` as
  `capability_fingerprints` (one per provider and model used).
- **FR-004**: A request asking for a setting (tools, structured output, an effort value, or `max_tokens` above
  `model_max_output_tokens`) that the capability facts mark unsupported or unknown MUST be refused before any send with
  the reason `capability.unsupported` or `capability.unknown` naming the setting; the setting MUST NOT be dropped silently and the provider MUST NOT be switched.
- **FR-005**: The fingerprint input MUST contain no secret; it MUST pass the MG-1031 boundary scanner.
- **FR-006**: The GEN census (MG-1145) MUST be unchanged by this feature.
- **FR-007**: `ai.capability_fingerprint` MUST use mock metadata and a transport spy only (no provider contacted, no key
  read) and MUST show: equal facts give
  equal fingerprints, a changed fact changes it, an unsupported tool setting is refused before send with spy = 0.
- **FR-008**: The fingerprint MUST be sha256 over the canonical JSON of the facts (sorted keys, no whitespace, UTF-8),
  recorded as `mg.capfp/1:<hex>`; a changed fact list MUST raise the version (`mg.capfp/2:<hex>`, and so on).
- **FR-009**: If the fingerprint changes during a run, further sends of that run MUST stop with the reason
  `capability.changed`, both fingerprints MUST be recorded, and nothing MUST be resent automatically.

- **FR-010**: The new audit field MUST be added to the recorded-field lists (`kAuditRecordFields` and the "Recorded
  fields" list of docs/guides/privacy-security.md) in the same change, and every historical audit fixture that changes
  MUST be listed with its old and new hash in the evidence (an explicit fixture version change).
- **FR-011**: While MG-1145 has not landed on the base, the GEN census check of FR-006 MUST be reported as pending in
  the evidence, and the recording gate MUST run it once MG-1145 is present.

### Key Entities

- **Capability facts**: provider, model id, limits, supported settings, offered tool schema set.
- **Capability fingerprint**: hash of the canonical capability facts, with a version.
- **Refusal**: request id, setting, reason (unsupported or unknown).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of repeated computations on equal facts give equal fingerprints; 100% of single-fact changes in the
  fixture set change it.
- **SC-002**: 100% of planted unsupported or unknown settings are refused before send, with 0 sends counted.
- **SC-003**: The GEN census fixture output is byte-identical with and without the feature.
- **SC-004**: 0 secrets appear in fingerprint inputs on the scanner fixtures.

## Assumptions

- Capability facts come from what MG-588 already derives from model metadata and provider capability; this feature adds
  no new provider call.
- Offline default and consent are unchanged: computing a fingerprint never contacts a provider by itself.
- The transport spy is MG-1078's (not a ledger predecessor of this feature); until it lands the test uses a counting
  stand-in adapter, and the recording gate uses MG-1078's spy.
- Start label X06 (backlog wave 4/G18); spec work runs now on a branch, implement waits for its predecessors.
