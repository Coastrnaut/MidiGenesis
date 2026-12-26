# Feature Specification: Declared, assumed and observed model support in the reproducibility record (MG-2322)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `2322-mg-2322-extends-mg-106-reproducibility-manifest-privacy-provider-con`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-2322 (R8-049; unit CX014-0210; covered unit R-IDEA-6186), a rule-8 addition to the passed MG-106
reproducibility manifest, started under owner decisions 311 and 323. AC-1: record declared, assumed and observed model
support in the provider capability record (extension); test `backlog.r8_049.ac01` fails when MG-106 behaviour is
reverted. AC-2: reproducible Release rebuilds (binary-level) were not specified or tested by MG-106, and the reproduce
CLI command over generation_settings.json is not asserted there. Zero outbound connections in tests; mocks never count
as real models; never read or log credentials; older records take the old route.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Are the provider's built-in capability values (for example the Claude provider's tool use) declared or assumed? →
  A: Assumed: they are the same for every model of that provider kind. Only facts that the model's own metadata reports
  (the model list or the documented capability table, MG-588) are declared.
- Q: Which recorded calls count as observations for a song's manifest? → A: The workspace audit row the plan's origin
  names (its audit id) and the earlier completed rows of the same session with the same provider and model; nothing
  outside that workspace.
- Q: Can an observation make a fact false? → A: No; one call cannot prove a capability is missing. Observations are
  positive only, so `conflict` means declared or assumed false but observed true.
- Q: Which capabilities can be observed? → A: Only tool use, structured output and served model. System prompt,
  streaming, limits, reasoning and effort levels are declared, assumed or unknown, never observed.
- Q: What are the record's names in the outputs? → A: `model_support` (array) in the run record next to
  `capability_fingerprints`, and `support` (one record) in the manifest's `modelRequest` entry; schema literal
  `mg.model_support/1`.

### Session 2026-12-25

Checklist repair (requirements review of 2026-12-25, gate 6), wording only; a reversible lead decision, no one asked.

- Q: How does the spec name the reproducible-build check and the built-in values without code names? → A: "the manual
  two-clean-builds CI job and its comparison of the two builds" (the script stays named in plan.md), and "the values the
  program has built in for that provider kind" instead of "adapter". No requirement changes.

## Background

MG-106 writes a reproducibility manifest (`generation_settings.json` in every export bundle) naming the engine, version,
seed, request, build and the model that made the plan, and `midigenesis reproduce` re-composes a deterministic song from
it. When a model took part, the manifest names the model but says nothing about what that model was taken to support:
tool use, structured output, a system prompt, streaming, output and context limits. MidiGenesis holds three different
kinds of knowledge about that, and they are easy to confuse:

- **declared**: the model's own metadata (the model list or documented capability table) states it;
- **assumed**: nothing about this model states it; MidiGenesis uses the default of the provider kind (for example every
  local compatible server is taken to support tool use);
- **observed**: a real recorded call to this model actually showed it (an answer that used an offered tool, an answer
  that met the requested structure, the model id the provider served).

The run record keeps a capability fingerprint of declared facts only (MG-1155) and draws no line between these three.

MG-106 also checks reproduction only at the level of the song's MIDI. Whether two clean Release builds give the same
binaries is checked by the manual two-clean-builds job of MG-1012/MG-3064, which MG-106 does not mention, and the exit
codes of `midigenesis reproduce` (identical, not reproduced, changed bundle) are not asserted by any test: the existing
CLI test checks only that the word "identical" is printed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what the model was declared, assumed and observed to support (Priority: P1)

A person reads the manifest of a song a model helped make (or a run record). For each capability of that model it
shows the value and its basis: declared (with the source), assumed (the provider kind's default), observed (from how
many recorded calls), or unknown. A mock provider's calls are labelled mock and never make anything observed.

**Why this priority**: AC-1; reproducing or judging a model-assisted song needs to know what was actually seen and what
was only believed.

**Independent Test**: planted capabilities, model metadata and recorded calls (real-provider records and mock records,
all planted; nothing sent) give the expected basis for every fact; a manifest with a recorded plan carries the record.

**Acceptance Scenarios**:

1. **Given** a local compatible provider with no model metadata and no recorded calls, **When** the support record is
   made, **Then** tool use and structured output are `assumed` (true, source "provider kind default") and the output
   and context limits are `unknown`.
2. **Given** model metadata that states a context of 200,000 tokens and tool use, **When** the record is made, **Then**
   both facts are `declared` with the source "model metadata".
3. **Given** a recorded completed call that offered tools and ended because the model called a tool, and a recorded
   completed call with a requested structure, **When** the record is made, **Then** tool use and structured output are
   `observed` true with a count of 1 each, and the declared or assumed value is still shown beside it.
4. **Given** the same calls recorded by a mock provider, **When** the record is made, **Then** nothing is observed, the
   mock calls are counted only in the record's mock call count, and the basis stays declared or assumed.
5. **Given** a recorded call whose provider served a different model id than requested, **When** the record is made,
   **Then** the served model is `observed` with that id, and the requested id is shown too.
6. **Given** a song version whose plan was saved with a recorded call (an audit id), **When** the bundle is exported,
   **Then** the manifest's model request entry carries the support record, marked "model metadata not recorded" (its
   facts are assumed, observed or unknown, never declared, because no model metadata is stored with a recorded call); **Given** a song with no recorded call, or a
   workspace or record written before this feature, **Then** the manifest is byte-identical to what MG-106 and its later
   additions write today (old route).

---

### User Story 2 - The reproduce command's answers are asserted, and the binary level is named (Priority: P1)

A person runs `midigenesis reproduce generation_settings.json` on an exported bundle. Each of its answers is checked by
a test, with its exit code: identical (0), not reproduced (5), a changed or missing bundle file (4), a bundle made with
a model or mock engine (labelled nondeterministic, 5), unreadable file (3). The command's documentation in
docs/cli/README.md names the two levels of reproduction: the song (this command) and the binaries (the manual
two-clean-builds job), so nobody reads a song-level "identical" as a binary-level claim.

**Why this priority**: AC-2; today a wrong exit code would go unnoticed and the binary level is not mentioned.

**Independent Test**: a fixture bundle and copies of it changed on purpose, run through the real executable.

**Acceptance Scenarios**:

1. **Given** a freshly exported deterministic bundle, **When** `midigenesis reproduce` runs on its
   generation_settings.json, **Then** it prints "identical" and exits 0.
2. **Given** a copy whose recorded MIDI hash was changed (with the bundle's file list updated to match), **When** it
   runs, **Then** it prints "not reproduced" and exits 5.
3. **Given** a copy where a listed bundle file was changed, **When** it runs, **Then** it reports `bundle.changed` and
   exits 4, and nothing is re-composed.
4. **Given** a manifest whose engines include an `llm:` engine, **When** it runs, **Then** it says exact reproduction is
   not expected (nondeterministic) and exits 5.
5. **Given** a path that does not exist, **When** it runs, **Then** it exits 3.
6. **Given** the reproduce section of docs/cli/README.md, **When** it is read, **Then** it says that reproduce checks
   the song's MIDI and that binary rebuilds are checked by the manual release repro job; the help text and the command's
   output stay as they are (help goldens unchanged).

### Edge Cases

- Model metadata and the provider kind disagree (metadata says no tool use, the kind default says yes): the declared
  value wins and the record says so; the assumed default is not shown as the basis.
- An observed value contradicts the declared one (declared no tool use, a call used a tool): both are shown and the
  fact is marked `conflict`; nothing is changed or re-sent.
- A failed or refused call is never an observation; a completed call with a missing model id (model not reported) does
  not make the served model observed.
- The offline provider: every fact is declared "none" (it supports no model features); no observation.
- More than one model in one run: one record per provider and model, sorted by provider then model.
- The record holds no prompt, answer, header, host, path, credential or account e-mail; only capability values,
  counts and model ids.
- Older run records and workspaces without the record: read as absent; nothing is inferred for them.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST make a model support record per provider and model with, for each capability (tool use,
  structured output, system prompt, streaming, maximum output tokens, context tokens, reasoning, effort levels, served
  model), its value and its basis: `declared`, `assumed`, `observed`, `conflict` or `unknown`.
- **FR-002**: `declared` MUST mean stated by the model's metadata (with the source named); `assumed` MUST mean taken
  from the values the program has built in for that provider kind, with no statement about this model; `unknown` MUST mean neither
  exists. The offline provider's facts are declared "none".
- **FR-003**: `observed` MUST come only from completed calls of a real (non-mock) provider in the run's own records:
  tool use when a call that offered tools ended with a tool call; structured output when a call with a requested
  structure completed; served model from the reported answer model. Each observed fact carries its count of calls.
  Observations are positive only; no other capability is ever observed. An observed entry also shows the declared or
  assumed value it was expected to have (`expected`). For a manifest the observations are the audit
  row the plan's origin names and the earlier completed rows of the same session with the same provider and model.
- **FR-004**: Mock or replayed calls MUST never make a fact observed; the record MUST count them separately as mock.
- **FR-005**: When an observation contradicts the declared or assumed value (declared or assumed false, observed true),
  the record MUST show both and mark the fact `conflict`; it MUST change no setting and send nothing. A served model id
  that differs from the requested one is not a conflict: it is `observed` with the requested id shown beside it (US1
  scenario 5).
- **FR-006**: The run record MUST carry the support records next to its capability fingerprints; the capability
  fingerprint and its version MUST stay unchanged (the support record is not part of the fingerprint).
- **FR-007**: The reproducibility manifest MUST carry the support record in its model request entry when the song's
  plan was saved with a recorded call that can be read; otherwise the manifest MUST be byte-identical to today's.
- **FR-008**: Records and workspaces written before this feature MUST read as having no support record; nothing is
  inferred for them.
- **FR-009**: The record MUST hold no prompt, answer, header, host, path, credential or e-mail; building it MUST never
  read stored credentials and MUST contact no provider.
- **FR-010**: Tests MUST assert every answer of `midigenesis reproduce` with its exit code (identical 0, not reproduced
  5, changed bundle 4, nondeterministic 5, unreadable 3) on a real exported bundle and changed copies.
- **FR-011**: The reproduce documentation in docs/cli/README.md MUST name the two levels: song-level reproduction
  (this command) and binary-level reproduction (the manual two-clean-builds job of MG-1012/MG-3064), which this feature
  does not duplicate. The help text and the command's output MUST NOT change.

### Key Entities

- **Model support record**: provider, provider kind, model (requested and served), mock calls count, and one entry per
  capability: value, basis, source, observed count, and for a conflict the declared or assumed value beside the
  observed one.
- **Observation**: one completed real call's facts: tools offered, ended with a tool call, structure requested, answer
  model reported and its id.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted cases of User Story 1, 100% of capability entries have the expected basis and value.
- **SC-002**: 0 facts become observed from mock calls.
- **SC-003**: A manifest built without a readable recorded call is byte-identical before and after this feature (0
  differing bytes against a stored literal of today's output); the capability fingerprint of every planted case is unchanged.
- **SC-004**: All five reproduce answers are asserted with their exit codes (5 of 5).
- **SC-005**: With the support record removed (MG-106 behaviour), `backlog.r8_049.ac01` fails.

## Traceability

- AC-1 → User Story 1, FR-001..FR-009, SC-001..SC-003, SC-005. AC-2 → User Story 2, FR-010, FR-011, SC-004.

## Assumptions

- Binary-level reproducible Release rebuilds are already specified and checked by MG-1012 and MG-3064 (passed): the
  manual two-clean-builds CI job and its comparison of the two builds (named in plan.md). This feature references them and adds no second job.
- The capability fingerprint of MG-1155 (ledger state pending) is read, not changed; the support record sits beside it.
  Divergence note: MG-1155 is not a predecessor of this id; its code is on main and its fingerprint stays as it is.
- Showing the support record in the studio window (provider panel) is a GUI split for the studio window slot.
