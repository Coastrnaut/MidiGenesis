# Contract: summary check in the proposal detail (MG-2516)

- Touched set: (track, bar) for every bar a changed note sounds in (start bar .. bar of start + length - 1), from the
  candidate version for added notes, the base version for removed notes, and both for modified notes.
- A finding with a track is supported when (track, bar) is touched; without a track when any track touched that bar.
- Reasons: `no note changed in bar N`, `no note changed on track T in bar N`.
- Whole summary: unsupported when a summary or findings were recorded and no note changed.
- Text (only when something is unsupported): under the finding line `  (not supported by the changed notes: <reason>)`;
  after the findings `Summary check: N of M finding(s) not supported by the changed notes (this compares the summary with
  the notes, it does not judge the music).`; for the whole summary `(The summary is not supported by the changed notes:
  no note changed in this result.)`. Read only.
