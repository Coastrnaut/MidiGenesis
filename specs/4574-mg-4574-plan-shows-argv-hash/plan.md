# Implementation Plan: The factory plan shows the argv hash of every planned call (MG-4574)

**Branch**: `spec/t1-parts` (part F) | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

## Summary

`factory plan` builds each Claude Code cell's command line with the same builder the send uses (`buildCliArgs`, mg_core) and pins its hash in `run.json` and the
plan hash; the plan output shows it. At send time the route's last check before the start (`beforeStart`, which already receives the built arguments) compares the
hash and refuses a difference with `factory.argv_mismatch`.

## Technical Context

**Language/Version**: C++20. The builder and the hash in `mg_core` (src/ai/provider/claude_cli_args.cpp, src/ai/factory); the comparison in the Qt route
(src/qt/factory_cli_route.cpp).
**Primary Dependencies**: none new.
**Storage**: `run.json` cells gain `argv_sha256` (and cell 1's `argv`); the record keeps today's `argv_sha256` from the cell record.
**Testing**: `cli.factory_plan_argv` (new), `cli.factory_argv_mismatch` (new), both mg_qt_tests over `midigenesis_ws` with the fake Claude program (as
`cli.factory_cli_route`); `core.factory_run` extended; `docs.factory_plan_argv_text` (new, CI docs).
**Constraints**: the plan starts no program (MG-3656 FR-012): support for the arm's flags is assumed as the arm names them; never the real `claude`.

## Constitution Check

- Qt-free core: the hash function moves into mg_core (`cliArgvSha256`), the Qt provider calls it; bytes unchanged. PASS.
- Consent (decision 201): the plan hash covers the command lines, so a consent is to the exact bytes. PASS.
- No resend, no silent switch: a mismatch pauses; nothing is sent by itself. PASS.
- Texts sent to an AI unchanged. PASS.

## Code places (from the spec's gap)

`factory plan` prints the request hash at src/cli/factory_batch_cli.cpp:613-614; the plan pins `brief_sha256`/`request_sha256` at src/ai/factory/factory_run.cpp:394.
The command line is built by `buildCliArgs` (src/ai/provider/claude_cli_args.cpp:120), called from src/qt/claude_cli.cpp:147; its hash is recorded at
src/qt/claude_cli_provider.cpp:17-23 and :168. The last check is `makeFactoryTransmitCheck` (src/qt/factory_cli_route.cpp:132-139). The label's `flags` reads
`flags_sha256` (factory_run.cpp:1779), which `CliRoute::identity` (factory_cli_route.cpp:122-127) never fills. A model alias is passed unchanged as the model
argument (factory_cli_route.cpp:58, `allowModelAlias`); its resolution is MG-3909's boundary check (factory_run.cpp:997-1000), out of scope.
Planted input for `cli.factory_argv_mismatch`: a test-only change in the fake program's route (only with `--fake-claude`, never in the product route)
adds one argument after consent. A help without `--effort` cannot be used: it is refused earlier with `factory.cli_effort_unavailable`
(src/qt/factory_cli_route.cpp:158-161), and a flag missing after an update gives `cli.flags_missing` (docs/cli/README.md:747-752).
The mismatch pause and the old-plan refusal exit 4, as `consent.stale` and `factory.plan_changed` (docs/cli/README.md:1018).

## Design

1. `cliArgvSha256(args)` in src/ai/provider/claude_cli_args.cpp: SHA-256 over the arguments joined by NUL, the same bytes as `argvSha256`
   (src/qt/claude_cli_provider.cpp:17-23), which then calls it.
2. Plan (factory_run.cpp, beside the pin rows :394): for a `cli` arm build `CliInvocation{model, systemPrompt of the cell, effort, allowModelAlias=true,
   support = the arm's flags as named, helpNotAsked}`; store `argv_sha256` per cell, `argv` for cell 1; the plan hash includes them. Mock arms store `-`.
3. Plan output (src/cli/factory_batch_cli.cpp:613-614): `cell N request_sha256 <h> argv_sha256 <a>  <title>`; then cell 1's command line between lines.
4. Send: the factory passes the planned hash with the request to the route (a field beside the system text in the request the route already receives); in
   `CliSender::send` the `beforeStart` callback (factory_cli_route.cpp:50-54, receives `args`) compares `cliArgvSha256(args)` with it and returns
   `factory.argv_mismatch`; the runner maps it to a pause with the message of the contract.
5. Runner: a cli run.json without `argv_sha256` is refused with `factory.plan_without_argv` before `resolve` (:839).
6. Label: `label["flags"]` (:1779) = cell 1's planned argv hash.

## Same place, other ids

MG-4573, MG-4562, MG-4462 (part F, same gate and route), MG-3719 (transmit check, kept), MG-3909, MG-3915, MG-4116, MG-1206 (command-line contract, unchanged).

## Project Structure

```text
src/ai/provider/claude_cli_args.cpp        cliArgvSha256
include/midigenesis/ai/claude_cli.h        declaration
src/qt/claude_cli_provider.cpp             uses it
src/ai/factory/factory_run.cpp             plan rows, refusal of old plans, label
src/cli/factory_batch_cli.cpp              plan output
src/qt/factory_cli_route.cpp               beforeStart comparison
tests/cli/factory/test_factory_plan_argv.cpp, test_factory_argv_mismatch.cpp (new)
```

## Complexity Tracking

None.
