# Quickstart: MG-912

1. `ctest --preset agent-ninja-release -R "^(evidence\.r7_results|evidence\.r7_cards)$" --timeout 900` from the slot
   root: both pass; logs under build/windows-msvc-ninja/Release/evidence/r7_results and r7_cards.
2. Manual (copy of the repository files into a temporary root):
   `mg_evidence results write --root R --json` then `results check --root R` gives `ok`;
   `mg_evidence cards fold --studio <build>/midigenesis_ws.exe --root R` then `cards check ...` gives `ok`.
