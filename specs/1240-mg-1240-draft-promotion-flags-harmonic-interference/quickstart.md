# Quickstart: MG-1240

Build through the build token (see CLAUDE.md slot rules), then
`ctest --preset agent-ninja-release -R "core\.promotion_harmonic_interference" --timeout 900` (test pool).
Expected `promotion_interference_check: OK`: ac1 one finding (Bass, bars 3-4, C/F -> Am/Dm), planted failure 0
findings with the check skipped, ac2 three no-finding cases.
