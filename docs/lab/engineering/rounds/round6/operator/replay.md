# Agent-free operator replay (MG-740, R6-185)

An operator session (`mg.r6.operator.transcript/1`, MG-737) is evidence only if the recorded command list alone, with
no agent, reproduces every non-volatile result. `op replay` checks exactly that.

```
python -I scripts/experiments/studio.py op replay --session S [--sessions D] [--root R] [--bin DIR] [--fresh DIR] [--cross-build]
python -I scripts/experiments/studio.py replay <sessions>/<S>/transcript.jsonl [--fresh DIR] [--bin DIR] [--root R] [--cross-build]
```

## What a replay does

1. **Chain.** The transcript is verified as `op verify --chain` does. A broken chain or a version 0 (unchained)
   transcript is refused before anything runs: exit 7, `op.replay.unverified`, naming the verify outcome, record and
   reason.
2. **Fresh folder.** `--fresh DIR` must be new or empty (else exit 7, `op.replay.fresh_not_empty`); without it the
   replay uses `<session>/replay-scratch`, recreated each time; files with a key-shaped value are deleted from it at the end (MG-5348).
3. **Build.** The `version` child runs for each recorded program; `source_commit`, `preset`, `compiler` and
   `build_type` are compared with the header. A difference is refused (exit 7, `op.replay.build_mismatch`) unless
   `--cross-build` is given; a cross-build report says so and is never identity evidence. `binary_sha256_info` is never
   compared (MSVC binaries embed paths).
4. **Inputs.** Files the operator placed in the session scratch are kept when the next recorded child starts
   (`inputs.jsonl` and `blobs/`, local sidecars outside the chain). The replay copies each one into the fresh folder
   just before the child it preceded and lists it with its sha256. Sessions recorded before MG-740 have no list: every
   scratch file that no child wrote is copied before the first step.
5. **Steps.** Every recorded child except `version` children and earlier replay children runs once, in order, from its
   anchored argv with `{scratch}` set to the fresh folder, through the same template table; nothing is retried. An argv
   that does not start with its template's fixed part is refused (`op.replay.template`). A step naming `--provider`
   other than `offline`, `mock:...` or `replay:...` is refused before it runs (`op.replay.provider_refused`): a replay
   never becomes a new provider call.
6. **Comparison.** Per step, in this order, the first difference is the step's `field`: `exit`, `stdout_sha256`,
   `envelope_revision`, `envelope_content_hash`, `files` (missing, extra or other content per path),
   `runner_result_sha256`. A stdout, output file or runner result whose raw sha256 differs is compared again on
   content when both sides are JSON: the keys of the frozen volatile list are removed at any depth and absolute paths
   are replaced by their anchors; equal content keeps the step `identical` and names the field in `volatile_only`.
   Workspace store files (`presence_only_files`) are compared on presence only.
7. **Studio scripts.** A `studio run ... --transcript T` step is also checked line by line: `studio replay` runs on the
   recorded T (its kept bytes) with the step's `--input`/`--project`, `--seed` and `--clock`; anything but exit 0 and
   outcome `identical` is a mismatch on `script_replay`.
8. **Rejections.** Each `rejected` record is re-validated in-process from its kept argv (`rejected.jsonl`) with the
   same checks the verb makes before starting anything, and compared on the diagnostic code. Secret-like requests keep
   no argv (`withheld`, reason `secret_like`), as do requests recorded before MG-740 (`no_argv`) and refusals that
   depend on the session's state rather than the request (`session_state`). Withheld rows are counted, never a
   mismatch and never identity evidence for that request.
9. **Report and chain.** The report `mg.r6.operator.replay/1` is written to `<fresh>/replay-report.json` and returned
   as the result. The replay appends its own children and a `verdict` record (`replayed` or `replay_mismatch`, step =
   the first mismatching record) to the chain; recorded records are never changed.

## Report

| field | meaning |
|---|---|
| `session`, `chain_head` | the replayed session and its verified head |
| `build` | `recorded`, `replaying`, `differs` per program, `cross_build` |
| `volatile_version` | version of scripts/experiments/studio_volatile.json used |
| `fresh` | the fresh folder (anchored) |
| `inputs` | `[{path, sha256}]` operator-placed inputs copied in |
| `steps` | `[{seq, template, command, verdict identical/mismatch/refused, field, code, recorded, replayed, volatile_only, script_replay}]` |
| `rejections` | `[{seq, code, replayed_code, verdict identical/mismatch/withheld, reason}]` |
| `outcome`, `first_mismatch` | `replayed` when every step and re-validated rejection is identical, else `replay_mismatch` |
| `counts` | steps, identical, rejections, withheld |
| `identity_evidence` | true only for `replayed` on the same build: the only result that counts as operator evidence |

A mismatch is a verdict (exit 0), not an error. Exit codes: 0 replay ran; 3 no session or transcript; 7 the three
refusals above.

## Volatile list

`scripts/experiments/studio_volatile.json` (`mg.r6.volatile/1`, version 1, frozen): `record_fields` (never compared),
`json_keys` (start/end times, durations, host, process id, executable hashes), `presence_only_files` (the studio
workspace store, which keeps wall-clock bookkeeping stamps that `--clock` does not pin; the musical state is compared
through the envelope revision and content hash) and `path_anchors`. Anything else that differs is a mismatch. A change
is a new version and a new MG id; the evidence bundle reuses the file.

## Tests

`ctest --preset windows-msvc-release -R "^(governance\.r6_operator_replay_identity|governance\.r6_operator_replay_detects|cli\.r6_operator_replay)$"`

- `governance.r6_operator_replay_identity`: identity replay (fresh, default folder, alias), broken chain, other build
  with and without `--cross-build`, non-empty `--fresh`.
- `governance.r6_operator_replay_detects`: a step without `--clock`, an input edited after recording, a rejected
  request valid today, and the volatile comparison.
- `cli.r6_operator_replay`: a driver session with consent, a mock-provider `song create` and a `studio run` script
  step replayed through the alias form; a constructed `--provider claude` step is refused by the census and never run.

Offline, 0 USD; no live Claude Code session, provider key or app budget is needed.
