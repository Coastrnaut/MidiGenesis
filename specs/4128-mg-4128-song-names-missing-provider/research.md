# Research: MG-4128

- **Decision**: one Qt-free reader for all three places. **Rationale**: the same wording everywhere (SC-001), testable
  without Qt. **Alternatives**: per-place code (three wordings), or calling `resolveReferences` (it resolves a list; the
  song holds one choice).
- **Decision**: the command line names the recorded provider without saying whether it is set up. **Rationale**: the
  profiles live in the studio's per-user settings, which the Qt-free command line does not read; guessing would be a
  false statement. **Alternatives**: read the settings file directly (a second reader of the studio's settings format).
- **Decision**: studio2 notifications plus the status line. **Rationale**: the banner stays until dismissed or resolved;
  the status line also serves the classic window. **Alternatives**: a dialog (modal, blocks the song opening).
