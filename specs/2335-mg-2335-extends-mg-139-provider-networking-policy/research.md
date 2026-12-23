# Research: MG-2335

## R1 Where the tool-time check runs
- Decision: in `guardedPostJson` (src/qt/llm.cpp:321), replacing `evaluateEndpoint(r.url, r.network)` with
  `evaluateAtSendTime(r.url, r.network, r.liveNetwork)`, and in `judgeRedirect` (llm.cpp:292).
- Rationale: every provider request (Claude messages, batch, compatible chat, model listing, local detection) goes
  through this one transport (MG-168), so every tool round and every permitted retry is covered by one change.
- Alternatives: re-check in each adapter's early `evaluateEndpoint` (four places, easy to miss one; rejected as the only
  check, though the early checks stay as they are); re-check in `runToolLoop` (Qt-free core cannot read settings and
  would miss non-loop requests; rejected).

## R2 Combining set-up and live settings
- Decision: allowed only when both decisions allow; the set-up refusal wins when both refuse; a live-only refusal keeps
  the live code, appends "(network settings changed after the work started)" to the reason and sets
  `PolicyDecision.toolTime = true`. The allowed decision returned is the set-up one (same normalised URL and code).
- Rationale: the live check may only narrow (spec User Story 2); keeping MG-139 codes keeps tests and texts stable.
- Alternatives: live replaces set-up (could widen a running session; rejected); a new code `net.settings_changed`
  (loses which rule refused; rejected, the flag carries the "changed" fact).

## R3 The live source
- Decision: `using NetworkSettingsSource = std::function<std::optional<NetworkSettings>()>`; nullopt means unreadable
  and is judged as offline (MG-139 FR-012). `perUserNetworkSettingsSource(QString settingsFile = {})` opens QSettings
  (per-user default or the given INI file) on each call and returns `loadNetworkSettings`. Read once per request.
- Rationale: `loadNetworkSettings` already maps invalid values to offline; a fresh QSettings per call sees changes the
  panel saved; QSettings is safe to open on a job thread.
- Alternatives: a shared cached settings object with change signals (needs an event loop on the job thread; rejected).

## R4 Wiring
- Decision: `liveNetwork` on `ClaudeConfig`, `LlmEndpointConfig` and `ProviderChainOptions`; the factory copies its
  option into the chosen config when that config has none; adapters copy the config's source into
  `GuardedHttpRequest.liveNetwork` beside `hr.network`. The studio window wiring is a GUI split.
- Rationale: opt-in per caller (Clarification 1); tests and the studio CLI host keep fixed settings.

## R5 Test without outbound connections
- Decision: (a) a QTcpServer stand-in on 127.0.0.1 answers an OpenAI-compatible tool-call reply in round 1; a planted
  source switches LocalOnly → Offline after round 1; `runToolLoop` must end with `net.offline` and the stand-in must
  count 1 connection. (b) allowlist removal: provider on `https://api.example.test`, planted resolver that records
  calls and returns an empty list; round 1 reaches the resolver (`net.dns_failed`, proving both policies allowed), the
  source then removes the entry and the next request is refused with `net.not_allowlisted`, the resolver not called
  again, `transport_counters` network objects unchanged. (c) the stand-in answers round 2 with `307 Location:
  http://127.0.0.1.evil.test/`; the loop ends with `net.redirect` naming the target; no round 3. (d) a look-alike table
  at tool time equals `evaluateEndpoint` verdicts. (e) a widening live source never admits a set-up refusal. (f) planted
  revert: a test hook that makes the combiner ignore the live source makes cases (a) and (b) fail.
- Rationale: no name is resolved by the system and no packet leaves the machine; `MG_NO_LIVE_CALLS` stays satisfied
  (planted loopback targets, planted resolver).
