# Quickstart: MG-3660

Build `test_simple_mode` (slot, build token) and run `ctest --preset agent-ninja-release -R "^test_simple_mode$"`
(offscreen). The rows cover the contract table in [contracts/textbox-contract.md](contracts/textbox-contract.md); every
row uses stub transports or the scripted mock and makes no outbound connection.
