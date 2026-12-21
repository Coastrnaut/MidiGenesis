# Feature Specification: Drums that follow the parts in the tools and the window

**Feature Branch**: `feat/g-engines-4`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3830, follow-up of MG-2073. AC-1: when a person asks for drums that follow the parts in a tool that makes a song or in the window, `drumsFollowParts` is set and the notes equal `generate --drums-follow-parts` for the same request; without it the output is unchanged.

## Clarifications

### Session 2026-12-21

Decided with documented defaults (all reversible); no question went to the owner.

- Q: Which comparison counts as "the notes equal" for the tool, which stores its draft window by window and may cut a note at a section's end? → A: Track, start and pitch of every note, before any revision round. The cut only shortens a note and also happens without the rule. In the window it is the whole note.
- Q: What happens when the dialog plans with a model? → A: The rule is applied to the song made from the plan. The model is not told and the text sent does not change.
- Q: Does the dialog remember the switch? → A: No. It is off each time, so nobody gets changed drums without asking.
- Q: Where can a person see afterwards that the rule was used? → A: In the window, in the song's stored request; in the tool, in the result's note.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Ask for it in the window (Priority: P1)

A person who starts a song in the studio's composition dialog switches on "Drums follow the other parts" and gets the same song as the command line gives for the same request.

**Why this priority**: Today only people who use the command line can have it.

**Independent Test**: Set the dialog's fields, switch it on, and compare the song with one made by the command from the same stored request.

**Acceptance Scenarios**:

1. **Given** the composition dialog with the switch on, **When** the person creates the song, **Then** the song's stored request has the rule on and its notes equal those of the command for that request.
2. **Given** the dialog as it opens, **When** the person changes nothing about the drums, **Then** the switch is off and the request and the song are those of before this feature.
3. **Given** the switch on and planning with a model chosen, **When** the plan comes back, or the offline planner takes over, **Then** the song made from that plan also has the rule on.

---

### User Story 2 - Ask an assistant for it (Priority: P1)

A person asks an assistant that works through the musical tools for a song whose drums follow the parts. The assistant sets one field of the tool that composes a song.

**Why this priority**: The assistant can otherwise only say that the choice exists.

**Independent Test**: Call the tool with and without the field on an empty workspace and compare the stored draft with the command's song for the same request.

**Acceptance Scenarios**:

1. **Given** a song workspace and the permission to write drafts, **When** the tool is called with the field on and no revision rounds, **Then** every track of the draft has the starts and pitches of the command's song for the same request, and the result says that the drums follow the parts.
2. **Given** the same call without the field or with the field false, **When** it runs, **Then** the draft and the result are those of before this feature.
3. **Given** any call, **When** it runs, **Then** the main version of the song is untouched, as before.

### Edge Cases

- The song has no drums or no other part: the rule has nothing to change; the song is made without an error, as with the command.
- The field holds something that is not true or false: the call is refused and nothing is written.
- Only this field is given: the reference song is composed with the rule on; like any other option it is then named after its style, not "reference study".
- Revision rounds are asked for: they run on the song made with the rule and may change notes afterwards, as they may for any song.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The composition dialog MUST offer a switch for drums that follow the other parts. It is off when the dialog opens, has a spoken name, can be reached and changed with the keyboard, and is not remembered.
- **FR-002**: With the switch on, the request the dialog makes MUST have the rule on, on every way the dialog can create a song (offline, with a local model, with the cloud model). The text sent to a model, the number of requests and the chosen provider MUST NOT change, and nothing is sent again.
- **FR-003**: The song composition tool `song.compose_draft` MUST accept an optional true/false field `drums_follow_parts`, default false, and pass it to the request it composes. Any other value MUST be refused with nothing written.
- **FR-004**: With the rule on, the notes MUST equal those of `generate --drums-follow-parts` for the same request. In the tool, whose drafts are stored window by window, this holds for the starts and pitches of every track before any revision round.
- **FR-005**: Without the rule, requests, songs and tool results MUST be the same as before.
- **FR-006**: The tool's result MUST say that the drums follow the parts when the field is on.
- **FR-007**: The guides and the tool reference MUST name both routes.

### Key Entities

- **Song request**: the existing stored request; the rule is its existing field from MG-2073. No new stored field.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On each of the two routes, the song made with the rule on matches the command's song for the same request in 100% of its notes (FR-004's measure).
- **SC-002**: On each route, the song with the rule on differs from the song without it for the test request, so a route that ignores the switch fails the check; a planted route that ignores it is caught.
- **SC-003**: With the rule off, the song and the request on each route are identical to those of a request that never names the rule.

## Assumptions

- "The window" is the composition dialog that already holds the musical choices of a new song. The simple page takes only a description and basic settings and stays as it is.
- "The tools that make a song" is `song.compose_draft`, the only tool that composes a whole song from a request. Tools that make one part have no other parts to follow.
- The project command `compose` is not a tool or a window and is not changed; its people have `generate --drums-follow-parts`.
- No network, no cost, no new permission.
- Depends on MG-2073 (the rule itself, on the same branch).
