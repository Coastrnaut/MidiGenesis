# Implementation Plan: E15 canary egress test

**Branch**: `feat/mg-776-786-evidence-pipeline` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

## Summary

The R6-002 runner gains an out-of-process endpoint poller: `ctx.studio(..., poll=True)` starts the studio CLI process
and samples the TCP and UDP endpoint tables for its process id every 100 ms until it ends, recording every endpoint
(loopback included) and the sample count in its attempts.jsonl record. A stdlib analysis
`scripts/experiments/e15/analysis.py` plants a unique canary per unit and runs three arms through `midigenesis_ws
studio`: (A) every catalogued command on canary copies of the 24 R6-004 songs, (B) the full offline flow (`studio song
create`, R6-064) on the 24 canary briefs, (C) the same flow with `--provider mock:<schedule>` (R6-032), comparing the
payload categories the mock records with the declared ones. On this build arms B and C have no command, so the dry run
measures arm A and ends `not_estimable` with 48 coverage rows for B and C. The research test `research.r6_e15` checks
the poller on a planted loopback process, the classification on planted observations and the dry run of the real
entry on a planted root.

## Technical Context

**Language/Version**: Python 3 (`python -I`, standard library only; ctypes for the IP Helper tables)
**Primary Dependencies**: scripts/experiments/run_experiment.py (R6-002), `midigenesis_ws studio` and its catalog
(R6-061, R6-062), the R6-004 fixture set (tests/fixtures/r6/main), the R6-032 mock schedule format
**Storage**: docs/lab/engineering/rounds/round6/results/E-15/ (registered) or out/r6-dry/E-15 (dry); canary copies in
the run's output folder
**Testing**: CTest `research.r6_e15` (tests/r6/e15/test_e15.py, registered in tests/r6/experiments.cmake)
**Target Platform**: native Windows x64 (the endpoint tables are a Windows API)
**Project Type**: experiment (kind experiment, cost offline)
**Performance Goals**: the test under 300 s; one sample under 20 ms so the 100 ms interval holds
**Constraints**: no administrator rights; zero outbound connections by the experiment; 0 USD; census (no interval, no
p); no src/ change
**Scale/Scope**: 24 songs x 6 commands (arm A), 24 briefs (arms B and C)

## Constitution Check

- I toolchain: stdlib Python in the experiment pipeline only (owner rule); no C++ or CMake beyond test
  registration. PASS
- II offline, deterministic: canaries derive from the manifest seed; sorted output. PASS
- III integrations: no real provider; the mock arm is a pipeline check labelled mock; the poller only reads the
  endpoint tables (no capture, no admin). PASS
- IV MIDI correctness: not touched (canary copies only add a comment line and a title suffix). PASS
- V test-first: the test is written before the poller and the analysis. PASS
- VI honest quality: the poller self-test precedes any zero; unsampled processes and the interval limit are stated;
  absent commands give `not_estimable`. PASS
- VII provenance/privacy: canary counts and locations only, never brief or song text. PASS

## Registered analysis (from E15, unchanged)

Descriptive census of a frozen set checked against an invariant frozen in the entry: 24 briefs x full offline flow;
no inferential test, no interval; any single violation fails the check. Primary: count of endpoints of any kind (TCP
or UDP, loopback included) owned by a studio CLI process, observed by out-of-process polling, plus canary occurrences
outside the process in offline and mock runs. Secondaries: in-process network counter census, payload category census
on mock runs, transcript content census. Support predicate: endpoints_owned == 0 and canary_egress == 0. Falsifier: any
endpoint owned by a studio CLI process or any canary egress in an offline or mock run. Exclusions: crash with exit code
and timeout only, counted and listed in attempts.jsonl. Polling can miss connections shorter than the interval.

## Design

- Poller (runner): a thread samples `GetExtendedTcpTable` (TCP_TABLE_OWNER_PID_ALL) and `GetExtendedUdpTable`
  (UDP_TABLE_OWNER_PID), IPv4 and IPv6, every 100 ms from process start to exit and keeps the rows owned by the
  process id. These are the tables `Get-NetTCPConnection`/`Get-NetUDPEndpoint -OwningProcess` read; the cmdlets take
  about 450-700 ms per call on the development machine and cannot hold the frozen 100 ms interval (research.md). The
  method and the achieved interval are in every polled attempt record and the result, and each registered run writes
  this method note to deviations.md. The self-test confirms with `Get-NetTCPConnection`/`Get-NetUDPEndpoint
  -OwningProcess` once that the cmdlets see the same planted endpoints.
- Attempt record (poll=True only): `endpoints` [{proto, local, remote, state}], `poll` {method, interval_ms, samples,
  achieved_interval_ms}. Records without poll are unchanged.
- Canary: `MGCANARY` + the first 16 hex digits of sha256(`<seed>:<unit>`); in a song copy as a `// note: <canary>`
  line and a title suffix; in a brief as a sentence and a `notes` field.
- Arm A: each catalog command's first example on each canary song (placeholders `{song}` and `{outdir}`); arm B: the
  catalog command `song create` with `--brief <canary brief json>` and its example options minus `--provider`; arm C:
  the provider-capable command with `--provider mock:<empty schedule>`; payload categories read from envelope keys
  `payload_categories` and `declared_categories` (adapter, verified on the frozen build).
- Unit result: endpoints (count), canary_egress (owned endpoint during the unit, or a canary in an undeclared mock
  category), canary_outputs (canary occurrences in the envelope and the unit's output files: transcript content
  census), samples, status (`observed`, `unsampled`, `excluded:<reason>`, `no_song_flow_command`,
  `no_provider_command`, `unobservable:<key>`).
- Outcome: `contrary` on any endpoint or egress (even when other units are unobserved: the falsifier is met);
  otherwise `not_estimable` when a unit of arm B or C is not observed or the poller is unavailable; otherwise
  `support`. Unsampled processes are counted and stated; they do not change the outcome (entry limit).

## Files

scripts/experiments/run_experiment.py (poller, `poll=True`), scripts/experiments/e15/analysis.py,
tests/r6/e15/test_e15.py (uses tests/r6/runner/entry_plant.py), tests/r6/experiments.cmake, scripts/experiments/README.md.

## Known issues

- The flow (MG-696) and provider (MG-685) commands are not on this build; the adapter is checked against them in the
  frozen-build run after MG-769; a differing name is a deviation, never silently mapped.
- Polling can miss connections shorter than the interval and processes that end before the first sample.
- Bound-only TCP sockets (bound, never listening or connecting) are not in the owner-pid table; any connection attempt
  is (research.md).
