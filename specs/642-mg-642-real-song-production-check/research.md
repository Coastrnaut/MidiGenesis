# Research: MG-642 Real song production check

## Harness vs new tool
- **Decision**: a `production` command in the existing real_validation harness (same translation unit).
- **Rationale**: reuses the wire guard, spend ledger lock, chain builder, consent store, key-file rule and mock adapter
  seam without exposing them; the lead already runs this tool for real runs (MG-494/375/286/607, pilot P1).
- **Alternatives**: a sibling tool (would duplicate or expose the guard), a studio feature (out of scope, no UI).

## Durability and resume
- **Decision**: the campaign's own write-ahead events in a SQLite song workspace in `--work`; no harness checkpoint
  replay. **Rationale**: MG-633 already guarantees no resend of dispatched requests and releases never-dispatched
  reservations. **Alternative**: the harness `ReplayProvider` checkpoint (a second, competing authority; rejected).

## Stop rule
- **Decision**: campaign session and Claude role budgets = 80% of the run allowance (allowance = min(--budget,
  hard cap - committed)); the wire guard still enforces the hard cap per request. **Source**:
  docs/lab/prompt-kit/test-protocol.md "Stop rule: when 80% of a cap is reserved, finish the current song offline and
  report; never auto-resend an uncertain request."

## Worst case
- **Decision**: the preflight builds every provider request from a synthetic context with each variable input at its
  bound and prices it with the wire-guard formula (upper input estimate + 400 tokens at the higher of input and
  cache-write rates, plus max output tokens at the output rate), times (1 + repair turns). Builders truncate inputs to
  the same bounds, so the preflight bounds every actual request.

## Stage contents
- S0 song spec: harness prompt after lab K3 (docs/lab/prompt-kit/03-s0-song-spec.md); check: JSON object with tempo,
  key and a non-empty form.
- S1 plan: product MG-625 plan prompt v2 with the S0 spec added to the brief; check `checkLlmPlanReply` with lint
  errors refusing (as the product planner).
- S2 alternative hook: Qwen returns the complete plan with only THEME statements changed; same check, optional.
- S5b: MG-625 critic diff request and check; applied by whole-statement replacement on the canonical plan, then the
  plan check again (optional).
- S7: MG-631 judge request/check/decide in both orders (two stages, so each order is its own durable request).
- AB: MG-625 album bible request; optional, after export.
- Seeds 1 and 2 per usable plan (P0: variants go to hook options; the second seed guarantees two candidates).

## Guards measured (production-strategy section 3)
hard gate (with reasons count), register collisions (<= 0.2), stepwise (0.6-0.75), interval entropy (>= 0.5),
chord-tone ratio (>= 0.9 alarm), theme recurrence, length vs target (+-10%). Guards, not quality judgements.
