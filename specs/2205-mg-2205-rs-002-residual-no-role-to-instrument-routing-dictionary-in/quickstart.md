# Quickstart: MG-2205

Build `midigenesis` and `mg_core_tests`; run
`ctest --preset agent-ninja-release -R "^(backlog\.cap_0564\.ac01_role_to_instrument_routing_dictionary|core\.routing_dictionary|cli\.export.*)$"`.

Fail checks (planted, reverted):
1. applyRouting does nothing: the edited-role check fails.
2. The file is not written: the "wrote" step fails.
