# Quickstart: dynamics

Build Release through the build token, then run
`ctest --preset agent-ninja-release -R "core\.musicxml_dynamics|export\.musicxml_xsd|core\.r6_export_drop_report|cli\.r6_export_report"`.
Expect `musicxml_dynamics_check: OK`: ramp gives marks pp, p, mp, mf, f, ff at bars 1-6; flat part gives one mark;
mixed-velocity onset takes the loudest note's level.
