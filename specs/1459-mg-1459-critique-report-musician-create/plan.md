# Implementation Plan: Critique report with the local Qwen critic (MG-1459, AC-2)

**Branch**: `feat/g-critique-2` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

`studio critique run` gains the local critic: `--provider local:qwen` (with optional `--endpoint`, `--model`,
`--timeout-s`) selects the role critic and gives the MG-216 critic, as its provider, a small in-process adapter that
forwards the critic's one commentary request to the host's existing loopback call (`Host::localModel`, MG-1196). The
order is the one `critique s5a` uses: endpoint parsed, consent grant looked up in the one consent store (current local
consent text), loopback host checked, host network code checked; only then the critique runs and its single request is
made. The adapter keeps the host's outcome (sent or not, code), so a connection that failed before sending becomes the new
refusal `studio.provider.unavailable` (exit 7); other host failures keep their codes (`studio.provider.not_loopback` 7,
`studio.provider.timeout`/`failed` 10). Nothing is recorded on any failure. The endpoint parser and loopback name check
move from `studio_critique_s5a.cpp` into a shared header so both commands use one rule. Every other `critique run` path
is unchanged.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_studio_cli (studio_critique.cpp, studio_critique_s5a.cpp,
studio_core.cpp exit table), ai::ModelProvider interface, ws::ConsentStoreFile, Host::localModel of `midigenesis_ws`
(unchanged) | **Testing**: new `cli.studio_critique.local_qwen` (Qt test program driving the released `midigenesis_ws`
against a planted loopback stand-in, tests/support mock_http_server.h, scratch consent store, plus a closed port) and an
in-process Qt-free mode of the same test program family (`core.studio_critique_local_qwen`, a stand-in host function, no
socket); existing `core.r6_studio_critique_run`, `cli.r6_studio_critique`, `core.studio_critique_s5a`,
`cli.studio_critique_s5a_loopback` unchanged | **Constraints**: the studio library stays Qt-free and network-free (the
request is made only by the host); one request at most, no retry, no switch; 0 USD.

## Constitution Check

- II Local-first/offline: the default stays offline; local:qwen only on loopback, consent first, no silent fallback, no
  switch, announced refusal. PASS.
- III Optional integrations: the network code stays in the Qt host; mg_core and mg_studio_cli add no network or Qt. PASS.
- V Honest verification: tests use a planted stand-in whose reply is never a model result; no real model contacted. PASS.
- VII Privacy: the host's privacy filter stays on; records hold hashes, ids and the endpoint, never the request text. PASS.

## Project Structure

```text
src/cli/studio/studio_local_endpoint.h     # shared: parseLocalEndpoint, loopbackHostName (moved from s5a)
src/cli/studio/studio_critique_s5a.cpp     # uses the shared header (behaviour unchanged)
src/cli/studio/studio_critique.cpp         # local critic path, HostLocalCritic adapter, catalog params/examples
src/cli/studio/studio_core.cpp             # exit row studio.provider.unavailable -> 7
tests/cli/studio/critique/critique_local_check.cpp      # in-process (stand-in host function) and ws (loopback stand-in) modes
tests/cli/studio/critique/critique.cmake               # registrations
docs/cli/README.md (studio critique section)           # the new options and refusals
```

## Complexity Tracking

None.
