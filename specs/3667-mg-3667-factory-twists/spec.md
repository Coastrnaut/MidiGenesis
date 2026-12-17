# Feature Specification: Song factory twists as named, hashed prompt variants (MG-3667)

**Feature Branch**: `feat/mg-3653-factory-core`

**Created**: 2026-12-17

**Status**: Draft

**Input**: Owner decision 200 (2026-12-17), full parity with the harness, gap G-2 (parity rows 35-37). Predecessor: MG-3654 (prompt sheets and assembly).

## Background

The harness that made the songs of 2026-12-13 to 12-16 added a "twist" to some industrial prompts:
- one of three short twist paragraphs was chosen by the song number modulo 4, and remainder 0 meant no twist;
- the prompt files of songs not yet started were edited in place during a pause;
- the original prompts were saved to a side folder, and a table recorded which song got which twist;
- the song notes later found the twist by searching the prompt text.

So the prompt a song was sent depended on a hand step outside the prompt sheet. A song's record could not say which twist it got, except by reading the text back.

This feature makes twists part of the prompt sheet. A sheet may carry a **variant table** (named texts) and an **assignment rule**. Assembly picks one variant per brief, fills it into the template, and records the variant's id and text hash in the prompt manifest. The manifest is copied into each song's record (MG-3659), so the twist is known from the record and never from the prompt text. There is no way to edit a planned prompt.

## Clarifications

### Session 2026-12-17

- Q: How does the seeded rule pick a variant? → A: With the factory's documented seeded generator (the one MG-3653 uses), seeded from the brief's seed number XOR the first 16 hex digits of the sheet's hash read as a number, so the same brief and sheet always give the same variant. An optional `none_weight` (a whole number from 0) adds "none" as a choice with that weight; every variant has weight 1. (Lead decision, reversible.)
- Q: Where does the brief's number come from for the mod rule? → A: From the brief's own `number` (its place in its pool, from 1; `factory prompt --number N` picks that brief). A single brief, whose number is 0, is refused for a mod-rule sheet with `factory.sheet_variant`. (Lead decision, reversible.)
- Q: What does the <<TWIST>> slot hold for "none"? → A: The empty text, so the template's surrounding text stays the same; a sheet author places the slot where an empty paragraph reads well. (Lead decision, reversible.)
- Q: May a built-in sheet carry variants? → A: Not in this feature. The six MG-3654 built-ins keep their bytes and pinned hashes. Twisted sheets are sheet files (mg.factory.sheet/1 JSON), so a run uses a file the run folder keeps. (Lead decision, reversible.)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A sheet with twists assigns them by rule (Priority: P1)

A factory operator writes a sheet file with three twist texts and a "mod 4" rule. Every prompt assembled from it carries the twist the rule gives that song, and the prompt manifest says which twist it was and the hash of its text.

**Why this priority**: This is the parity gap: the harness's twists must be reproducible and recorded per song.

**Independent Test**: Assemble 8 briefs numbered 1-8 with a mod-4 map [none, a, b, c]; check the variant ids, the counts and the golden hashes.

**Acceptance Scenarios**:

1. **Given** a sheet with variants a, b, c and the rule mod 4 with map [none, a, b, c], **When** briefs 1 to 8 are assembled, **Then** briefs 4 and 8 get "none" and the other six get a, b or c (1→a, 2→b, 3→c, 5→a, 6→b, 7→c).
2. **Given** the same inputs assembled twice, **When** the outputs are compared, **Then** every system text, user text and manifest is byte-identical.
3. **Given** a twisted prompt, **When** its manifest is read, **Then** it holds `variant` {id, sha256 of the variant text, rule}, and for "none" the id is "none" and the sha256 is the hash of the empty text.

---

### User Story 2 - Seeded assignment (Priority: P2)

A sheet may use the seeded rule instead, so twists are spread by the brief's seed rather than by number.

**Why this priority**: Useful for pools that are not numbered in a meaningful order; not needed for harness parity.

**Independent Test**: Assemble the same brief twice and a set of briefs with different seeds; the variant is the same for the same brief and spread across variants for different ones.

**Acceptance Scenarios**:

1. **Given** a seeded sheet, **When** one brief is assembled twice, **Then** it gets the same variant both times.
2. **Given** a seeded sheet with `none_weight` 0, **When** 50 briefs with different seeds are assembled, **Then** no brief gets "none" and more than one variant is used.

---

### User Story 3 - Bad tables are refused before any send (Priority: P1)

A sheet whose variant table or rule is wrong is refused when it is read, before any prompt is written.

**Why this priority**: A wrong table would silently change what songs are asked.

**Independent Test**: Load each planted bad sheet and check the refusal code and message.

**Acceptance Scenarios**:

1. **Given** a sheet whose map names an unknown variant, **When** it is loaded, **Then** it is refused with `factory.sheet_variant` naming the id.
2. **Given** duplicate variant ids, an id named "none", an id with characters other than a-z, 0-9 and -, a divisor below 1, a map whose length is not the divisor, an empty variant text, a <<TWIST>> slot without variants, or variants without a <<TWIST>> slot, **When** the sheet is loaded, **Then** each is refused with `factory.sheet_variant`.
3. **Given** a mod-rule sheet and a single brief (number 0), **When** a prompt is assembled, **Then** it is refused with `factory.sheet_variant` and nothing is written.

### Edge Cases

- A sheet without variants and without the slot behaves exactly as in MG-3654: same bytes, same hashes, and its manifest has no `variant` field.
- The variant text counts toward the system or user size limit of the part it lands in.
- A changed variant text or rule changes the sheet hash, so a sheet with a changed table is a different sheet; the sheet's version should be raised, as for any sheet change.
- A twist text that contains a slot marker (`<<` ... `>>`) is refused with `factory.sheet_slot`, as for any sheet text.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A prompt sheet MAY carry `variants`: a list of {id, text}. Ids are 1-32 characters of a-z, 0-9 and -, unique, and never "none". Texts are non-empty, at most 4,000 bytes, with no carriage returns.
- **FR-002**: A sheet with variants MUST carry `assign`, one of:
  - {rule: "mod", divisor D (1-64), map: D entries, each a variant id or "none"}; brief number n gets `map[n mod D]`;
  - {rule: "seeded", none_weight W (0-64, default 0)}; the variant is drawn with the factory's documented seeded generator (splitmix64) from the brief's seed and the sheet hash (as in the clarification), each variant with weight 1 and "none" with weight W.
- **FR-003**: A sheet with variants MUST place the `<<TWIST>>` slot exactly once in its template (never in the system text, which stays the same for every song of a sheet), and a sheet without variants MUST NOT use it.
- **FR-004**: Assembly MUST fill `<<TWIST>>` with the chosen variant's text, or the empty text for "none".
- **FR-005**: The prompt manifest of a sheet with variants MUST record `variant` {id, sha256 (of the filled text), rule ("mod D" or "seeded")}. A sheet without variants MUST give a manifest with no `variant` field and the same bytes as before this feature.
- **FR-006**: Variants and the rule MUST be part of the sheet's canonical JSON, so they are covered by the sheet hash and the manifest's sheet hash.
- **FR-007**: Every rule in FR-001 to FR-003, and a mod-rule sheet assembled without a brief number, MUST be refused with `factory.sheet_variant` before any prompt file is written.
- **FR-008**: There MUST be no command or function that edits an assembled or planned prompt to add a twist; a prompt's bytes depend only on the sheet, the brief and the brief number.
- **FR-009**: `midigenesis factory prompt` MUST accept a twisted sheet file; the manifest it prints and writes (prompt.json) names the chosen variant.

### Key Entities

- **Variant**: a named twist text in a sheet (id, text).
- **Assignment rule**: how a brief gets a variant (mod with a map, or seeded with a none weight).
- **Variant record**: the manifest's `variant` field (id, sha256, rule), copied into the song record by MG-3659.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For 8 briefs numbered 1-8 with a mod-4 map [none, a, b, c], 6 prompts carry a twist and 2 carry none, and their manifests match pinned golden hashes on every run.
- **SC-002**: Every bad table in User Story 3 is refused with `factory.sheet_variant` (or `factory.sheet_slot` for a slot marker in a text), and no prompt file is written.
- **SC-003**: The pinned golden hashes of the six MG-3654 built-in sheets and their manifests are unchanged.
- **SC-004**: A seeded sheet gives the same variant for the same brief on every run.

## Assumptions

- Twist texts are written by the operator for the product; nothing is copied from the harness's twist paragraphs.
- The song record (MG-3659) copies the prompt manifest, so no change to the record format is needed here.
- Golden tests use synthetic sheet files and briefs only.
