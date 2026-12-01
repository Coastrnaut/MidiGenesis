# Research: MG-520 Piano key audition

Sources: both were already registered, so this feature adds no new source IDs. S300 (Qt 6 QWidget, Events section) and S151 (MIDI Association, Summary of MIDI 1.0 Messages) have their informs lists extended to include MG-520. Details are in docs/round3/research/mg-520-piano-key-audition.md.

## Decision 1: Several independent stop paths

- **Decision**: stop on mouse release, focus out, hide, Escape, application deactivation, preemption and destruction. Notes are also finite: at most 4 s plus the release.
- **Rationale**: per S300, a widget gets the release for a press even when the pointer leaves it. A popup that appears while the button is held takes the mouse events, though, so the release can be lost. Focus-out and the length cap cover that case.
- **Alternatives**: stop on release only (rejected because the release can be lost).

## Decision 2: Cancel means immediate silence

- **Decision**: every cancel stops the transport at once. The rendered release tail is not played out.
- **Rationale**: per S151, All Sound Off turns oscillators off and sets their envelopes to zero as soon as possible. A cancelled audition should behave the same way so nothing that sounds like a stuck note remains.

## Decision 3: One shared transport owner

- **Decision**: reuse the instrument-preview owner, labelled "key audition".
- **Rationale**: this keeps the MG-512 rule of one owner for all playback and matches MG-515's pitch audition.

## Decision 4: Lock enforcement in the core edit

- **Decision**: `edit::setTrackProgram` refuses changes to locked tracks.
- **Rationale**: the instrument browser (`setTrackInstrument`) and the MG-294 preview already refuse them. Putting the check in the shared operation means no caller can bypass the lock.
