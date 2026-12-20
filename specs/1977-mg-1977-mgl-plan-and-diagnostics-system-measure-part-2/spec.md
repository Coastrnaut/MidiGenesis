# Feature Specification: Plan artist-name scan (MG-1977)

**Feature Branch**: `feat/g013-mgl`

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-1977: Plan artist-name scan. Before an AI-written MGL plan is realised, the planner scans
the plan text for names on an owner-maintained artist, band and song deny list supplied by the caller (case-insensitive,
whole-word) and for in-the-style-of imitation phrases. Any hit is flagged as the refusal reason plan.artist_reference
naming the line and the match, so the plan is not accepted and not realised. The deny list is never committed; tests use
synthetic planted names only."

**Source**: CAP-0413 AC-4 (R-IDEA-6604, "text scan of AI plans for artist, band or song names with an owner-maintained
deny list and 'in the style of' phrases"). Nearest: MG-735. Ledger acceptance AC-4, test `ai.plan_artist_scan`.

**Background**: the person's brief is already screened for imitation phrases (`composer.brief.artist_reference`), but a
plan written by the model is not: a model reply may name an artist or ask for a style imitation in its TITLE or comments
and still be accepted and realised. The project's rule is "no artist imitation, no copied songs".

## Clarifications

### Session 2026-12-20

Autonomous run: each answer is a reversible lead default under CLAUDE.md (resolve clarify questions with documented
defaults), reported in the agent's summary.

- Q: Which plans are scanned: only model-written replies, or also the person's own MGL and the offline plan? → A: Every
  text that goes through the planner's plan check: model replies (first reply and repair replies) and the person's local
  repair of a refused plan (it is the same plan, edited). The offline plan goes through the same check with no list; it
  is built from the brief, which `composer.brief.artist_reference` already screened. MGL the person writes in the
  editor outside the planner is not scanned.
- Q: What happens after a refusal: does the session stop, or does the existing repair turn ask the model again? → A: The
  reason is an ordinary refusal reason, so the existing repair turn sends it back to the model like any other reason;
  no new stop rule.
- Q: May the reason text repeat the matched private list entry? → A: It repeats only the text as written in the plan
  (the model's own words at that place), clipped to 80 bytes; no other list entry and not the list itself is ever
  written to a reason, record or log.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A plan that names a listed artist is refused before realisation (Priority: P1)

The owner keeps a private deny list of artist, band and song names (outside the repository). When the planner checks a
model's MGL plan with that list, any plan whose text names a listed entry, in any letter case, is refused with
`plan.artist_reference`, and the reason says where (line) and which entry matched. A refused plan is never adopted, so it
is never realised into notes.

**Why this priority**: this is the acceptance (AC-4) and the project's no-imitation rule.

**Independent Test**: check a plan whose TITLE contains a synthetic planted name, with a deny list holding that name in a
different letter case: the check is not ok, a reason with code `plan.artist_reference` names the line and the entry, and
no draft is returned.

**Acceptance Scenarios**:

1. **Given** a deny list holding the planted name "Zorblax Quintet" and a plan whose comment says "zorblax quintet
   vibes", **When** the plan is checked, **Then** it is refused with `plan.artist_reference` naming line and entry.
2. **Given** the same list and a plan that does not contain the name, **When** the plan is checked, **Then** no
   `plan.artist_reference` reason is given and the plan is accepted as before.
3. **Given** the planted name "Vel" on the list and a plan containing the word "velvet", **When** the plan is checked,
   **Then** nothing is flagged (whole-word match only).

---

### User Story 2 - An in-the-style-of phrase is refused even without a list (Priority: P1)

Any model plan that uses an imitation phrase ("in the style of", "in the manner of", "sounds like", "like the band",
"like the song", "a cover of"), in any letter case, is refused with `plan.artist_reference` naming the line and the
phrase, whether or not a deny list is given.

**Why this priority**: the fail mode of AC-4 is exactly a plan saying "in the style of" an artist passing.

**Independent Test**: check a plan with the comment "In The Style Of someone" and no deny list: refused with
`plan.artist_reference`, the phrase named.

**Acceptance Scenarios**:

1. **Given** no deny list and a plan comment "In The Style Of a planted band", **When** the plan is checked, **Then** it
   is refused with `plan.artist_reference` naming "in the style of".
2. **Given** a plan without any phrase or listed name, **When** it is checked, **Then** the result is unchanged from
   today (same reasons, same draft).

---

### User Story 3 - The deny list is read from the owner's text (Priority: P2)

The owner's list is plain text: one entry per line; blank lines and lines starting with `#` are ignored; surrounding
spaces are trimmed. The planner's options carry the loaded list.

**Why this priority**: the owner maintains the list by hand; reading it must be simple and predictable.

**Independent Test**: load a text with a comment, a blank line, and two padded entries: exactly the two trimmed entries
are returned.

**Acceptance Scenarios**:

1. **Given** the text "# private\n\n  Zorblax Quintet \nQuib Ferro\n", **When** it is loaded, **Then** the list is
   ["Zorblax Quintet", "Quib Ferro"].

### Edge Cases

- A listed entry made of several words matches when the words appear with any run of spaces or tabs between them.
- A listed entry next to punctuation ("Zorblax Quintet," or "(zorblax quintet)") matches; one inside a longer word does
  not.
- Letter case is folded for ASCII letters; other bytes are compared exactly.
- An empty list scans only the phrases. Entries shorter than 2 characters are ignored (they would flag ordinary words).
- Several hits: every hit is a separate reason, in line order, up to the planner's existing reason limit.
- A plan that also fails other checks still carries the `plan.artist_reference` reason.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The planner's plan check MUST scan the whole extracted MGL plan text (TITLE, names, comments, every line)
  for imitation phrases and, when a deny list is given, for listed entries, before the plan can be accepted.
- **FR-002**: Every hit MUST give a refusal reason with code `plan.artist_reference`, the location `line N`, and a
  message quoting the matched text as written in the plan (at most 80 bytes); the check result is then not ok and carries no draft, so the plan is
  not realised.
- **FR-003**: Matching MUST be case-insensitive (ASCII) and whole-word: the characters before and after a match are not
  letters or digits; whitespace inside an entry matches any run of spaces or tabs.
- **FR-004**: The imitation phrases MUST be exactly: "in the style of", "in the manner of", "sounds like", "like the
  band", "like the song", "a cover of".
- **FR-005**: A deny-list reader MUST turn the owner's text into entries: one per line, trimmed, skipping blank lines and
  lines starting with `#`, dropping entries shorter than 2 characters.
- **FR-006**: The planner's options MUST carry the deny list to every plan check of a song session (first reply and
  repair replies); without a list only the phrases are scanned.
- **FR-007**: No deny list, real artist name or real song name is committed to the repository; tests use synthetic
  planted names only.
- **FR-008**: The scan MUST be offline, deterministic and part of the Qt-free core; it adds no MGL grammar or schema
  change.
- **FR-009**: Reasons, records and logs MUST never contain the deny list itself or any entry other than the matched
  text as written in the plan.
- **FR-010**: Every plan text that goes through the planner's plan check is scanned: model replies (first and repair
  replies) and the person's local repair of a refused plan; the built-in offline plan is built from the screened brief
  and is scanned for phrases only. The existing repair turn handles the refusal like any other reason.

### Key Entities

- **Deny list**: the owner's private list of artist, band and song names; supplied by the caller, never stored in the
  repository or in the song.
- **Artist-reference finding**: code `plan.artist_reference`, line, matched text (phrase or entry).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the planted plans that name a listed entry (in upper, lower or mixed case) or use one of the six
  phrases are refused before realisation in test `ai.plan_artist_scan`.
- **SC-002**: 0 false hits on the planted clean plans, including a listed short name embedded in a longer word.
- **SC-003**: The existing plan-check tests keep their results (no plan without a hit changes outcome).

## Assumptions

- "Before realisation" is the planner's plan check: a refused plan is never adopted as the session's plan, so no
  realisation starts from it (the existing contract of the check).
- The phrase list is narrower than the brief's imitation list on purpose: words such as "imitation" and "copy of" are
  ordinary musical terms in a plan (canonic imitation, a copy of the verse) and would refuse valid plans.
- Where the owner keeps the list file and how a command-line option passes it are outside this feature; the core takes
  the list as data (the studio and CLI wiring can follow under another id).
