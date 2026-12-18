# Contract: banded weight profiles and profile versions

- `weightProfileFor("industrial-v2")` returns the embedded resource `analysis.profile.industrial-v2`; a build without it
  answers `score.unknown_profile`.
- Chart analysis `composite` gains `profile_version` (string) for every profile and `profile_sha256` (string) for a
  resource profile. All other composite fields are unchanged.
- `studio chart suggest` (and the MCP tool sharing it) refuses a banded profile: error code `chart.suggest.banded`,
  message "Banded profiles unsupported".
