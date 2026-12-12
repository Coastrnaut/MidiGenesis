# Research: FS-A fullsong safe spend path

## R1 Mock window answers

- **Decision**: answer a window request with the native engine's patch for that window (`orch::windowPatch(reference, w)`)
  as an `mg.role.result/1` document; the window is found by the `task` key of the request's first user turn.
- **Rationale**: always valid by construction (the offline route ingests the same patch), needs no parsing of the system
  text (which a privacy layer may rewrite), and is deterministic.
- **Alternatives**: parse track and tick range from the system text (fragile); a one-note answer (valid, but the song
  differs from the offline song for no reason).

## R2 Uncertain request

- **Decision**: `window_uncertain` returns `FailureKind::Timeout` (code `transport.timeout`, HTTP 0) to the run's second
  adapter request. `failedBeforeSending` is false for a timeout, so the checkpoint keeps the dispatch line without an
  answer, the wire guard halts, and a rerun records `uncertain_not_resent`.
- **Alternatives**: the kill hook (`killSelf`) ends the test process, so it cannot run inside an in-process Qt test.

## R3 W from the real first request

- **Decision**: build the request in the dry run with the same pieces the run uses (system `windowSystemText(reference, w)`
  + suffix, user `windowRequestText(w)`, max tokens, and in T the tool definitions: `critiqueClientTools` on the skeleton,
  plus the rich window tools when `--rich-tools yes`, or the GEN arm set on the GEN route) and price it with
  `estimateInputTokensUpperBound(req) + 400`, the wire guard's own margin.
- **Kept rule**: requests per cell = (repairs + 1) x (critique + 1) x (1 or the iteration bound), as MG-1078's dry run
  already does; the critique factor is conservative (b9 notes the critique stage is offline) and is kept so W never
  shrinks relative to the MG-1078 record.
- **Rationale**: b9 C1 risk: W must come from the same request builder or it can understate.

## R4 Song cap accounting

- **Decision**: micro-USD, this process only: `chargedMicrosThisRun + inflightMicros + worstMicros > songCapMicros`
  refuses `real.song_cap` (halt reason `song_cap`). Checked after the share cap and before the profile, ring, allowance
  checks and the reservation, so a refused request reserves nothing.
- **Rationale**: MG-1079 owns the share reservation; the song cap is one more run-scoped ceiling (b9 C3 "build on its
  reserve rather than a second mechanism").

## R5 Credit gate

- **Decision**: a constant `kFullsongCreditGateMicros = 800'000'000`; on the key-ring route, after the ring's combined
  check, `combinedSpent + combinedReserved > gate` refuses `budget.credit_gate` (the key-ring layer has already reserved
  this request). Set only by fullsong (`WireState::creditGate`), so other commands are unchanged. The dry run adds a
  `credit_gate` caps row (`gate_usd`, `used_usd`, `room_usd`) and a refusal reason when used + W > gate.
- **Source**: deviations items 43/48 ("inside the 800 USD on keys 2-5 under the credit gate", "no window above 800").

## R6 Strict options and recorded command lines

- **Decision**: ranges repairs 0..4, critique 0..3, workers 1..16, max tokens 1..128000, timeout 1..3600; the recorded
  MG-375 / X38 lines used repairs 2, critique 1, workers 1, max tokens 3000/8192, timeout 300/900, windows all /
  first-window-per-track / keys: — all inside.
- **Key file**: removed from the fullsong option row; the parser's existing `real.unknown_option` refusal (exit 2)
  applies before the file is touched. A Claude mock non-dry run needs `--key-ring-ledger` (exit 2), because the legacy
  mock spend-file route would need a key file.

## R7 Defaults identity

- **Decision**: a golden file `tests/fixtures/mg1127/defaults-identity.json` with, per variant (`plan_only`,
  `tool_use`), the sha256 over the recorded request strings (`mgrv::testing::recordedRequests`, joined with `\n`) and the
  final song hash from `result.json` of a mock local run (`--mock yes`, script `ok`, `--windows first-window-per-track`,
  `--repairs 1`, `--critique 0`). It is captured on the branch head before any code change by running the test with
  `MG1127_WRITE_GOLDEN=1`, committed, then checked by every later run.
