# Quickstart: MG-3842

Build `mg_evidence mg_oracle_lock mg_core_tests` through the build token, then run through the test token:
`ctest --preset agent-ninja-release -R "^(evidence\.r8_kit_scoped_.*|evolution\.scoped_request|evidence\.r8_kit_.*|governance\.(interface_index|r6_test_honesty))$"`.
Expected: every test passes; each scoped driver prints its spy counts with `sent=0`.

## Evidence

Run 2026-12-21, slot 6, Release Ninja build, test token: the seven `evidence.r8_kit_scoped_*` tests passed
(dryrun, pair, nolock, refusal, repair, records, safety), with `evolution.scoped_request`, the nine
`evidence.r8_kit_ops_*` tests (parity with the three new operation versions approved), `governance.interface_index`
(0 defects) and `governance.gate_core_step_dropped_list`. Spy `real_sends` 0 in every run.

Planted out-of-scope operations caught before send (provider_calls 0): a one-byte change of the stored S request
(`request_differs`, S and S-nolock), an instruction added to the stored W request with its recorded hash updated
(`request_differs`: not what the builder makes from the brief), a wrong T_S pin (`template_mismatch`, S and S-nolock,
W still ok), model, effort and size refusals (`model_mismatch`, `effort_mismatch`, `request_too_large`); a lock-changing
reply under S is refused `ws.service.locked` verbatim after one repair. A planted secret and private path in the brief
text are absent from the records, the result and the store record.

Slice layout for P06: tools/evidence/kit/ops/scoped/{scoped.h,store.cpp,apply.cpp} (b1 store and pairing, b2 copy
L0, s apply with refusal_code, c2 records and refusals), the prepare pass in tools/evidence/kit/run/run.cpp, the
operations scoped_s/1, scoped_s_nolock/1, scoped_w/1 in tools/evidence/kit/ops/registry.cpp. Registered template
digests (builder golden version v7): T_S c08913bad4cdc43a2e0f4592cd00cbaed49d762b73c4941ad6f2db278b060c6c, T_W 78960a63e37f086a64b3b70b4e70d691c5ecf1be11134b662c4f84d6cdc47b0a.
