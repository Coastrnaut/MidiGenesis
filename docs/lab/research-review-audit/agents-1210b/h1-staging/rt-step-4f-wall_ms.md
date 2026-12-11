# RT step 4f record

- Role: RT, non-writer (I wrote none of the trace, the rulings or the scripts). Doc-only, outcome-blind: no run
  outputs, cells, lane logs or MidiGenesis-out read; nothing built, run or sent.
- Date-time (system clock): 2026-12-10 23:30 EST.
- Subject: `h1-staging/wall_ms-trace.md` (the lead's claimed lines) at four source commits, read only with
  `git show <commit>:<path>`.
- Trace bytes: committed blob at research/paper HEAD 700341a37 = `edaa92a5eeac87ef983439ce2a9ea4f98b534e10`,
  sha256 `3c51e57bb962f1875bfe13c1e771c6121196b4258bc6f5bb4dc4bc7b4565d212`. The lead's out-of-git copy
  `C:/GIT/MidiGenesis-tmp/study400/wall_ms-trace.md` has the same sha256 (equal). Note: runbook v3 P10 names blob
  `d821240a...` (the 27a11e749 version); 700341a37 changed the file, so P10 must be updated to `edaa92a5...` or it fails.

## Verdicts

| Commit | Verdict |
|---|---|
| 3190b5597 | MAPPABLE |
| 65bcd68d7 | MAPPABLE |
| 0a05f7f21 | MAPPABLE |
| 8555d5e46 | MAPPABLE |

Definition that holds at all four: wall_ms of a wire.jsonl `event:"result"` row is the client-side time of one
non-streamed HTTP POST, from just before the bare adapter call to the end of the full response body, with no retry,
resend, redirect, failover, key-ring sync, budget wait, privacy or audit work inside it. One result row per
WireGuard::send, that is one per request; tool-loop turns are separate sends with separate rows.

## Per commit (path:line at that commit)

All paths below are `tests/tools/real_validation.cpp` unless named.

### 3190b5597
1. Timer: t0 :472, `inner_.send(req)` :473, end :474. Writer `o["wall_ms"]` :517 inside the result row (`o["event"]="result"` :495).
   `beforeSend` hook :471 and the dispatch/cap block (mutex scope :397-469) are before t0; the mutex is released before t0.
   Charging, spend-file append and halt logic run after :474.
2. Chain: `o.innerGuard` :1343; `src/qt/provider_factory.cpp:262-265` wraps the bare adapter first (`realAdapter`
   :49-50), then key_ring :267, consent :268, persistent budget :270-278, failover :279-292, budget :293-309, privacy
   :313, persistent audit / audit / validation :314-334, all outside. `src/ai/key_ring.cpp:616,627` one call per send.
3. `cc.stream = false` :1296; `lim.maxRateLimitRetries = 0` :1336.
4. `src/qt/claude.cpp:189-310` one `guardedPostJson` :269, no loop; `src/qt/llm.cpp` manual redirect policy :303,
   one-shot body :325, `loop.exec()` until `finished` :369 (connect earlier in the function), `readAll()` :374.

### 65bcd68d7
1. Timer :564-566, writer :609. Only WireGuard change vs 3190b5597: a `SpendLock` around the spend-file append of the
   result row (:620-623, lock at :621), after the timer and after the wall_ms write. Rest of WireGuard identical (diff checked).
2. innerGuard :1477; chain region :1414-1484 identical to 3190b5597:1280-1350. provider_factory.cpp, claude.cpp,
   llm.cpp, key_ring_vault.cpp, budget.cpp unchanged (no src/qt diff). key_ring.cpp changed: preflight/settle now take
   the cross-process ledger lock and reload from disk (`syncLocked`), but in KeyRolloverProvider::send (one call,
   key_ring.cpp:735), outside the guard.
3. stream=false :1430; maxRateLimitRetries=0 :1470.
4. As 3190b5597 (files unchanged).

### 0a05f7f21
Same lines as 65bcd68d7 (timer :564-566, writer :609, innerGuard :1477, stream=false :1430, retries 0 :1470).
Full diff vs 65bcd68d7 is only the `--stream optimised|p1` lane-name allow-list (around :5292-5488): a ledger
folder and mutex name, not HTTP streaming. key_ring.cpp equals 65bcd68d7.

### 8555d5e46
Timer :488-490, writer :533. WireGuard text identical to 3190b5597 (diff of :403-576 vs :387-560 empty).
innerGuard :1372; chain region :1309-1379 identical to 3190b5597:1280-1350; stream=false :1325; retries 0 :1365.
Only real_validation.cpp/.h and small src/orchestration edits differ from 3190b5597; no src/qt or src/ai change.
Tool loop outside the guard (runToolLoop :3197).

## Differences and notes (none changes the verdicts)

- N1 (all four): the credential read is inside the timer (claude.cpp reads `cfg_.credential()` before the POST;
  `makeKeyRingCredentialSource`, `src/qt/key_ring_vault.cpp:60-66`, calls `KeyRingSession::activeLabel()`, which takes
  the session's in-process mutex, then a Credential Manager read). At 65bcd68d7 and 0a05f7f21 that mutex is also held by
  preflight/settle while they wait for the cross-process ledger lock and reload the file. So a timed request could wait
  there only if another thread of the same process is in preflight/settle at that moment. The Claude fullsong path
  forces one worker (`o.workers = 1`, 65bcd68d7 :2188), so this is not expected; the write-up caveat ("includes
  credential read and connection setup") covers it. Not a FAIL.
- N2: timeout and cancel rows end at the abort (llm.cpp deadline/poll), not the last byte; pre-send refusals write
  near-zero rows marked `failed_before_sending` (3190b5597 :524; 65bcd68d7/0a05f7f21 :616; 8555d5e46 :540). Exclude
  per the trace item 6 and rulings 145.
- N3: other `wall_ms` fields (3190b5597 :2102, :2579, :2943, :4493 and their moved equivalents) are multi-request
  summaries; not latency. Use only result rows.
- N4: replay/checkpoint providers wrap the chain from outside, so a replayed answer writes no WireGuard result row.
- N5: trace wording "waits ... until `finished` (:369)" points at `loop.exec()`; the `finished` connect is a few lines
  earlier. Cosmetic.
- N6: P10 blob in runbook v3 is stale (see header). EL or research updates P10 before H1.
