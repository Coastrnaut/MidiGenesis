# Feature Specification: Failure class with advice; adherence card (MG-3780)

**Feature Branch**: `feat/g-studio-window-3`
**Created**: 2026-12-20
**Status**: Draft
**Input**: MG-3780, split from MG-1696 (AC-2 and AC-4). Tests `backlog.cap_0247.ac02_failure_class_and_advice` [fail:
unknown failures show no class, or every failure gets the same text] and `backlog.cap_0247.ac04_adherence_card_equals_cli`
[fail: the card computes its own values].

## Clarifications

### Session 2026-12-20

- Q: Which failure codes fall in which class? → A: first match wins, in this order: Request too long = the code
  contains "too_long", "too_large", "overflow" or "too_many"; AI service did not answer = the code starts with
  "provider.", "claude.", "ai.provider.", "ai.local.", "http." or "net.", or is "plan.no_json", "plan.bad_json",
  "plan.not_object" or "plan.retries_exhausted" (the reply could not be used); Brief cannot be used = the code starts
  with "plan.", "brief", "adherence.brief." or "gen.bad_", or ends with ".invalid" or ".infeasible"; everything else,
  an empty code included, is Generation failed.
- Q: How is the class shown? → A: the status line reads "Compose failed - <label>: <advice sentence>" and one notice
  carries the same text; the job's own message stays in the job list.
- Q: What does a card item read? → A: one line per unmet item, "<constraint>: asked <requested>, got <actual>", with
  " (hard)" after hard items, in the order the adherence check lists them; the card's title line reads "Not met in
  this song (N of M checked items)".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A failed song says what kind of failure it was and what to do (Priority: P1)

A musician asks the studio for a song and it fails. The studio names the kind of failure from a short fixed list and
gives the advice for that kind: try again, shorten the request, or fix the brief.

**Why this priority**: a bare error leaves the person guessing whether to wait, retry or change the request.

**Independent Test**: make generations fail with failures of each kind, and with a failure the studio has never seen;
each shows exactly one class and its advice; the classes' texts differ.

**Acceptance Scenarios**:

1. **Given** a generation that fails because the AI service did not answer, **When** it ends, **Then** the studio shows
   the class "AI service did not answer" and the advice to try again.
2. **Given** a generation that fails because the request was too long, **Then** it shows "Request too long" and the
   advice to shorten the request.
3. **Given** a generation that fails because the brief cannot be used, **Then** it shows "Brief cannot be used" and the
   advice to fix the brief.
4. **Given** a failure the studio does not recognise, **Then** it still shows one class ("Generation failed") and the
   advice to try again.

---

### User Story 2 - The adherence card shows what the song misses from the description (Priority: P1)

A musician describes a song on the Simple Compose page. A card lists the parts of the description the song in the
window does not meet (for example the tempo or the key), with the requested and the actual value. The values are the
same the command-line adherence check prints for the same song and description.

**Why this priority**: the person sees at a glance which asked-for qualities are missing, with numbers they can trust
because they match the command line.

**Independent Test**: load a known song, type a description it partly misses, read the card, save the song and run the
command-line adherence check with the same description; every failed item and its values match.

**Acceptance Scenarios**:

1. **Given** a song at 120 BPM in C major and the description "fast song in F# minor at 170 BPM", **When** the card
   refreshes, **Then** it lists the failed tempo and key items with requested and actual values equal to the
   command-line output, and no item the command line marks as met.
2. **Given** an empty description or a song with no notes and no chords, **Then** the card is hidden.

### Edge Cases

- A cancelled generation is not a failure: no class is shown.
- A failure with an empty code is classed "Generation failed".
- A description the adherence check cannot read (it states nothing to check): the card says so in one line and lists no
  items.
- A description with every item met: the card says every checked item is met.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST class every failure of a song generation into exactly one class of a closed list of four:
  AI service did not answer (advice: try again), Request too long (advice: shorten), Brief cannot be used (advice: fix
  the brief), Generation failed (advice: try again; every failure not in the first three, unknown ones included).
- **FR-002**: The class MUST be decided from the failure's stable code only, never from its free text, by the ordered
  rules in Clarifications.
- **FR-003**: Every failed song generation started in the studio (the Compose dialog, the Simple Compose page and the
  AI routes) MUST show the class and its advice in the status line and as a notice.
- **FR-004**: Each class MUST have its own label and advice sentence; no two classes share the same text.
- **FR-005**: The Simple Compose page MUST show an adherence card listing each item of the description the song in the
  window does not meet, with the requested and the actual value.
- **FR-006**: The card's items and values MUST come from the same adherence check the command line prints for
  `adherence <song> --prompt "<description>"`; the card never computes values of its own.
- **FR-007**: The card MUST be hidden when the description is empty or the song has no notes and no chords, and MUST
  refresh when either changes.

### Key Entities

- **Failure class**: id, label, advice word (retry | shorten | fix), advice sentence.
- **Adherence card item**: constraint name, requested value, actual value, hard or soft.

## Success Criteria *(mandatory)*

- **SC-001**: Each of the four classes is shown for a failure of its kind, and an unknown failure shows exactly one class.
- **SC-002**: The four classes' texts are pairwise different.
- **SC-003**: For a song that misses two items of its description, the card lists exactly the items the command line
  marks unmet, with equal requested and actual values.

## Assumptions

- "Generation" means a studio song composition job; the AI verb and region-regeneration panels keep their own refusal
  messages (MG-1077 recovery catalogue) and are out of scope.
- The card checks the description currently on the page against the song currently in the window (both can change);
  it does not store which description made the song.
- Read-only: neither feature changes the song or resends anything; "try again" is advice to the person, never an
  automatic resend.
