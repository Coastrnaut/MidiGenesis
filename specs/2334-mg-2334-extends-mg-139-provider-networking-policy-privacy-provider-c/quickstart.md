# Quickstart: MG-2334

Prerequisite: an agent Release build of `test_mg2334_local_network_consent` and the existing consent and networking Qt
tests (offscreen; registration sets the environment).

1. `ctest --preset agent-ninja-release -R "^backlog\.r8_061\.ac01$"` → the local-network consent request carries the
   "another computer" and "unencrypted" lines, the this-computer data categories, version 3 and the unchecked-log note;
   requests without a grant stop at `consent.required` under both loopback policies; a version-1 grant is asked again;
   loopback requests are unchanged.
2. `ctest --preset agent-ninja-release -R "^backlog\.r8_061\.ac02$"` → mismatched pairs stop at
   `net.unchecked_destination`, equal pairs reach `provider.live_refused` (MG_NO_LIVE_CALLS=1, no socket), the factory
   refuses a mismatched consent gate, and the planted revert case shows the checks are needed.
3. Regression: `ctest -R "^(test_consent|test_consent_gate|test_fault_consent_race|test_netpolicy|test_provider_local|test_llm_client|core\.consent_policy_table)$"`.
4. Governance: `ctest -R "^governance\.(interface_index|r6_test_honesty)$"`.

No step connects to a private address or a provider.
