# Research: MG-525 Playback accessibility

Sources: S608 (WCAG 2.2 Understanding 4.1.3 Status Messages) and S609 (Qt QAccessible). Notes are in docs/round3/research/mg-525-playback-accessibility.md.

## D1: Status is a status message, not a focus target

- **Decision**: a status-bar label that never takes focus. Changes are announced as accessibility events.
- **Rationale**: S608 says status messages must be programmatically identifiable so that assistive technology can present them without moving focus. Progress updates are the typical example.
- **Alternative rejected**: moving focus to the transport on play, because that is a change of context.

## D2: Throttle

- **Decision**: refresh the text every 250 ms. Announce only when the text has changed, at most once per second while playing, and immediately when the state changes.
- **Rationale**:
  - S609 asks servers to notify only on real changes and to avoid costly notifications.
  - A per-tick announcement would make a screen reader read the position constantly.
  - One per second keeps users informed without that chatter.

## D3: Name equals text

- **Decision**: the label has no fixed accessible name. Its text is the spoken name and its description is "Transport status". Changes are signalled with NameChanged.
- **Rationale**: this follows the MG-529 label policy (label.hidden) and S609's NameChanged event.

## D4: Keys

- **Decision**:
  - Ctrl+Home returns to the start.
  - `[` and `]` step one bar back and forward.
  - Ctrl+Shift+Space announces the position.
- **Rationale**: none of these keys is bound in the MG-527 action map. Text fields keep printable keys for typing.
- **Alternatives**:
  - Home on its own is taken by text and list navigation.
  - Alt+Left and Alt+Right mean back and forward in Windows.
