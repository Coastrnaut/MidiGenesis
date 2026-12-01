# Research: MG-512 Transport state

Sources (registered in docs/research/sources.json; notes in docs/round3/research/mg-512-transport-state.md):

- S480 Qt 6 QAudioSink documentation, "State and error handling": `suspend()` keeps buffered data, `stop()` releases the resource, and `reset()` discards buffered data immediately. Every state change emits `stateChanged`.
- S481 Ableton Live 12 Reference Manual, 6.3 "Transport and Playback": the position fields show bars/beats/sixteenths and a stop action returns the insert marker to the start position. The application has one transport for the arrangement.

## Decision 1: Where the ownership rules live

- **Decision**: In a Qt-free core state machine. The Qt service mirrors it.
- **Rationale**: Ownership and the seek/pause/stop rules can then be tested in the core-only preset (FR-006). The player only moves PCM.
- **Alternatives**: Put the rules in PreviewPlayer (rejected: needs Qt Multimedia, and the core preset could not test them). Put a flag in each panel (rejected: that is today's defect).

## Decision 2: Pause semantics

- **Decision**: Pause stops pulling frames but keeps the sink open and the position (S480 suspend semantics). Stop deletes the sink and resets to 0, the existing PreviewPlayer behaviour.
- **Alternatives**: Pause as stop plus remembered position (rejected: an unnecessary device restart).

## Decision 3: Preemption instead of mixing

- **Decision**: Only one owner at a time. A new claim stops the previous owner and notifies it.
- **Rationale**: The acceptance requires no conflicting ownership. Mixing an audition with the song would also blur the A/B comparison.
- **Alternatives**: A cue/preview bus mixed over the song (Live's Cue mode needs separate outputs, S482/18.6). This is out of scope and needs device routing.

## Decision 4: Stale detection

- **Decision**: An explicit invalidation by owner. Document changes invalidate the song, and a backend change invalidates everything.
- **Alternatives**: Hash the composition before every play (rejected for now: the MG-518 cache will key renders by revision hash).
