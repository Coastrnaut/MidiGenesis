# Research: MG-514

Sources (notes in docs/round3/research/mg-514-instrument-preview-selector.md):

- S482 FluidSynth API reference, "MIDI Channel Messages": all-notes-off releases voices, all-sounds-off cuts them immediately, and program change selects an instrument per channel.
- S483 FluidSynth API reference, "SoundFont Management": a SoundFont must be loaded before any sound is heard. `fluid_synth_sfload` rejects structurally defective files and returns an ID or FLUID_FAILED.

## Decision 1: Three explicit sources, Automatic by default

- **Rationale**: Automatic keeps today's MG-294 behaviour. The explicit choices let the musician force the original oscillator (for example to compare candidates with the same instrument set as the evaluation descriptors, MG-097) or insist on FluidSynth.
- **Alternatives**: A two-state toggle (rejected: no way to express "use it only when it works").

## Decision 2: The oscillator never touches the library

- **Rationale**: Loading a native DLL has side effects (MG-294 loader rules). When the musician asked for the oscillator, nothing external is loaded (SC-002).

## Decision 3: A visible fallback banner with text, not colour alone

- **Rationale**: Accessibility (WCAG non-colour cues, already used by the Round 3 design system). A stable code is kept for tests.

## Decision 4: Rights only from recorded approvals

- **Rationale**: MG-294 approvals are explicit user records. Nothing is inferred from file names or SoundFont metadata, and no legal-clearance claim is made.
