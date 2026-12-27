# Feature Specification: The preview's tempo is the tempo in the written file (MG-4284)

**Feature Branch**: `fix/mg-4283-4285-true-messages`

**Created**: 2026-12-23

**Status**: Draft

**Input**: "`generate --prompt "slow trance" --read-back` says 128 BPM but the written MIDI has 80. The preview's tempo must equal the tempo in
the written file for a slow, a fast, an "upbeat" and a moderate word. List every other caller and say whether it is right."

The preview shows how a brief was read before any notes exist. For a word such as "slow" the program has two readings. The older one takes an
end of the preset's own tempo band; it is kept only to repeat songs that were stored with it. The newer one keeps the word inside a fixed
range (slow 60 to 80, fast 130 to 160, "upbeat" 110 to 130 BPM). A new song uses the newer reading, but the preview still uses the older one.

Tried on 2026-12-23 with a build of commit 62e1f66360 (the code at fault is the same on main 8e4407646f):

| Brief | Preview says | Written file has |
|-------|--------------|------------------|
| slow trance | 128 | 80 |
| fast lofi hip hop | 84 | 130 |
| upbeat pop song | 124 | 112 |
| upbeat techno | 135 | 130 |
| mid-tempo house | 124 | 124 |

## Clarifications

### Session 2026-12-23

No person was asked. Each answer is the careful and reversible default.

- Q: Which side is changed when the preview and the song differ? → A: the preview (FR-001, FR-005).
- Q: What does the line say for a word with a fixed range? → A: `inferred from "slow", the 60-80 BPM range, preset progressive_trance`, the same
  words as the line that `generate` prints (FR-002).
- Q: Does the JSON answer get new fields for the range? → A: no; its schema stays `mg.brief_readback/1` (FR-004).
- Q: Is the ignored length in words repaired here too? → A: no; it is a known limit and has its own id, MG-4299 (Assumptions).
- Q: Which public page describes the tempo line of the preview? → A: one passage of `docs/guides/engines.md`, which says that the preview does not
  know the ranges yet; it changes with this feature (FR-007).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The preview shows the tempo I will get (Priority: P1)

A person checks a brief with `--read-back` before writing the song, and trusts the tempo shown.

**Why this priority**: a preview that shows another tempo than the song is worse than none.

**Independent Test**: run the preview and the real command with the same brief and seed, and read the tempo from the bytes of the written file.

**Acceptance Scenarios**:

1. **Given** the brief "slow trance", **When** the preview and the song are made, **Then** both have 80 BPM.
2. **Given** the brief "fast lofi hip hop", **When** the preview and the song are made, **Then** both have 130 BPM.
3. **Given** the brief "upbeat pop song", **When** the preview and the song are made, **Then** both have the same tempo, between 110 and 130 BPM.
4. **Given** the brief "mid-tempo house", **When** the preview and the song are made, **Then** both have the preset's own tempo.

---

### User Story 2 - The preview says truly where the tempo comes from (Priority: P2)

The words after the tempo name its source. "low end of preset progressive_trance" would be false for 80 BPM, because that preset starts at 128.

**Why this priority**: the right number with a wrong reason still misleads the person who wants to change it.

**Independent Test**: read the tempo line of the preview for one word of each kind.

**Acceptance Scenarios**:

1. **Given** a slow, a fast or an "upbeat" word, **When** the preview is shown, **Then** the line names the word, its fixed range and the preset.
2. **Given** a moderate word, **When** the preview is shown, **Then** the line says that the tempo is the default of the preset.
3. **Given** `--json`, **When** the preview is shown, **Then** the tempo field has the same five members as before.

### Edge Cases

- A tempo in numbers beside a word ("slow house at 124 bpm"): the number wins in the preview, as in the song.
- `--tempo` beside a word: the preview shows the edited tempo, as before.
- Two tempo words: the first one counts, in both.
- A song stored with the older reading: repeating it gives the same bytes as before; the preview is not used there.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The preview MUST read tempo words the way a new song reads them.
- **FR-002**: For a word with a fixed range, the preview's tempo line MUST name the word, the range in BPM and the preset. It MUST NOT speak of
  an end of the preset's band.
- **FR-003**: For a moderate word, the line MUST say that the tempo is the default of the preset.
- **FR-004**: The preview's answer in JSON MUST keep its schema, fields and field names; only the tempo's value changes.
- **FR-005**: The tempo and the bytes of new songs, and of repeated stored songs, MUST NOT change.
- **FR-006**: Every place that reads tempo words MUST be listed with a verdict ([research.md](research.md)).
- **FR-007**: The guide `docs/guides/engines.md` MUST say that the preview shows the same tempo as the song.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the five briefs of the table, the preview's tempo and the tempo in the written file are equal, 5 of 5 (before: 1 of 5).
- **SC-002**: No tempo line of a slow, fast or "upbeat" word contains "low end", "high end" or "default of".
- **SC-003**: With the fault put back, the check of SC-001 fails.
- **SC-004**: The checks of new and of repeated songs from before this feature pass with their expected values unchanged (FR-005).
- **SC-005**: Every call that reads tempo words in the source is a row of research.md with a verdict (FR-006), and `docs/guides/engines.md` says
  that the preview shows the same tempo as the song (FR-007).

## Assumptions

- The written file is right and the preview is wrong: the fixed ranges are the decided behaviour of new songs (MG-1405).
- The wording of the older contract, `specs/3329-mg-3329-full-review-group-draft-02a/contracts/read-back-cli.md`, stays as its record; the new
  wording is in [contracts/tempo-line.md](contracts/tempo-line.md).
- Known limit, not repaired here: the preview ignores a length given in words ("two minutes long"), which the song obeys, so its number of bars
  can be wrong. In the same way its list of instruments can lack a part that the song gets. MG-4299 is the feature for both.
