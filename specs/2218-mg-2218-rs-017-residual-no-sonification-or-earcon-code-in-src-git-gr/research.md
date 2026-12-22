# Research: sound cues

## R1 What exists

- **Finding**: no cue code. Key audition plays the pitch of a key; it says nothing about rests or locks. The note cursor of the
  layered roll visits editable notes only, so it never stops on a rest or on a locked note.
- **Decision**: add a listening position that steps through time.

## R2 Which output

- **Decision**: a preview player of its own (the class the studio already uses), started only while the shared transport is silent.
- **Rationale**: the shared transport has one owner. Claiming it for a cue would drop the loaded song and its paused position on
  every step.
- **Alternatives considered**: claiming the transport as key audition does; an operating-system beep (cannot tell three cues apart).

## R3 Keys

- **Decision**: N and Shift+N. The full stop is the Stop command and the comma belongs to Settings; N is free in the roll and in the
  window.

## R4 How the cues differ

- **Decision**: note is one tone of 880 Hz and 70 ms; rest is one soft tone of 220 Hz and 120 ms; locked is two tones of 440 Hz and
  45 ms with a gap of 45 ms. They differ in number of tones and length as well as in pitch (WCAG idea: never one property alone).
