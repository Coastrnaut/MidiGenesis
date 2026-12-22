# Quickstart: MG-2991

1. Build `mg_core_tests midigenesis mg_musicxml_xsd` through the build token.
2. `ctest --preset agent-ninja-release -R "^(backlog\.cap_export_roundtrip_report\.|export\.musicxml_xsd$|backlog\.r8_046\.)"`.
3. Expected: `mg2991_roundtrip_report_check ac1: OK` (planted song kept; offsets removed -> onsets fails; dynamics removed ->
   loudness_order fails; legato read back exactly).
