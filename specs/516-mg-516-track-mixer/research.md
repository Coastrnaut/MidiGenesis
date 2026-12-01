# Research: MG-516

Sources (notes in docs/round3/research/mg-516-track-mixer.md):

- S485 Ableton Live 12 manual, ch. 18 Mixing:
  - 18.1: the Track Activator mutes, and Solo mutes all other tracks. Exclusive solo is the default; Ctrl-click or the Exclusive Solo option allow multiple solos. Volume and pan are per-track controls.
  - 18.6: Solo in Place and Cue preview tracks without the main output.
- S150 MIDI Association, Control Change messages table: controller 7 = Channel Volume and controller 10 = Pan (with LSBs 39/42).

## Decision 1: Combining solo, and mute wins

- **Rationale**: This matches the MG-097 render rule, so existing previews do not change. Multi-solo is a mode Live also offers.
- **Alternatives**: Exclusive solo by default (deferred to a preference).

## Decision 2: MIDI volume and pan as tick-0 CC7/CC10

- **Rationale**: They are standard, exported, and already supported by the score model and by FluidSynth rendering. There is no schema change.
- **Alternatives**: New Track fields (rejected: schema change and fixture churn); oscillator emulation of CC7/CC10 (rejected: changes existing render outputs).

## Decision 3: Preview-only trim and mute, held outside the score

- **Rationale**: The acceptance requires MIDI and playback preferences to be distinct. A "cue"-like monitoring adjustment must never leak into the music.
