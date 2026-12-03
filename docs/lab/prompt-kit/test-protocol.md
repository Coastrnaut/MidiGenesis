# Test protocol for P1 and P2

No provider call runs until the owner sets a new cap (shared cap ~9.5 USD left). Every Claude call goes through
the product's consent, budget reservation and pause machinery or, in a lab harness, a hard pre-call cap check.

## Fixed inputs
- **Briefs (P2, 6):** reuse lab trial briefs so offline H/E baselines exist: lofi study beat; upbeat pop with a
  catchy chorus; synthwave night drive; 3/4 folk waltz; neo-soul ballad with 9ths and 11ths; deep house groove with
  a vocal-like hook. One line each, no artist names.
- **EP (P1, 4 tracks):** one album brief, frozen once the K1 bible is owner-approved; the K2 track list frozen too.
- **Seeds:** 1, 2, 3 for every compile. Provider sampling: temperature 0 where the API allows (Qwen in LM Studio:
  temperature 0, fixed seed 7), otherwise record the setting.
- **Versions:** git commit, MGL schema hash, kit file hashes, model ids (Claude: newest Opus as connected;
  Qwen: `qwen/qwen3.8-27b`).

## Arms
- **P1:** EP through K1-K7: Claude for K1-K4, K5 options A/B and the K6 final pass; Qwen for K5 options C/D, K6 first
  passes and K7.
- **P2 (per brief):** (a) plan-first K3->K4 vs one-shot (`comparative_benchmark` real-arm prompt); (b) AI hook (K5)
  vs shortlist engine lead; (c) Claude vs Qwen running K3+K4. Same seeds, same guards.

## Log per call (JSON lines, no raw transcript unless the owner opts in)
stage, arm, brief id, provider, model, request digest, input/output tokens, USD (reported or estimated, marked),
wall time, tool calls, repair turns, guard results (each check: pass/fail, value), accepted yes/no, failure code.

## Log per song
compile errors per seed; gate pass and reasons; register collisions; per melody track stepwise, entropy, range,
strong-beat CT; section contrast; S6 rounds used and which facts moved; judge verdicts both orders and flips;
total Claude USD; owner blind A/B result (later, separate sheet, order-balanced, key kept apart).

## Success readings (descriptive, not quality claims)
- Guard pass on first try and after repair, per stage and provider.
- Plan-first vs one-shot: gate pass rate on 3 seeds, compile errors, length vs spec.
- AI hook vs engine lead: strong-beat CT, bands met; owner preference only from blind A/B.
- Judge flip rate per provider (stop using a judge above 0.3).
- Cost per song vs the 0.10-0.25 USD estimate.

## Budget per run (to be confirmed by the owner)
| run | Claude calls | Claude cap | Qwen calls |
|---|---|---|---|
| P1 EP (4 tracks) | ~4 album-level + 5-7 per track (~25-30) | 1.50 USD hard stop | ~60 |
| P2 (6 briefs x 3 arms) | ~18-24 (K3+K4 with 1 repair, one-shot control) | 1.00 USD hard stop | ~50 |
Stop rule: when 80% of a cap is reserved, finish the current song offline and report; never auto-resend an
uncertain request.
