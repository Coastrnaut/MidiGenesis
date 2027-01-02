# Feature Specification: An AI that writes melodies is told the strong-beat rule

**Feature Branch**: `feat/specs-done-b-0101`

**Created**: 2027-01-01

**Status**: Done earlier under MG-625 and MG-628; this spec was written afterwards

**Input**: MG-2793, AC-1: "Tell an AI writing melodies this rule explicitly {source docs/lab/songwriter-guide.md:260}"
[fail: planted: MG-628 behaviour reverted to its passed state, so this ask fails].

## Background

Nothing is built under this id. The rule is the one in the songwriter guide: chord tones on strong beats, steps or passing
tones on weak beats; melodies of chord tones only came out as arpeggios. MG-625 put it into the instructions for plans and
for hooks, and MG-628 (`specs/628-mg-628-songwriter-guide-in-role-prompts`) into the guide and the notes for each part. The
fault named in AC-1 can't apply: MG-628 in its passed state already tells the rule.

## Clarifications

### Session 2027-01-01

Autonomous run: recommended defaults taken, nobody was asked.

- Q: Which AI writes melodies? → A: The one that is asked for hooks, and the one that plans a song with its themes. The melody part's comment role is told the rule as well.
- Q: Must the whole songwriter guide be sent with every plan? → A: No. AC-1 asks for this rule only. The whole guide stays a choice that is off by default; the strong-beat half of the rule is in the plan instructions that are sent by default.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The rule reaches the AI (Priority: P1)

A musician has an AI write a hook or a whole song plan. The instructions that go with the request tell the AI which notes
belong on strong beats.

**Why this priority**: without the rule the first melodies were plain chord outlines.

**Independent Test**: catch the request to a stand-in AI and read its instructions.

**Acceptance Scenarios**:

1. **Given** a request for hooks, **When** it goes out, **Then** its instructions say that every note on a strong beat is a
   chord tone and that weak beats take steps, passing and neighbour tones, and the chord of each beat is listed.
2. **Given** a request for a song plan with the default settings, **When** it goes out, **Then** its instructions say that
   theme notes on strong beats are chord tones.
3. **Given** a request to the melody part's comment role, **When** it goes out, **Then** it holds the melody rules of the
   songwriter guide, this one included.

### Edge Cases

- No chords are known for the hook: the request says so and asks for stable notes of the key on strong beats.
- A role without rules of its own gets the earlier text, unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The instructions for hooks MUST state the rule for strong beats and for weak beats.
- **FR-002**: The default instructions for a song plan MUST state the rule for the strong beats of a theme.
- **FR-003**: The instructions for the melody part's comment role MUST hold the melody rules of the songwriter guide, with
  strong and weak beats.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In each of the three kinds of request (hooks, plan, melody comment) the rule can be read in the text that is
  sent.
- **SC-002**: A change to any of these texts makes a check fail until somebody confirms the new text.

## Assumptions

- This id asks that the AI is told, not that it obeys or that the melodies get better. No such benefit is claimed.
- No fault is planted: this is none of the five areas that still need one (decision 494). No text that a person sees before
  a send is changed here.
- The checks use a stand-in AI; nothing is sent to a real one.
