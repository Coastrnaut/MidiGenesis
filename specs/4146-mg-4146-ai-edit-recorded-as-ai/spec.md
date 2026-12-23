# Feature Specification: MG-4146 An AI edit applied in the studio is recorded as the model's work

**Feature Branch**: `fix/mg-4146-4147-authorship` (spec directory `4146-mg-4146-ai-edit-recorded-as-ai`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: Re-check of MG-2887 (C:/GIT/MidiGenesis-tmp/rechecks/MG-2887.md, finding G2). Applying an AI edit from the AI
panel or from the list of kept candidates stores the version as the person's own work without naming the model, although
the candidate it came from names the model and says it came from the AI panel. Create (a new song from the AI panel)
is stored as a manual edit of the person. Chart repair and chart patch candidates, also those staged over MCP, are
applied the same way. The piano roll therefore marks those notes as written by a person, and an export with the AI
provenance mark switched on leaves the mark out.

**Dependency**: MG-2887 (approvals and their provider), MG-1225 (the opt-in AI provenance mark), MG-1567 (note
authorship in the piano roll), MG-3590 (kept candidates), MG-3596 and MG-3597 (chart patch and chart repair).

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults (lead brief), not owner approvals.

- Q: Who is the author and who the approver of an applied AI edit? → A: The person stays the approver (the version's
  author is the person, kind approval); the model is named as the version's provider. The two readers already treat a
  version with a provider as written by a model.
- Q: Which candidates count as AI work? → A: A candidate whose recorded parameters name a provider (any source), and
  every candidate whose source is the AI panel (`ai_verb`: the AI verbs, chart repair and chart patch, also over MCP).
  Variant, tool and autonomy candidates without a provider name stay the person's work.
- Q: What is stored when an AI candidate names no model? → A: The model label `unknown-model`; the export mark and the
  readers say "unknown model". Labels are reduced to the stored label rules (printable characters without spaces, `@` or
  backslash, at most 128 bytes; other characters become `-`); a label that looks like a key is stored as `unknown-model`.
- Q: What does Create store? → A: An approval of the person that names the model of the panel's backend, instead of a
  manual edit; the song's notes, sections and chart source are unchanged.
- Q: How are versions stored before this change shown (AC-5)? → A: Without rewriting any record. A reader that is given
  the song's kept candidates looks at an approval version that names no provider and whose reason names a candidate
  (`[candidate <id>]`): candidate found and AI work (rule above) → written by a model (its label or "unknown model");
  candidate found and not AI work → the person's; candidate not found → author unknown. The piano roll shows unknown as
  "?"; the export adds a mark only for model-written versions, never for unknown ones.
- Q: How often are the kept candidates read for old versions, and what if they cannot be read? → A: Once per reader
  refresh (the roll's history update, one export); a candidate list that cannot be opened reads every old approval
  without a provider as author unknown, never as the person's, and the export then adds no mark for it.
- Q: Which tests go the person's way? → A: The studio AI panel offscreen with a mock transport (Apply, Create), the kept
  candidates panel offscreen (Apply), the MCP `chart.patch` tool over the MCP server, `studio chart repair` with captured
  replies, and `studio export --ai-provenance` and `studio revision show` on the command line (in process); the roll's
  marks are read from the studio's piano roll view on an attached document.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An applied AI edit says the model wrote it (Priority: P1)

A musician asks the AI panel to change a section, previews the result and presses Apply, or applies a kept AI candidate
from the candidate list later. The version names the model, the musician is recorded as the one who approved it, and the
piano roll marks the new notes "AI".

**Why this priority**: The studio today says something untrue about who wrote the music.

**Independent Test**: With a mock backend labelled "Mock Claude Code", a section edit applied in the AI panel and a kept AI
candidate applied in the candidate list each give a version whose author is the person, whose kind is approval and whose
provider model is `Mock-Claude-Code`; the roll's authorship of the notes added by the edit is "written by a model".

**Acceptance Scenarios**:

1. **Given** an AI panel edit kept as a candidate, **When** the person presses Apply, **Then** the new version names the
   model of the candidate and the person as approver.
2. **Given** the same candidate in the kept candidates list, **When** the person applies it there, **Then** the result is
   the same.
3. **Given** the applied version, **When** the piano roll reads the history, **Then** the notes the edit added are marked
   "AI" and the notes it left unchanged keep their earlier author.

---

### User Story 2 - Create, chart repair and chart patch say so too (Priority: P1)

A new song made with Create, a chart repair and a chart patch staged by an MCP client are all model work once applied.

**Independent Test**: Create with the mock backend stores an approval naming `Mock-Claude-Code`; a chart patch staged over
MCP and a chart repair candidate, each applied in the candidate list, name `unknown-model`.

**Acceptance Scenarios**:

1. **Given** Create in the AI panel, **When** the person applies it, **Then** the version is an approval naming the model.
2. **Given** a chart patch staged over MCP `chart.patch`, **When** the person applies it in the candidate list, **Then**
   the version names `unknown-model`.
3. **Given** a chart repair candidate made by `studio chart repair`, **When** it is applied in the candidate list,
   **Then** the version names `unknown-model`.

---

### User Story 3 - The export mark and offline work (Priority: P1)

**Independent Test**: `studio export --ai-provenance` of a song with an applied AI edit carries the mark with the model; a
song changed only by an applied offline variant carries none.

**Acceptance Scenarios**:

1. **Given** a song with an applied AI edit, **When** it is exported with the AI mark on, **Then** the mark lists the model.
2. **Given** a song changed only by applied offline variants, **Then** no version names a provider, the roll marks nothing
   "AI" and the export carries no mark.

---

### User Story 4 - Older versions are not shown as the person's (Priority: P2)

**Independent Test**: An approval stored the old way (no provider) for a kept AI candidate is shown as written by a model;
one for an offline variant as the person's; one whose candidate is gone as author unknown. The stored version records are
byte-identical before and after reading.

**Acceptance Scenarios**:

1. **Given** an old approval of an AI candidate, **Then** the roll marks its notes "AI" and the export carries the mark.
2. **Given** an old approval whose candidate is not found, **Then** the roll marks its notes "?" and the export adds no mark
   for it.
3. **Given** any old version, **Then** its stored record is never rewritten.

---

### User Story 5 - A new song made by the AI is the model's (Priority: P1)

A musician asks for a new song with AI ("New song with AI"), or asks for a batch in the "ask for N" view and opens one of
the delivered songs. The new song is shown as the model's work, with the person approving it, never as a file the person
imported. A delivered song names the model the batch was made with, even when the person chose another model or
disconnected Claude Code before opening it.

**Independent Test**: slots `newSongWindowNamesModel` and `factoryOpenNamesModel` (AC-6, FR-009), offscreen with mock
backends only.

**Acceptance Scenarios**:

1. **Given** "New song with AI" with a backend whose model is `Mock-Claude-Code`, **When** the person sends and applies the
   result, **Then** the new song's version is the person's approval naming that model (not an import), the roll marks the
   notes as the model's and the export carries the mark.
2. **Given** a batch made with model `maker-model`, **When** the person picks another model and then opens a delivered song,
   **Then** the song names `factory.<route>` and `maker-model`.
3. **Given** the same batch, **When** Claude Code is disconnected and the person opens a delivered song, **Then** the song
   still names `maker-model`, not `unknown-model`.

### Edge Cases

- A candidate label with spaces or other characters outside the label rules is stored with `-` in their place.
- A candidate parameter `provider` that is empty counts as not named (AI work then gets `unknown-model`).
- A label that looks like a key is never stored; `unknown-model` is stored instead.
- An applied candidate that is refused (stale, altered) stores nothing, as before.
- A person's edit not yet saved is the person's, as before (unchanged).
- The kept candidates cannot be read: old approvals without a provider are shown as author unknown.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): Applying a candidate that is AI work (Clarifications) stores the approval with a provider: profile
  `candidate.<source>` and the candidate's model label reduced to the label rules, or `unknown-model`. The person stays the
  author of the version; the decision and the candidate event are unchanged.
- **FR-002** (AC-1): The piano roll marks notes added or changed by such a version as written by a model.
- **FR-003** (AC-2): Create in the AI panel stores an approval of the person with the provider profile `ai_verb.create`
  and the panel backend's model label (or `unknown-model`) instead of a manual edit; the stored song is otherwise the same.
- **FR-004** (AC-2): Chart repair and chart patch candidates staged from the AI side (source `ai_verb`: `studio chart
  repair` and MCP `chart.patch`) name no model today; applied, they are stored with `unknown-model`.
- **FR-005** (AC-3): An export with the AI provenance mark on carries the mark for a song with such a version; the
  model `unknown-model` is shown as "unknown model".
- **FR-006** (AC-4): Candidates that are not AI work are applied without a provider, as before.
- **FR-007** (AC-5): The roll and the export, when given the song's kept candidates, read an old approval without a
  provider by the rule of the Clarifications; no stored record is changed.
- **FR-008**: Every AC has a test on the person's way and a planted fault that makes it fail; tests use mock backends only.
- **FR-009** (AC-6, reader finding 2026-12-22): "New song with AI" stores the new song as the person's approval naming the
  model its Create named (else `unknown-model`), never as the person's file import; Open in the "ask for N" view stores a
  delivered song the same way with the profile `factory.<route>` and the model of the arm the run was planned and made
  with (kept by the view), never the arm chosen when Open is clicked: a model change or a disconnect between making and
  opening changes nothing (second reader finding 2026-12-22). The roll marks the notes as the model's and the export
  carries the mark.

### Key Entities

- **Applied AI version**: an approval version whose author is the person and whose provider names the model.
- **Old approval reading**: model (label), person or unknown, derived from the kept candidate named in the version's reason.

## Success Criteria *(mandatory)*

- **SC-001**: In the planted tests 100% of AI applies (panel, list, Create, chart patch over MCP, chart repair) store a
  provider, and 0 offline variant applies do.
- **SC-002**: The roll marks every note the AI edits added as written by a model, and none of the variant's notes.
- **SC-003**: The export of the AI-edited song carries the mark naming the model; the variant-only song carries none.
- **SC-004**: Old approvals read as model, person and unknown exactly as planted (3 of 3), with stored records unchanged.
- **SC-005**: Each planted fault is caught (one per AC).

## Assumptions

- `studio revision show` and the Approvals list already print the provider of an approval; showing it in
  `studio history list` belongs to MG-4147 (which adds the draft, role and model to the history).
- Chart repair over the command line replays captured replies and names no model; its candidates store `unknown-model`.
  Naming the repair's model is a later change (no new option or flag here).
- A chart patch the person writes on the command line (`studio chart patch`, source `tool`) is the person's work.
- `studio revision show`, the history and the Approvals list print the stored fields as stored (the person as the
  approver, and the provider when one is stored); the derived reading of old approvals (FR-007) applies to the two
  readers that say who wrote the notes: the piano roll and the export mark.
- Old Create versions (manual edits whose song names a writer) are not re-read; AC-5 covers candidate records only.
- Undo and the candidate store's own records belong to another slot (MG-4132, MG-4133) and are not changed.
- Offline; no provider call; no new dependency.
