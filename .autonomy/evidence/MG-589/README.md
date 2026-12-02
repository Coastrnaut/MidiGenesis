# MG-589 Local model auto-detect: evidence

- `red-phase.log`: 23 slots run one process each against stubs; 23 failed (one crash on a null offer), before the
  implementation.
- `green-test_local_detect.log`: 25/25 (23 test slots plus init/cleanup) after the implementation.
- `green-ctest-release.log`: targeted Release run, 84/84 (`test_local_detect`, `test_local_compatible`,
  `test_provider_factory`, `test_credentials`, `test_consent_gate` and every `governance.*` / `docs.*` test).
- `research-check.log`: `scripts/research_check.py` OK with S1040/S1041 (the checker now accepts four-digit source
  ids and MG-582..MG-610).

Every server in the tests is a scripted loopback mock on a random port; no test contacts port 1234 and no real LM
Studio was contacted by this work (the host's LM Studio is busy with overnight runs). The owner fixture (qwen/qwen3.8-27b
loaded with 66048 tokens) is a synthetic response shaped after LM Studio's documented lists (S1040, S1041) and the
owner-reported `loaded_context_length`; it is not a real model result.

Build: full Release build (`cmake --build --preset windows-msvc-release -j 6`) clean under /W4 /WX. MG-589 changes no
mg_core file; the Qt-free core Release build runs with MG-590 (same branch).

Divergence: the Spec Kit binder has no Round 4 ledger records, so `specs/589-mg-589-local-model-auto-detect/` was created
with `create_new_feature.py --number 589` inside the speckit-specify workflow. The start screen (MG-586) and the shared
parameter derivation (MG-588) are parallel features: this feature provides the `AiAcceptanceGate` and
`LocalParameterDeriver` seams and an interim derivation; the AI settings page (MG-591) is its first consumer.
