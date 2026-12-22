# Quickstart: host-supplied optional arm (MG-1341)

Agent part (in-process fixture backends and planted files only; no live model, no network):

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target host_backend_check mg_evidence midigenesis_studio_core
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.cap_0055\."
```

Expected:

- ac01 `host_backend_check: OK ac01`: test host with `fixture-a`; after `studio consent record --scope host:fixture-a`,
  `provider send --provider host:fixture-a` succeeds, the manifest names `host`/`fixture-a`, live false, is_mock true and a
  wire receipt with 1 transport attempt; the fixture saw 1 request; without consent exit 8 and 0 requests; a fixture
  declaring live is refused `label_mismatch`; a failing fixture call is not retried; same arm twice gives identical
  route/label fields.
- ac02 `host_backend_check: OK ac02`: the plain host (no client) and an unknown name give
  `studio.provider.host_unavailable`; consent record for an unsupplied name is refused; `studio song`'s one-argument
  route gives the same code; the default offline send is byte-identical across two runs.
- ac03 `arm check: OK`: planted arm_cell files: default pass + optional not_run gives exit 0 and default verdict pass;
  optional cell marked pass while unavailable → `not_run_required`; fixture route labelled live →
  `mock_relabelled_live`; optional cells changing the default verdict → `default_changed`; mixed routes in one arm →
  `arm_route_changed`; a line without arm fields counts as the default arm.

Operator part (never an agent): a later live host backend, consented and budgeted, run on a consented lane.
