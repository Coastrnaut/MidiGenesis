# Feature Specification: MG-2969 Prompt key kept, conflicts flagged and announced on generate (additions to MG-064)

**Feature Branch**: `feat/r7-g046-mgl` (spec directory `2969-mg-2969-additions-mg-064-eng`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-2969: Rule-8 additions to the passed MG-064 prompt compiler: an explicit key in a prompt is kept, conflicts are flagged and the key is announced. AC-1: the widened key grammar and first-key-wins are asserted by a test; `midigenesis generate --prompt ... --project` stores the used key announcement as project metadata promptKey, asserted. AC-2: CLI generate with a prompt is byte-identical across runs and with or without --project, and announces how key, tempo and preset were read. AC-3: tempo words (for example andante) are read and the tempo announcement is stored as promptTempo in the project, asserted. Gap: generate computes the prompt conflicts but never prints them; each conflict becomes one `conflict: <text>` line and is stored as promptConflicts in the project. Offline, no provider. Predecessor MG-064 (pass)."

## Clarifications

### Session 2026-12-21

Autonomous run: answers are documented reversible defaults chosen under the owner's standing instruction, not owner approvals.

- Q: Are the prompt's conflict lines still printed when `--key` or `--tempo` overrides the prompt? → A: Yes; a conflict describes the prompt, so it is printed with the same text next to the existing override line (FR-002).
- Q: Do the conflict lines go to standard output or standard error? → A: Standard output, with the other prompt announcement lines, so a person and a script read them in one place (FR-002).
- Q: Do other surfaces (studio, MCP, GUI) get conflict lines in this feature? → A: No; only `midigenesis generate`, the surface named in the acceptance; other surfaces keep their bytes (FR-006).
- Q: How is `promptConflicts` written when there are several conflicts? → A: The printed lines without a trailing line feed, joined with one line feed, in printed order (FR-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A conflicting prompt is flagged, not resolved silently (Priority: P1)

A musician writes a prompt that asks for two keys ("in D minor ... then in A major") or a tempo far outside the genre's range, and runs `midigenesis generate --prompt`. The song uses the first key and the stated tempo (explicit choices are kept), and the command prints one line per conflict saying what it found and which choice it kept.

**Why this priority**: MG-064 FR-002 says conflicting requests are flagged, not silently resolved. The prompt compiler records the conflicts, but the CLI never shows them, so on the command line the second key simply disappears.

**Independent Test**: `cli.mg2969_prompt_key_conflicts` runs generate on a two-key prompt and on a prompt with no conflict, and checks the printed lines.

**Acceptance Scenarios**:

1. **Given** the prompt "Dark synthwave in D minor, chorus in A major", **When** `midigenesis generate --prompt "<prompt>" --seed 2026 --out x.mid` runs, **Then** it exits 0, prints `prompt key: D minor (stated "in D minor")` and prints `conflict: several keys requested; using the first (D minor)`.
2. **Given** a prompt with exactly one key and a tempo inside the genre range, **When** generate runs, **Then** no `conflict:` line is printed and the printed lines are the same as before this feature.
3. **Given** a prompt stating 60 BPM for techno (a tempo far outside techno's range), **When** generate runs, **Then** the song keeps 60 BPM and a `conflict: tempo 60 BPM is unusual for techno (...); explicit choice kept` line is printed.

---

### User Story 2 - The project file records how the prompt was read (Priority: P1)

A musician generates with `--prompt` and `--project` and later opens the project. The project keeps the key line, the tempo line and the conflict lines exactly as the command printed them, so how the prompt was read can be checked later without rerunning it.

**Why this priority**: The full review found that storage as promptKey and promptTempo was never asserted (AC-1, AC-3).

**Independent Test**: `cli.mg2969_prompt_project_metadata` reads the saved project and compares its metadata with the printed lines.

**Acceptance Scenarios**:

1. **Given** a prompt with a stated key, **When** generate runs with `--project p.mgproj`, **Then** the project's metadata `promptKey` equals the printed `prompt key:` line byte for byte.
2. **Given** a prompt with the tempo word "andante" and no number, **When** generate runs with `--project`, **Then** the printed tempo line names the tempo word "andante" and the project's metadata `promptTempo` equals that line.
3. **Given** a two-key prompt, **When** generate runs with `--project`, **Then** the project's metadata `promptConflicts` holds the printed conflict lines (one per line, in printed order); a prompt without conflicts stores no `promptConflicts` entry.

---

### User Story 3 - Prompted generation is reproducible (Priority: P2)

A musician runs the same prompted generate twice, once with and once without `--project`, and gets byte-identical MIDI files and the same announcements.

**Why this priority**: AC-2 of the ledger row; announcements and storage must not change the music.

**Independent Test**: part of `cli.mg2969_prompt_project_metadata`: three runs, MIDI files compared by hash.

**Acceptance Scenarios**:

1. **Given** the same prompt and seed, **When** generate runs twice without `--project` and once with it, **Then** the three MIDI files are byte-identical and the announcement lines (key, tempo, preset, conflicts) are identical.

### Edge Cases

- A prompt with no key: the existing `notice: key not stated; ...` line stays; no conflict line.
- `--key` given on the command line: the existing override line stays; the conflict about several prompt keys is still printed (it describes the prompt), with the same text.
- A prompt with several tempi: `conflict: several tempi stated; using the first (...)`.
- No `--prompt`: no announcement, no conflict line, no project metadata entry (unchanged).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The explicit key a prompt states MUST be kept; when several keys are stated the first one MUST be used (first-key-wins, MG-064 behaviour, unchanged).
- **FR-002**: `midigenesis generate --prompt` MUST print to standard output one line `conflict: <text>` for each conflict the prompt compiler records, in the compiler's order, after the prompt preset line and before the `wrote` line, also when `--key` or `--tempo` overrides the prompt. No line is printed when there is no conflict. Only `midigenesis generate` changes; studio, MCP and GUI surfaces keep their bytes.
- **FR-003**: With `--project`, the project's metadata MUST hold `promptKey` and `promptTempo` equal to the printed key and tempo lines (existing behaviour, now asserted) and, when at least one conflict exists, `promptConflicts` holding the printed conflict lines joined with a line feed.
- **FR-004**: The MIDI bytes MUST be the same with or without `--project` and across repeated runs with the same arguments; printing and storing conflicts MUST NOT change any note, tempo or key of the song.
- **FR-005**: Tempo words (for example "andante", read as moderate) MUST be announced in the tempo line and stored in `promptTempo`.
- **FR-006**: Prompts that produce no conflict MUST keep their printed output byte-identical to the behaviour before this feature; existing goldens and stored songs MUST stay unchanged.
- **FR-007**: The behaviour is offline and deterministic: no provider is contacted.

### Key Entities

- **Prompt conflict**: one sentence produced by the prompt compiler describing a conflicting request and the choice kept (several keys, several tempi, tempo unusual for the genre, calm mood with a fast tempo, tempo outside 40-200 BPM).
- **Project prompt metadata**: the `promptKey`, `promptTempo` and new `promptConflicts` entries of the saved project.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 conflict scenarios (two keys, unusual tempo, several tempi) print the expected conflict line; 0 conflict lines for the no-conflict prompt.
- **SC-002**: The saved project's promptKey, promptTempo and promptConflicts match the printed lines exactly in 3 of 3 scenarios.
- **SC-003**: 3 runs of the same prompted generate give 1 distinct MIDI hash.
- **SC-004**: A planted fault (the conflict lines not printed) makes the new test fail.

## Assumptions

- The conflict texts are the existing ConstraintSet conflict sentences of MG-064; their wording is not changed.
- Accompaniment key changes (another slot's work) are out of scope.
- Mocks or providers are not involved; musical quality is not claimed.
