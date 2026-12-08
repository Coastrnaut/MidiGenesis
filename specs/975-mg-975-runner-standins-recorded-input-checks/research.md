# Research: MG-975

- **Stand-in selection** - Decision: one stand-in program copied into a planted `--dev-bin` folder as the studio CLI,
  mode from the environment value `MG_STUDIO_STANDIN`. Rationale: the runner resolves the studio by name in the dev bin,
  so no runner change is needed; the existing mg_start_failure_standin shows the pattern. Alternative: three programs
  (more targets, same coverage).
- **Expected records** - Decision: hand-written from today's runner behaviour (exit or `timeout`, `ok`/`error_code`/
  `envelope_sha256` null, empty recorded file listed with the sha256 of empty output). Rationale: T1. Alternative:
  comparing with a Python run (a round trip through the subject).
- **No-peek list sources** - Decision: hashes only from the list files; recorded-source matches allowed only through a
  row naming the census path. Rationale: the four real matches are reviewed records and development-song copies.
  Alternative: excluding tests/fixtures/records (would hide future copies).
- **Regeneration scope** - Decision: regenerate E43's single-command capture; list the rest with reasons. Rationale:
  the others need multi-step runner realisation or recorded MCP sessions. Alternative: rerunning the runner per folder
  (slow, mock sessions not reproducible byte for byte).
- **Residual "converted"** - Decision: a residual file or an assertion map exists. Rationale: both are the conversion's
  own artefacts; pending entries stay visible in the count.
