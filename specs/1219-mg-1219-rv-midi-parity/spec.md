# Feature Specification: real_validation CLI MIDI parity

**Feature Branch**: `feat/mg-1215-1219-rv-cli` (spec folder `1219-mg-1219-rv-midi-parity`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: User description: "MG-1219 real_validation CLI MIDI parity (group C, C5 in docs/lab/engineering/claude-api-parity/cli-backend-gap-analysis.md). The CLI backend (MG-1215) produces the same musical files and records as the API backend: given the same model answers, aisong keeps the same .mid, .mgl and .mgproj bytes and fullsong gives the same window outcomes. CLI songs are kept in a separate arm (owner Q5, never pooled); the index.csv columns stay unchanged; the aisong final block gains song_sha256 and plan_sha256; --keep-copy works unchanged for CLI songs. Acceptance: offline parity test through the API mock and the CLI fakes."

## Clarifications

### Session 2026-12-11

- Q: Which fullsong fields count as the "window outcome" compared across backends? → A: the report's final score hash (`report.final.hash`), each stage's `draft_hash` and its merged, failed and quarantined window lists, and the report's note and track counts; times, revision ids and wire/cost fields are excluded (they differ by design).
- Q: Which provider names may take the `-cli` arm? → A: only `claude` reaches the CLI backend (MG-1215 refuses other providers with `--backend cli`), so the CLI arm is `claude-cli`; the rule "provider plus `-cli`" is stated generally.
- Q: Does the parity test also cover the plan_only fullsong variant? → A: no; plan_only keeps no song and its single-turn path is already compared by MG-1215's single-turn fake test; parity covers aisong (kept files) and fullsong tool_use (window outcomes).
- Q: Must the CLI and API songs land in the same songs folder for the comparison? → A: no; each run has its own out folder and songs root; the comparison is by sha256, never by path.
- Q: Does the API index or result change in any other way? → A: only the additive `final.song_sha256` and `final.plan_sha256` fields in the aisong result record; existing fields and the index rows of API runs are unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The same answers give the same song on both backends (Priority: P1)

A research lane compares a CLI run with an API run. When both backends receive the same model answers, the songs MidiGenesis writes (MIDI, MGL plan, project file) must be byte-identical, so any difference in a real comparison comes from the model, never from the backend's plumbing.

**Why this priority**: the CLI arm is only meaningful as an experiment arm if the song writer is shared; this is the core claim of the parity proof (C5).

**Independent Test**: run aisong once with `--backend api` and once with `--backend cli` on the same scripted mock answers (API mock adapter versus the CLI fakes) and compare the sha256 of the kept `.mid`, `.mgl` and `.mgproj` files and the `song_sha256`/`plan_sha256` of both result records.

**Acceptance Scenarios**:

1. **Given** the same scripted answers, **When** aisong runs on the API mock and on the CLI fakes, **Then** the kept `.mid`, `.mgl` and `.mgproj` sha256 values are identical and both result records give the same `final.song_sha256` and `final.plan_sha256`.
2. **Given** the same scripted answers, **When** fullsong tool_use runs on the API mock and on the CLI loop fake, **Then** the window outcome (final score hash, each stage's draft hash and merged/failed/quarantined windows, note and track counts) is identical on both backends.

---

### User Story 2 - CLI songs are kept apart from API songs (Priority: P1)

A reader of `out/experiments/.../songs/index.csv` must never pool CLI songs with API songs by accident (owner Q5: separate arm, never pooled).

**Why this priority**: pooling would silently mix two arms in every downstream count.

**Independent Test**: after a CLI aisong run, the index rows name the arm `<provider>-cli` (for example `claude-cli`), the files lie under that arm's folder, and the command column contains `--backend cli`; an API run keeps the arm `<provider>` and a command column without `--backend`.

**Acceptance Scenarios**:

1. **Given** a CLI aisong run, **When** the song is kept, **Then** every index row's arm is `claude-cli`, its path starts with `claude-cli/` and its command column ends with `--backend cli`.
2. **Given** an API aisong run, **When** the song is kept, **Then** the rows are exactly as before this feature (arm `claude`, command without a backend).

---

### User Story 3 - Keep-copy works for CLI songs (Priority: P2)

An operator copies the kept songs with `--keep-copy DIR`; the verify pass must check CLI songs the same way as API songs.

**Independent Test**: a CLI aisong run with `--keep-copy` writes `keep-copy.json` with `verify.verified: true`.

**Acceptance Scenarios**:

1. **Given** a CLI aisong run with `--keep-copy DIR`, **When** it finishes, **Then** `keep-copy.json` reports verified with one checked row whose arm is `claude-cli`.

### Edge Cases

- The CLI arm name is derived from the provider (`claude` gives `claude-cli`); a provider name that already ends with `-cli` is not changed again.
- The cost column of the keep-copy row for a CLI run is `0.000000` (nothing is booked on the CLI backend, MG-1217).
- A song that fails to be kept gives `song_kept: false` and no `song_sha256`/`plan_sha256` fields (never empty-string hashes).
- Fake runs are `mock: true` and never evidence; the parity proof is a plumbing proof, not a model comparison.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Songs kept on the CLI backend MUST use the arm `<provider>-cli`; songs kept on the API backend MUST keep the arm `<provider>`.
- **FR-002**: The songs index MUST keep its nine columns (`file,kind,experiment,arm,unit,seed,model,sha256,command`) with no new index version; the command column of a CLI run MUST end with ` --backend cli`; the API command text MUST stay unchanged.
- **FR-003**: Both backends MUST write songs through the same song writer, so the same final score and plan give byte-identical `.mid`, `.mgl` and `.mgproj` files.
- **FR-004**: The aisong result record's `final` block MUST carry `song_sha256` (the kept `.mid`) and `plan_sha256` (the kept `.mgl`) on both backends whenever the song was kept.
- **FR-005**: `--keep-copy` and its verify pass MUST accept CLI songs without change to the keep-copy columns.
- **FR-006**: An offline parity test MUST run the same scripted answers through the API mock adapter and the CLI fakes and compare: `.mid`/`.mgl`/`.mgproj` sha256 (aisong), `final.song_sha256`/`final.plan_sha256` (aisong) and the window outcome (fullsong tool_use: `report.final.hash`, each stage's `draft_hash` and merged/failed/quarantined lists, note and track counts; times, revision ids and wire/cost fields excluded).
- **FR-007**: The parity test MUST never start the real `claude` program; fakes are recorded `mock: true`.

### Key Entities

- **Kept song row**: one line of `songs/index.csv` (file, kind, experiment, arm, unit, seed, model, sha256, command).
- **Final block**: the aisong result record's summary of the finished song, now with `song_sha256` and `plan_sha256`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the scripted parity answers, 3 of 3 kept aisong files (`.mid`, `.mgl`, `.mgproj`) have identical sha256 across the two backends.
- **SC-002**: For the scripted fullsong tool_use parity run, 100% of windows have the same outcome on both backends.
- **SC-003**: 100% of CLI index rows name the `-cli` arm and `--backend cli`; 0 API rows change.
- **SC-004**: The CLI keep-copy verify reports verified with 0 errors.

## Assumptions

- Lead decision (reversible, recorded as divergence D-1219-1): the gap analysis (C5) proposed a `backend` column in `index.csv` as a new index version. This feature instead keeps the nine columns and separates the arm (owner Q5) and the command text, because the research readers (`docs/lab/keep_songs.py`, the evidence integrity and equivalence tools) read the fixed nine-column index; a separate arm already prevents pooling.
- The CLI single-turn and loop fakes answer from the same scripted mock as the API mock adapter (MG-1215 `--mock yes`), so equal answers are guaranteed by construction in the test.
- fullsong keeps no song files; its parity is checked on window outcomes.
