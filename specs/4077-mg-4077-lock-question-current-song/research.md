# Research: MG-4077

## Refuse or apply to the new song

- **Decision**: refuse with the reason.
- **Rationale**: the edit names bars and notes of the song the person looked at. In another song the same bar is other music.
- **Alternatives considered**: running the edit again on the new song (the person never saw that result); closing the question by itself when the
  song changes (a window that vanishes while someone reads it).

## How a changed song is recognised

- **Decision**: compare the whole content of the two songs.
- **Rationale**: the version number also moves when an earlier edit is stored, which must not count (FR-003), and a classic song has none. The
  comparison runs once per question, after a person has read a window.
- **Alternatives considered**: the version number; a counter of change signals (it also counts signals that change no music).

## Order of the checks after the answer

- **Decision**: Cancel first, then the comparison.
- **Rationale**: after Cancel nothing would have been stored anyway, and "cancelled" is what the person did.

## Unreadable region locks

- **Decision**: they are named only when tempo, metre or key differ anywhere in the song.
- **Rationale**: the question is about these three. An ordinary edit is refused by the lock rule before the question (MG-3931).
- **Alternatives considered**: never naming them (a tempo change would then look harmless in a listing).
