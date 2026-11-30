# Feature Specification: MG-138 Remove specialized neural model scope

**Feature Branch**: `main` (spec directory `138-mg-138-remove-specialized-neural-model-scope`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-138 Remove specialized neural model scope: remove active MIDI-LLM, Text2midi, MIDI-GPT, Anticipatory and Magenta candidates and tokenizer/training paths; preserve historical specs and logs. Acceptance: no active neural model dependency, no download, old passes not misrepresented; legacy compatibility tested."

## Clarifications

### Session 2026-11-30

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Where are the removed candidate entries preserved? → A: In `docs/archive/round1-neural-candidates.json` (verbatim entries plus a header stating they are historical and never loaded); the research note `docs/research/model-candidates.md` moves to the archive as well.
- Q: What happens to the round-1 tests that exercised the tokenizer and neural adapters? → A: They are removed from the active suite together with the code; their historical pass logs remain in `.autonomy/evidence` and are verified by the MG-137 check. New tests cover the removal and legacy routing.
- Q: May governance tooling still mention the removed names (for example the ledger's historical real-gate labels)? → A: Yes, only through an explicit, justified allowlist in the active-scope check: historical real-gate labels in `scripts/ledger.py`, the removal rule in `CLAUDE.md`, the policy statement in `docs/research/round2-musical-intelligence.md`, and the checker and its test (which must name the terms). Any other active occurrence fails.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The product no longer offers specialized neural music models (Priority: P1)

A user opens the studio's model manager or reads the model manifests and sees only the optional
general-purpose language-model options (local endpoint now; Claude in later features) and the
always-available algorithmic engines. Specialized symbolic-music models (Text2midi, MIDI-LLM,
MIDI-GPT, Anticipatory Music Transformer, Magenta RealTime) are no longer listed, connectable or
referenced by active code, and no tokenizer for training such models exists.

**Why this priority**: The round-2 product pivot removes these models entirely; leaving them visible
would mislead users and keep unreviewed rights questions alive.

**Independent Test**: Inspect the shipped manifests and the model manager; run the active-scope
policy check, which passes on the cleaned tree and fails if any removed name is reintroduced.

**Acceptance Scenarios**:

1. **Given** the shipped model manifests, **When** they are read, **Then** they contain no specialized neural music model entries and nothing marked for download.
2. **Given** the studio model manager, **When** it opens, **Then** it lists no specialized neural adapters and creates no network or worker activity for them.
3. **Given** a copy of the tree where a removed model name is added back to active code or a manifest, **When** the policy check runs, **Then** it fails and names the file.

---

### User Story 2 - Old projects keep working (Priority: P1)

A user opens a project or reproduces a request created in round 1 that names a specialized neural
engine for some track. The project loads, the track is generated or kept by the algorithmic fallback,
and the result records why ("legacy neural engine removed").

**Why this priority**: Removing scope must not break existing user files.

**Independent Test**: Load a fixture project and route a request that reference `neural:*` engines;
confirm success, fallback engine and legacy reason.

**Acceptance Scenarios**:

1. **Given** a request whose bass track names a legacy neural engine with an algorithmic fallback, **When** it is composed, **Then** composition succeeds, the bass uses the fallback, and the route reason states the engine was removed.
2. **Given** a saved project whose track engine is a legacy neural engine, **When** it is opened and its reproducibility manifest generated, **Then** it opens unchanged and is labelled nondeterministic legacy content.

---

### User Story 3 - History stays honest (Priority: P2)

A reviewer reads the round-1 records for MG-069..075 and MG-128 and sees their original states and
evidence unchanged, with the active documentation stating that this scope was superseded in round 2
(not deleted, not re-tested, not relabelled as real inference).

**Independent Test**: The baseline-integrity check (MG-137) still passes; the removed candidates are
preserved in an archive document clearly labelled historical.

**Acceptance Scenarios**:

1. **Given** the ledger after this change, **When** the baseline-integrity check runs, **Then** 136/136 historical records are unchanged.
2. **Given** the archive, **When** a reviewer looks for the removed candidate list, **Then** it is present and labelled historical, not loaded by the application.

### Edge Cases

- A manifest directory supplied by the user still contains an old neural candidate entry: it is ignored as an unknown/unsupported kind and never enabled.
- A legacy request names a neural engine with no fallback: the router reports a typed error naming the track instead of crashing.
- The local LLM (Qwen via LM Studio) entry must remain and keep its gating; removing neural scope must not remove general-purpose LLM support.
- Generic worker isolation (used by extensions) must remain available.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Active manifests MUST NOT contain Text2midi, MIDI-LLM, MIDI-GPT, Anticipatory Music Transformer or Magenta RealTime entries; the removed entries MUST be preserved in a historical archive document not read by the application.
- **FR-002**: The application MUST NOT expose specialized neural adapters in its service layer or user interface.
- **FR-003**: The symbolic tokenizer for model training/interop MUST be removed from the active product.
- **FR-004**: Requests or projects naming legacy neural engines MUST load and route to their algorithmic fallback with the reason "legacy neural engine removed"; with no fallback, a typed error MUST name the track.
- **FR-005**: An automated active-scope check MUST fail when any removed model name or tokenizer API appears in active source, headers, manifests, scripts or user docs; historical specs, archives, evidence, the generated baseline report and the generated feature-evidence index are excluded, and any other exception MUST be listed in an explicit allowlist with a justification.
- **FR-006**: No download or network activity MAY be associated with removed models.
- **FR-009**: Generic isolated worker hosting, the extension SDK, manifest license checking, and the optional local general-purpose LLM entry with its gating MUST remain functional and tested.
- **FR-010**: The forbidden-term list for the active-scope check MUST be: text2midi, midi-llm, midi_llm, midi-gpt, midi_gpt, anticipatory, magenta, neuralAdapters, NeuralAdapter, TokenizerConfig, TokenizeReport, detokenize(, vocabularyJson (case-insensitive). A generic `tokenize(` (for example the MGL source lexer) is not banned.
- **FR-007**: Historical ledger records and evidence MUST remain unchanged (MG-137 check passes).
- **FR-008**: Active documentation (engines guide, model research, dependency and review registers) MUST state the round-2 removal and point to the archive.

### Key Entities

- **Legacy neural engine reference**: an engine string beginning `neural:` stored in an old request or project.
- **Historical candidate archive**: the removed manifest entries, kept as documentation only.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 occurrences of the five removed model names or the tokenizer API in active code, manifests, scripts and user docs.
- **SC-002**: 100% of tested legacy requests/projects (with and without fallback) load or fail with the specified typed result.
- **SC-003**: 136/136 historical records unchanged after the change.
- **SC-004**: All existing non-neural tests continue to pass in Debug, Release and the Qt-free core build.

## Assumptions

- "Tokenizer/training paths" means the MG-069 symbolic tokenizer API; no training code exists in the repository.
- The generic `neural` engine kind stays only as a legacy routing marker; nothing implements it.
- The local Qwen/LM Studio entry is a general-purpose LLM and stays in scope.
