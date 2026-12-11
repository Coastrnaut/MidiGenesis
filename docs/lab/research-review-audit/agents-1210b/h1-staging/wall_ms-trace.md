# wall_ms trace at 3190b5597 (research §143)

Verdict: MAPPABLE, with one caveat. Each wire `result` row's wall_ms is one HTTP POST, timed from just before the
adapter call to the complete (non-streamed) body, with no retries, waits, rollover or failover inside it. It also
includes a small amount of per-request client work: DNS, a new TCP+TLS connection, a credential read, and building and parsing the JSON body.

1. Chain position. tests/tools/real_validation.cpp:1343 sets `o.innerGuard` to WireGuard. src/qt/provider_factory.cpp:262-265
   wraps the raw adapter first (`inner{"adapter"}`, :255-258). Only after that come key_ring (:267), consent_gate (:268),
   persistent_budget (:270-278), failover_policy (:279-292), budget (:293-309), privacy (:313), persistent_audit, audit
   and validation (:314-334). So `inner_` is the bare ClaudeMessagesProvider (provider_factory.cpp:49-50). Every wrapper
   listed in the question sits OUTSIDE wall_ms.
2. Outer layers re-enter WireGuard once per attempt. KeyRolloverProvider::send makes "exactly one call; never repeated
   here" (src/ai/key_ring.cpp:616,627). The BudgetedProvider pacing sleep (src/ai/budget.cpp:455) and retry wait (:537)
   happen around `inner_.send` (:523), so outside the timer. Retries are off in any case: maxRateLimitRetries = 0
   (real_validation.cpp:1336; provider_factory.cpp:197-203). A rollover resend or a tool-loop turn therefore gets its own
   dispatch/result pair with its own wall_ms. It is never added into an earlier row.
3. Timer. t0 is taken just before `inner_.send(req)` and ms just after (real_validation.cpp:472-474). The value is written
   as `o["wall_ms"]` (:517). The `s_->wallMs += ms` total (:493) is a run sum, so do not use it as latency.
4. Adapter, one request. ClaudeMessagesProvider::send (src/qt/claude.cpp:189-310) runs local checks, reads the credential
   (Credential Manager through src/qt/key_ring_vault.cpp:60-66), builds the body (:227) and makes ONE call,
   `guardedPostJson` (:269). It does not loop, retry or run tools. Tool calls are returned to the caller.
5. HTTP, waits for the last byte, no streaming. real_validation.cpp:1296 sets `cc.stream = false`, so there is no onChunk.
   guardedPostJson (src/qt/llm.cpp:276-389) resolves DNS (:290-294) and creates a fresh QNetworkAccessManager, so each
   request opens a new connection. Redirects are never followed (:303). The body is a one-shot upload that is never
   resent (:325). The code waits in `loop.exec()` until `finished` (:369) and then calls `readAll()` (:374).
   So the timer stops after the last response byte.
6. Rows to exclude. Pre-send refusals (consent, missing credential, policy) also write a result row with a near-zero
   wall_ms; they are marked `failed_before_sending` (:524). Timeouts and cancellations end at the abort, not the last
   byte. Keep only ok rows, or HTTP-status rows that are not failed_before_sending.

Caveat for the write-up: wall_ms is client-side end-to-end time for one request. It includes connection setup and
light local serialisation (milliseconds), not server time alone and not time to first token.
Other fields named wall_ms (real_validation.cpp:2102, :2579, :2943, :4493) are song-, window- or run-level summaries
that cover many requests and local work. They are NOT mappable to latency. Use only wire.jsonl `event:"result"` rows.

## 8555d5e46 (reserve lane: --session-output-tokens)

Verdict: MAPPABLE, same definition as 3190b5597. The diff touches only tests/tools/real_validation.cpp (+139/-15).
provider_factory.cpp, key_ring.cpp, budget.cpp, keyfile.cpp, claude.cpp and llm.cpp are unchanged.
- Writer: tests/tools/real_validation.cpp:533. Timer: :488-490, around `inner_.send(req)`. The WireGuard block (:456-546)
  is byte-identical to 3190b5597:440-530.
- WireGuard is still innermost: innerGuard is set at :1372, and the factory chain is unchanged (provider_factory.cpp:262-265).
- stream=false (:1325) and maxRateLimitRetries=0 (:1365). The region :1309-1379 matches 3190b5597:1280-1350.
- Nothing in the diff adds a sleep, wait, retry, resend, rollover or HTTP streaming. The tool loop stays outside
  (runToolLoop :3197 calls the outer chain).

## 65bcd68d7 (reserve lane pilot: aisong --role-tools off|on)

Verdict: MAPPABLE, same definition. The diff touches real_validation.cpp and src/ai/key_ring.cpp. The other five files are unchanged.
- Writer: real_validation.cpp:609. Timer: :564-566, around `inner_.send(req)`. The only WireGuard change is a
  `SpendLock` (a cross-process file lock) around the spend-file append. That append runs after the timer stops and after
  wall_ms is written, so it is not timed.
- WireGuard is still innermost: innerGuard at :1477. The chain region :1414-1484 matches 3190b5597:1280-1350, with
  stream=false (:1430) and maxRateLimitRetries=0 (:1470).
- key_ring.cpp adds key subsets, ledger disk reload/sync and a cross-process lock in preflight/settle. KeyRollover sits
  outside WireGuard (provider_factory.cpp:267), so lock waits and reloads are not timed.
- `--role-tools off` only removes the role tools, so each role call becomes one plain request. With tools on, the loop
  still runs outside the guard (runToolLoop :3592). Each turn gets its own result row.

## 0a05f7f21 (k4/p1-stream test slot)

Verdict: MAPPABLE, same definition. This build is 65bcd68d7 plus 14 changed lines in real_validation.cpp.
Those lines only add `p1` to the allowed `--stream` lane names, which select a ledger folder and mutex. They have
nothing to do with HTTP streaming.
- Writer :609, timer :564-566, innerGuard :1477, stream=false :1430, maxRateLimitRetries=0 :1470. All are identical to 65bcd68d7.
- key_ring.cpp matches 65bcd68d7, and nothing moves inside the timer.
