# Quickstart: percussion part

Build Release through the build token, then run
`ctest --preset agent-ninja-release -R "core\.musicxml_percussion|export\.musicxml_xsd|core\.r6_export_drop_report"`.
Expect `musicxml_percussion_check: OK` (2 parts; 4 unpitched notes, 2 linked to kick F4 and 2 to snare C5; no
`percussion_track`) and `musicxml_xsd: OK` naming at least one unpitched note validated.
