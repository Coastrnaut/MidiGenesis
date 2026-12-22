# Feature Specification: Song and album guide, reading which section failed (MG-2608)

**Feature Branch**: `feat/r7-g146-album`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-2608 (rule-8 addition to the passed MG-640; source R8-335, CX015-0316). AC-1: show the section failing a structural constraint in the adherence output. AC-2: research R-IDEA-6290 (the production strategy roles).

## Clarifications

### Session 2026-12-22

- Q: How are the bars of a region counted in the guide's explanation? → A: As the report gives them: counted from 0, the end bar not included; the test checks the first section starts at bar 0 (lead decision, reversible).
- Q: How is the planted "MG-640 reverted" guide made? → A: The new text sits between two HTML comment markers in the guide; the planted copy drops everything between them, which leaves the passed MG-640 wording (lead decision, reversible).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Find the section that failed (Priority: P1)

A musician (or an AI agent following the guide) checks a song against its brief and sees that a structural constraint failed. The guide tells them where in the adherence report to look to learn which section failed, which bars it covers and what was asked and found, and how that relates to the whole-song summary.

**Why this priority**: The MG-640 guide says only that adherence items come "with their region"; without knowing how to read the region, a failed structure item cannot be traced to a section to revise.

**Independent Test**: Test `backlog.r8_335.ac01` runs the real adherence command on a generated song against a brief that fails one section and one whole-song item, follows the guide's reading steps on the real report, and finds the failing section and the whole-song item.

**Acceptance Scenarios**:

1. **Given** a song and a brief whose first section asks for a bar count the song does not have, **When** the adherence report is read as the guide says, **Then** the failing item is found with its section label, its section number and its bars.
2. **Given** a brief with a whole-song ask that fails, **When** the report is read as the guide says, **Then** that item is recognised as the whole song (section number -1), not a section.
3. **Given** the guide with the new reading steps removed (the passed MG-640 text), **When** the test runs, **Then** it fails.

### User Story 2 - The production strategy roles stay stated (Priority: P2)

A reader of the guide learns who does what in song production: models plan in MGL, the engines and the compiler write the notes, the tools measure; metrics are guards, not goals; only the owner's blind listening judges; the local model gets the volume and Claude the few high-leverage calls.

**Why this priority**: Research R-IDEA-6290 asks that these roles stay explicit; they exist in the MG-640 text and now get a guard.

**Independent Test**: The same test finds each role statement in the guide's MG-640 part.

**Acceptance Scenarios**:

1. **Given** the guide, **When** the test runs, **Then** each of the four role statements is present in the MG-640 part.

### Edge Cases

- A field name the guide gives that the real report does not contain fails the test (the guide cannot drift from the product).
- A report with no failing structure item: the guide says the structure part then shows only satisfied items; the test's brief always fails one.
- The guide's own check (MG-640) still passes: every command and option named is real.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The MG-640 part of the guide MUST explain, at the measuring stage, how to read the structure part of the adherence report: the items, which ones failed, and each item's region with the section label, the section number and the first and end bars (counted from 0, the end bar not included).
- **FR-002**: The guide MUST say that section number -1 means the whole song, and that the asks list and the hard-violation count give the whole-song view.
- **FR-003**: Every report field the guide names for this reading MUST exist in the real report of the current build.
- **FR-004**: The test MUST find the failing section of its brief by following the guide's steps on the real report, and MUST find the whole-song item as section -1.
- **FR-005**: The test MUST reject a planted guide that lacks the new reading steps (the guide with the marked new text removed).
- **FR-006**: The guide MUST keep the four production-strategy role statements in its MG-640 part, and the test MUST check each.
- **FR-007**: The guide's existing check (`docs.song_album_guide_mg640`) MUST still pass.
- **FR-008**: No product behaviour changes: no command, option or output change; offline; no provider.

### Key Entities

- **Adherence report**: the JSON printed by `midigenesis adherence`, with a structure part (items with a region) and an asks list.
- **Region**: section number (-1 for the whole song), section label, first bar and end bar.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the test, 1 of 1 failing section is found with the right label and bars, and 1 of 1 whole-song item is found as section -1.
- **SC-002**: 100% of the report fields the guide names are present in the real report.
- **SC-003**: The planted guide is rejected (1 of 1).
- **SC-004**: 4 of 4 role statements are present.

## Assumptions

- The adherence output fields (structure items, region, asks) come from MG-271 and MG-1445 and are unchanged here.
- The text of R-IDEA-6290 is taken from the ledger summary of the research review (the roles of the production strategy); the MG-640 text already states them.
- The new paragraph is placed in "S4 Measure", where the guide already names the adherence command.
