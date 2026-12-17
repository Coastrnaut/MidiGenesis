# Quickstart: MG-3665

After MG-3656 is on proto/1217: build `mg_core_tests` and `mg_studio_tests`, then run
`ctest --preset agent-ninja-release -R "core.factory_ask|test_factory_ask"`. The rows follow
[contracts/ask-for-n-contract.md](contracts/ask-for-n-contract.md) with the fake claude only.
