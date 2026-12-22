# Feature Specification: MG-3381 Bare tonic keeps the mode unspecified (DRAFT-02c)

**Feature Branch**: `feat/r7-g004-studio-cli`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "Full-review group DRAFT-02c (1 ask): AC-1 (separate mode source; current code marks bare tonic as stated major and its test must be amended) and AC-2 against a preset default [pg CX014-0226]." Source draft: DRAFT-02c "Bare tonic keeps the mode unspecified" (docs/lab/engineering/idea-inventory/cluster-drafts/drafts-002.md at c16e2d982b).

## Clarifications

### Session 2026-12-21

- Q: How is "written songs are byte-identical" shown without an old binary? → A: A check plans each bare-tonic prompt twice, once as compiled and once with the mode flag set to stated, and requires identical plans and identical MIDI bytes, so the flag is provenance only (recommended default, autonomous run).
- Q: Which presets does the "never overridden" check cover? → A: Every built-in preset of the generator catalogue: for each, the prompt states the mode opposite to the preset's default mode (minor for a major default, major otherwise) and the plan key must equal it (recommended default).
- Q: Do other routes (MCP, studio) need their own line? → A: No; they read the same compiled provenance; this feature changes the compiler and the shared announcement only. Brief read-back with field sources belongs to MG-3329 (recommended default).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A bare tonic is not shown as a stated major key (Priority: P1)

A musician types "driving rock verse in E". The studio keeps E as the tonic they asked for, and says plainly that they did not name a mode, so the major mode it uses is a default and not their request.

**Why this priority**: AC-1, the one ask of this group the current product misses: today the announcement reads `prompt key: E major (stated "in E")`, presenting the major mode as requested.

**Independent Test**: Compile and generate from a bare-tonic prompt: the tonic is stated, the mode is recorded as not stated, and the announced line says so; the key used (E major) and the written song are unchanged.

**Acceptance Scenarios**:

1. **Given** the prompt "Driving rock verse in E ...", **When** it is compiled, **Then** the key is E major, the tonic is stated ("in E") and the mode is recorded as not stated.
2. **Given** the same prompt on `midigenesis generate --prompt`, **When** it runs, **Then** it prints `prompt key: E major (tonic stated "in E"; mode not stated, major by default)` and never `E major (stated "in E")`.
3. **Given** "lofi hip hop in e-flat", **When** it runs, **Then** it prints `prompt key: Eb major (tonic stated "in e-flat"; mode not stated, major by default)`.
4. **Given** a bare-tonic prompt and a seed, **When** the song is written before and after this change, **Then** the MIDI bytes are identical (only the provenance text changed).

---

### User Story 2 - A stated mode is never replaced by the preset's default (Priority: P1)

A musician asks for "a happy pop song in D minor" where the pop preset's default key is major. The plan keeps D minor, recorded as stated, tonic and mode both.

**Why this priority**: AC-2 against a preset default.

**Independent Test**: For every preset whose default mode differs from the prompt's stated mode, the compiled key and the plan key equal the stated key and both are marked stated.

**Acceptance Scenarios**:

1. **Given** "pop song in D minor" and a preset whose default key is major, **When** the plan is made, **Then** the plan key is D minor and the announcement says `prompt key: D minor (stated "in D minor")`.
2. **Given** each built-in preset and a prompt stating a mode opposite to that preset's default, **When** planned, **Then** the plan key equals the stated key in every case.

### Edge Cases

- A short form joined to the note ("in Em") states the mode (minor).
- A full mode word anywhere ("e minor", "D dorian") states the mode.
- "in B-flat" (hyphenated accidental, no mode) is a stated tonic with the mode not stated (draft AC-3, already parsed by MG-064/MG-2603 and proven by core.prompt_key and cli.prompt_key_flat).
- `--key` overrides keep their existing line ("overridden by --key ...").
- A prompt with no key keeps the existing "notice: key not stated; using ... (default of preset ...)" line.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The prompt reading MUST record, with a stated key, whether its mode was stated (a full mode word, "maj"/"min" after a space, or "m" joined to the note) or not (bare tonic). With several keys, the first key is used (existing rule) and its mode source is recorded. The historical Round1 grammar needs a full mode word, so every key it reads is recorded as mode stated and the pinned MG-286 reports are unchanged.
- **FR-002**: The announced key line for a bare tonic MUST read `prompt key: <key> (tonic stated "<text>"; mode not stated, major by default)`; a key with a stated mode keeps `prompt key: <key> (stated "<text>")`.
- **FR-003**: The key used for a bare tonic MUST stay the major key of that tonic (the documented rule), so songs written from such prompts are byte-identical to before.
- **FR-004**: A stated mode MUST never be replaced by a preset default (the preset's default key, tonic and mode): for every built-in preset, a prompt stating the mode opposite to the preset's default mode gives a plan key equal to the stated key.
- **FR-005**: The existing CLI tests that pinned the old bare-tonic line MUST be amended to the new line: cli.prompt_key_bare from `prompt key: E major (stated "in E")` to `prompt key: E major (tonic stated "in E"; mode not stated, major by default)`, and cli.prompt_fields.lowercase_key from `prompt key: Eb major (stated "in e-flat")` to `prompt key: Eb major (tonic stated "in e-flat"; mode not stated, major by default)`. No golden file changes.
- **FR-006**: Nothing is sent; no provider is contacted.

### Key Entities

- **Key provenance**: the stated key, its matched text, and whether the mode was stated.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of bare-tonic prompts in the expected-key list of the MG-064 prompt-key check (core.prompt_key) and its MG-2603 lowercase forms are recorded with mode not stated; 100% of prompts with a mode word or short form are recorded with mode stated.
- **SC-002**: For every built-in preset, a stated mode opposite to the preset default is kept (0 overrides).
- **SC-003**: For each bare-tonic prompt checked, the plan and MIDI bytes are identical whether the mode flag reads stated or not stated (the flag is provenance only).
- **SC-004**: Planted fault: recording every stated key as mode stated makes backlog.mg3381.ac01_bare_tonic_mode_unstated, cli.prompt_key_bare and cli.prompt_fields.lowercase_key fail.

## Assumptions

- "Default or unknown mode" is met by keeping the documented major default and labelling it as a default; choosing the preset's mode for a bare tonic would change seeded output and is out of scope.
- The studio read-back of brief fields is MG-3329 (DRAFT-02a); this feature changes the prompt reading and the announced line that every route prints.
