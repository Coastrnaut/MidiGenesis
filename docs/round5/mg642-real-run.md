# MG-642 real song production check: runbook (lead only)

Owner decision 2026-12-03: another 20 USD of real-run spend, so the hard total Claude cap of the real_validation tool is
**91.711733 USD** (`mgrv::kHardCapUsd` in `tests/tools/real_validation.h`; `--cap` can only lower it). The committed
total at the approval was 63.453581 USD in `.autonomy/evidence/real-runs-20261201/spend.jsonl`. Stop rule (owner): stop
at 80% of the cap; never resend an uncertain request.

The implementing agent built and tested this mode with mock providers only. Nothing below has been run against a real
provider yet: the real run, its evidence and the acceptance record (spec SC-006) are the lead's remaining step.

## What the command does

`real_validation production` takes one brief through the research song stages (docs/lab/production-strategy.md
sections 3 and 7) on the MG-633 campaign:

| stage | lane | what | required |
|---|---|---|---|
| S0 | Claude | brief to song spec (JSON), 1 repair turn | yes |
| S1 | Claude | plan with hook (MGL, MG-625 plan prompt v2; lint errors refuse), 1 repair turn | yes |
| S1.5 | offline | MG-619 plan lint report | - |
| S2 | Qwen | alternative hook (complete plan, only THEMEs changed) | optional |
| S3 | offline | compile each usable plan at seeds 1 and 2 | - |
| S4 | offline | guards (hard gate, length, collisions, stepwise, entropy, chord tones, theme recurrence) | - |
| S5a | Qwen | first critique citing the guard facts | optional |
| S5b | Claude | final critique as an MGL diff (MG-625 K6 check), 1 repair turn | optional |
| S6 | offline | apply the diff, check and compile it, rank all candidates by guards | - |
| S7a, S7b | Qwen | MG-631 judge, both orders (disagreement = tie = guard ranking) | optional |
| S8 | offline | export `song/song.mgl`, `song/song.mgproj`, `song/song.mid` | - |
| AB | Claude | album bible (MG-625 K1), only when the preflight says it fits | optional |

Every Claude request: campaign reservation (campaign budget limited to 80% of the run allowance), consent, privacy,
audit, in-memory budget and the wire guard (worst case against the shared spend ledger and the hard cap under the
cross-process lock; dispatch line before, result line after; nothing more after a failure). Qwen goes only to the
loopback LM Studio endpoint. Optional stages never fail the song. If the run stops on the budget or the brief is held
or failed, the song is finished offline from the accepted S1 plan and the summary announces it.

## Commands

Run from the repository root with a Release build. `RV=build/windows-msvc/Release/mg_qt_tests.exe real_validation`.
LM Studio must be running on 127.0.0.1:1234 with `qwen/qwen3.8-27b` loaded. Use a scratch directory outside the
repository for `--work`, and the same `--out` and `--work` for every resume.

1. Preflight (no provider contacted, no key read, nothing created):

   ```
   RV production --dry-run yes --out .autonomy/evidence/MG-642/real-song --work <scratch>/mg642-work --spend-file .autonomy/evidence/real-runs-20261201/spend.jsonl
   ```

   Expected: `verdict: accepted`, 13 stages (album bible included), the worst-case table and the stop line.

2. The real run (the key is passed as a file path only; never paste or print it):

   ```
   RV production --out .autonomy/evidence/MG-642/real-song --work <scratch>/mg642-work --key-file <path-to-key-file> --spend-file .autonomy/evidence/real-runs-20261201/spend.jsonl --cap 91.711733 --budget 3.00
   ```

   Optional: `--brief "<text>"` (default: the P1 "Ignition" brief), `--duration 200`, `--album no`,
   `--claude-model claude-opus-5-5`, `--qwen-model qwen/qwen3.8-27b`, `--local-url http://127.0.0.1:1234`.

3. Resume after an interruption: run command 2 again unchanged. Decided stages are not sent again.

4. A held request (summary `held`, e.g. an interruption while a request was in flight) is never resent. Decide it:

   ```
   RV production --out <same> --work <same> --key-file <path-to-key-file> --spend-file <same> --resolve <request id> --choice abandon
   ```

   `--choice retry` re-sends it once and, for a dispatched Claude request, needs `--acknowledge-duplicate-charge yes`
   (the earlier request may have been charged). Then run command 2 again.

Exit codes: 0 song exported by the campaign; 3 refused by the preflight, blocked (key, price), interrupted, held,
failed or stopped on the budget (see `summary.json`); 2 usage; 4 tool error.

## Cost bound

- Hard bound per run: the preflight's stop line, 80% of the run allowance (`--budget 3.00` gives 2.40 USD). The
  preflight refuses when the worst case of all Claude requests (each repair turn included) exceeds it or when the
  committed total plus that worst case exceeds 91.711733 USD.
- Worst case of the default run (preflight, claude-opus-5-5 prices read 2026-12-01, every repair turn at its maximum
  input and output): song 1.565030 USD (S0 0.186120, S1 0.748540, S5b 0.630370) plus album bible 0.089920 USD,
  in all 1.654950 USD, under the 2.40 USD stop line. With the committed total of 63.453581 USD the run cannot pass
  65.108531 USD, far below the hard cap.
- Expected: 4 Claude requests (S0, S1, S5b, AB) plus up to 2 repair turns. Pilot P1a measured 0.53-0.68 USD for a
  whole 21-22 request Claude AI song; the strategy estimates 0.10-0.25 USD per staged song; expect well under 1 USD.
- Qwen is local and costs nothing; its requests may take several minutes each (reasoning).

## Evidence to commit

Under `.autonomy/evidence/MG-642/real-song/`: `preflight.json`, `summary.json` (`mock: false`), `campaign-view.json`
(reservations and per-lane totals), `stages.json` and `stages/*.json` (checked outputs and guards; no prompts, no raw
replies), `wire-claude.jsonl` and `wire-qwen.jsonl` (request and usage lines, never content), `song/song.mgl`,
`song/song.mgproj`, `song/song.mid`, `album-bible.json` when produced, and the new lines of
`.autonomy/evidence/real-runs-20261201/spend.jsonl`. Do not commit the `--work` directory. Record SC-006 only if the
summary shows the committed total after the run at or below 91.711733 USD and no held request was resent (wire logs
show one dispatch per request). Nobody has listened to the song: metrics are guards, not quality judgements.
