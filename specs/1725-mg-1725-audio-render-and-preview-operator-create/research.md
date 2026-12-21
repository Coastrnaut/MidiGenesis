# Research: audio of a given revision

- **Decision**: a format of `studio export`. **Rationale**: version choice, refusals, dry run, overwrite rule and manifest
  exist there and are tested. **Alternatives**: `studio render` (a second copy of those rules); `midigenesis render` with a
  project path (that command reads files, not versions).
- **Decision**: built-in instruments with default settings. **Rationale**: always present and repeatable; the instrument
  set has an id (`midigenesis-osc-v1`) that the result can name. **Alternatives**: a SoundFont backend, which is loaded by
  the desktop part and needs a person's approval on that machine.
- **Decision**: mute and solo follow the score; `--exclude-muted` is refused for `wav`. **Rationale**: a render never
  plays a muted track, so the option would say nothing.
- **Finding**: `MG-2246` once added `production` to the same list; its commit shows which references follow.
