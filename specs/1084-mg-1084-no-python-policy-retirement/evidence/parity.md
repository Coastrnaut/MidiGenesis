# Parity evidence (Codex steering rule, relayed by the lead 2026-12-12)

This change adds the python-policy check and its self-test; it removes or replaces no wrapper or Python script and no
build coupling. The coupling removals (T007-T009: find_package(Python3), Python3_EXECUTABLE uses,
PYTHONDONTWRITEBYTECODE, CI setup-python) wait for the tree test, and each of them must first record here, per removed
line: (1) output: the affected tests' stdout and written files byte-identical before and after; (2) exit codes
identical; (3) failure fixtures: each planted failure gives the same refusal text and exit before and after. T010's
retirement rows point to that record.
