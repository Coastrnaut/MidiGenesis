# Tasks: Optional experiment arm on a host-supplied backend (MG-1341)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/host-backend.md, contracts/arm-check.md, quickstart.md

**Test regex (targeted run)**: `^(backlog\.cap_0055\.ac0[1-3]_[a-z_]+|cli\.r6_studio_provider(_state_census)?|governance\.(interface_index|r6_test_honesty|cmake_script_policy))$`
(src/cli/studio changes: also run the studio CLI suite named by the slot brief.)

**Researcher/operator boundary**: no task adds a network client, supplies a live backend or calls a model; the only
backends are in-process fixtures of the test host program.

## Phase 1: Setup

- [ ] T001 Write RESUME.md (stage, open tasks) in specs/1341-mg-1341-privacy-provider-experiment-runner-mg-evidence-researcher-cr/RESUME.md

## Phase 2: Foundational

- [ ] T002 Add `struct HostBackend { std::string name; std::unique_ptr<ai::ModelProvider> provider; bool live = false; std::optional<double> worstUsd; }` and the trailing `std::function<Result<HostBackend>(const std::string& name)> providerClient;` (empty in every product host, so existing initialisers stay valid) to `studio::Host` in src/cli/studio/studio_core.h, with a contract comment (host owns transport and credentials; never retried by the library)
- [ ] T003 Declare `Result<ResolvedProvider> resolveProvider(const std::string& spec, const Host* host);` and add `backend`, `live`, `worstUsd` members to `ResolvedProvider` in src/cli/studio/studio_provider.h; document `studio.provider.host_unavailable` (7), `studio.provider.label_mismatch` (7), `studio.provider.price_unknown` (9)

## Phase 3: User Story 1 - optional arm on a host-supplied backend through the normal command (P1)

**Independent test**: `backlog.cap_0055.ac01_host_fixture_through_studio_command`

- [ ] T004 [US1] In src/cli/studio/studio_provider.cpp: resolve `host:<name>` (name "1..64 of [A-Za-z0-9._-]", else `studio.usage.provider`) through `host->providerClient`; providerClass `host`, name = backend; refuse label (declared live with `provider->isMock()` true) and missing worst-case cost before consent; the one-argument `resolveProvider(spec)` answers any `host:` spec with `studio.provider.host_unavailable`
- [ ] T005 [US1] In src/cli/studio/studio_provider.cpp `dispatchProvider`: consent scope `host:<name>` (exit 8 when missing), reservation of the declared worst case, one call, no retry/resend/switch; manifest fields `provider_class "host"`, `backend`, `live` (declared live and not mock), `is_mock` from the provider, `consent_scope "host:<name>"`, `wire_receipt {backend, request_hash, response_hash or null, transport_attempts 0|1}`; other routes' manifests unchanged byte for byte
- [ ] T006 [US1] In src/cli/studio/studio_provider.cpp: `classes()` gains a `host` row (available only when the host supplies a backend); `provider send`, `budget check` and the consent rows (`cmdConsentRecord`, around line 593) pass `inv.host`; `consent record --scope host:<name>` accepted only while the host supplies `<name>`, else `studio.provider.host_unavailable`
- [ ] T007 [US1] Create tests/core_standalone/host_backend_check.cpp (program `host_backend_check`, links mg_studio_cli and mg_core, host double as in tests/cli/studio/keys/keys_cli_check.cpp) case `ac01`: a test Host whose `providerClient` serves `fixture-a` (a counting ScriptedProvider, isMock true, live false, worstUsd 0) and runs `studio::run` with `consent record --scope host:fixture-a --i-agree` then `provider send --provider host:fixture-a`; assert manifest fields and wire receipt, 1 fixture request; without consent exit 8 and 0 requests (planted bypass: also assert the `provider send` parameter schema has no consent-skipping parameter); a fixture failure exits 10 with no second request; the test host holds a planted fake credential string (generated in the test, never a real key) and asserts it appears in no manifest, receipt, stdout, stderr or error (FR-011); prints `host_backend_check: OK ac01`

## Phase 4: User Story 2 - no host client means typed unavailable and a not-run arm (P1)

**Independent test**: `backlog.cap_0055.ac02_no_host_client_typed_unavailable`, `backlog.cap_0055.ac03_optional_arm_route_label`

- [ ] T008 [US2] Case `ac02` in tests/core_standalone/host_backend_check.cpp: a Host with no `providerClient`, a Host that supplies only `fixture-a` asked for `fixture-b`, and a client that returns an error each give `studio.provider.host_unavailable` (exit 7) and 0 requests; consent record for an unsupplied name is refused and records nothing; a command using the one-argument resolver (`studio song` with `--provider host:fixture-a`) gives the same code; the default offline `provider send` run twice gives byte-identical output; prints `host_backend_check: OK ac02`
- [ ] T009 [US2] Create tools/evidence/arm_check.cpp with `armCheckCommand()` (`arm-check --cells FILE`, schema `mg.evidence.arm_check/1`): read `mg.evidence.arm_cell/1` lines (missing arm fields → arm `default`, arm_kind `default`, backend_available true); per-arm counts and state `ran`|`not_run`; refusals `malformed` (exit 7), `not_run_required`, `mock_relabelled_live` (label `live` with route other than `host_live`), `arm_route_changed`, `default_changed` (verdict `pass`|`fail`|`incomplete` over all cells vs default-arm cells only), exit 5 on any refusal; text and `--json` per contracts/arm-check.md

## Phase 5: User Story 3 - labels follow the route (P1)

**Independent test**: `backlog.cap_0055.ac01_host_fixture_through_studio_command` (label cases), `backlog.cap_0055.ac03_optional_arm_route_label`

- [ ] T010 [US3] Label cases in tests/core_standalone/host_backend_check.cpp `ac01`: a fixture declaring live is refused `studio.provider.label_mismatch` with 0 requests and no consent asked; a backend with no declared cost is refused `studio.provider.price_unknown`; the same arm selected twice gives identical provider_class, backend, live and is_mock
- [ ] T011 [US3] Create tests/evidence/arm_check/arm_check.cmake (first line `cmake_minimum_required(VERSION 3.25)`): planted arm_cell files for default pass + optional not_run (exit 0, default verdict pass), optional pass while unavailable (`not_run_required`), fixture route labelled live (`mock_relabelled_live`), optional cells that would change the default verdict when mixed in (`default_changed`), mixed routes in one arm (`arm_route_changed`), a line without arm fields (counted as default), an optional arm with no cells and one with all cells not_run (state `not_run`); prints `arm check: OK`

## Phase 6: Polish

- [ ] T012 Register: in tests/privacy_provider.cmake (append) `mg_test_program(mg_core_tests host_backend_check core_standalone/host_backend_check.cpp)`, link mg_studio_cli and mg_core, tests `backlog.cap_0055.ac01_host_fixture_through_studio_command` (case ac01) and `backlog.cap_0055.ac02_no_host_client_typed_unavailable` (case ac02), PASS_REGULAR_EXPRESSION "host_backend_check: OK", TIMEOUT 300; in tests/evidence/CMakeLists.txt (append) `backlog.cap_0055.ac03_optional_arm_route_label` (`-DEXE=$<TARGET_FILE:mg_evidence> -DWORK=${CMAKE_BINARY_DIR}/evidence/cap_0055 -P arm_check/arm_check.cmake`, LABELS evidence, PASS_REGULAR_EXPRESSION "arm check: OK"); `all.push_back(armCheckCommand()); // MG-1341` in tools/evidence/commands.cpp and arm_check.cpp in tools/evidence/CMakeLists.txt (append only); honesty entry for `host_backend_check` in tests/r6/end_user_paths/honesty-reasons.json; core-step-dropped rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv where the core filter drops them
- [ ] T013 Document `--provider host:<name>` and the three new codes in docs/cli/README.md (provider section); regenerate tests/resources/generated/reference/interfaces/interface-index.json (new codes, `mg.evidence.arm_cell/1`, `mg.evidence.arm_check/1`) and run it with `-DMODE=check` (0 defects)
- [ ] T014 Confirm the MG-662 link check (src/CMakeLists.txt:231-244) still passes unchanged and `governance.qt_free_core` holds; build only `host_backend_check mg_evidence midigenesis_studio_core midigenesis_ws`, run the test regex above, fill plan Results in specs/1341-mg-1341-privacy-provider-experiment-runner-mg-evidence-researcher-cr/plan.md, delete RESUME.md

## Dependencies

T002 → T003 → T004 → T005 → T006 → T007/T010 (one file, sequential) → T008. T009 → T011 are independent of T002..T008
[can run in parallel]. T012..T014 last.

## Strategy

MVP is US1 + US2's typed unavailable (the studio seam). The arm check (T009, T011) completes acceptance part 1's
"cannot change the default pass". Splits (new ids, not planned): a live host backend in midigenesis_ws; experiment
scripts writing arm_cell lines.
