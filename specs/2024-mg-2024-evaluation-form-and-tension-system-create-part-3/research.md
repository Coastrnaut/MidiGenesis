# Research: MG-2024 label material reuse

## R1 What "label" means
- Decision: the section type (label without trailing digits, as `parseForm` derives it; explicit sections declare it).
- Rationale: form labels must be unique (chorus1, chorus2), so equal labels never occur literally; the type is the
  shared name. Alternatives: literal label (never matches); a user-given sharing map (out of scope).

## R2 When the copy happens
- Decision: after groove and humanization, before the lyric, channel assignment and the final-chorus lift.
- Rationale: every earlier step (theme recurrence, orchestration, template filtering, guards, groove, humanization)
  may treat two sections differently; copying last makes the sharing hold by construction. The lyric and lift are
  deliberate later edits of specific sections. Alternatives: copying engine output per section (later steps break the
  equality); seeding the engines identically (recurrence and humanization still differ).

## R3 Harmony
- Decision: sharing sections take the first section's chords at the harmony step (no progression generated for them).
- Rationale: copied notes must sit on the same chords; chords are also part of "material". The harmony stream is not
  drawn for sharing sections, which only changes songs with the flag on.

## R4 Conditions
- Decision: same type and bar count, energy, declared tension, and template part list; else not shared, reported.
- Rationale: a copy can only be exact when the sections are the same length and the generator would treat them alike.

## R5 Package
- Decision: `shareLabelMaterial` stored in the song package only when true (as the other opt-in flags).
