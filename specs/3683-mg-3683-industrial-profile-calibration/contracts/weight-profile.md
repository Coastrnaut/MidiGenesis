# Contract: banded weight profiles and profile versions

- `weightProfileFor("industrial-v2")` returns the embedded resource `analysis.profile.industrial-v2`; a build without it
  answers `score.unknown_profile`.
- Chart analysis `composite` gains `profile_version` (string) for every profile and `profile_sha256` (string) for a
  resource profile. All other composite fields are unchanged.
- `midigenesis suggest` (single, --batch and --score-batch; the MCP tool chart.suggest runs the same command) refuses
  a banded profile with the message "Banded profiles unsupported" (stderr `suggest: ...`, exit 5, the command's
  existing refusal form).
