# Quickstart: MG-2205

Build `midigenesis` and `mg_core_tests`; run
`ctest --preset agent-ninja-release -R "^(backlog\.cap_0564\.ac01_role_to_instrument_routing_dictionary|core\.routing_dictionary|cli\.export.*)$"`.

Fail checks (planted, reverted):
1. applyRouting does nothing: the edited-role check fails.
2. The file is not written: the "wrote" step fails.

Results (2026-12-21, slot-3): fail check 1 caught (the edited-role step found 0 tracks on channel 16 and the clash
refusal was not raised); fail check 2 caught (the driver stopped: no routing file was written); both reverted, the
driver passes ("routing_dictionary: OK (6 routes, role bass: 1 tracks routed)").
