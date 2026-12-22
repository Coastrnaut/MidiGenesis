# Research: MG-2334

## R1 What makes a local server "another computer"
- Decision: `!claude && isPrivateLanHost(base)` in `consentRequestFor` (providersettings.cpp:324), where
  `isPrivateLanHost` is a new pure helper in netpolicy.h exposing the existing `isPrivateLanLiteral` rule
  (netpolicy.cpp, RFC 1918 and fc00::/7, canonical literals). Under MG-170 such an endpoint is admitted only as a
  local-network profile, so the address is exact. An allowlisted public HTTPS compatible host is not "local network"
  and keeps the cloud texts.
- Rationale: `!hostIsLoopback` alone would also catch approved remote compatible hosts and call them "your local
  network", which is false; reusing the policy's own range rule avoids drift.
- Alternatives: ask the network policy for `net.ok_local_profile` (needs the settings at text-building time; rejected
  as the only test, but the test table uses profile addresses).

## R2 Consent texts
- Decision: data categories = `localServerDataCategories()` (consent.cpp:24, includes the critique plan); text version
  `kLanConsentTextVersion = 3`; log note = fixed text from `lanServerLogNoteText()`: "The server on that computer may
  keep its own prompt log; MidiGenesis cannot check its settings." `ConsentRequest` gains `otherComputer` and
  `unencrypted` (not part of `consentKey`); `describeConsentRequest` adds "Where: another computer on your local
  network (host:port)" and, when HTTP, "Sent unencrypted over your local network: other devices on it could read it."
- Rationale: the same content leaves as for a server on this computer, so the same categories; a new version makes
  older grants for that address ask again (`findProvider` matches `g.textVersion >= textVersion`, consent_store.cpp:289).
- Alternatives: reuse version 2 (a grant under the this-computer text would not cover the network notice; rejected).

## R3 Where the checked address is compared
- Decision: in `guardedPostJson` right after `out.decision = evaluateEndpoint(...)` (llm.cpp:321-322), before the
  MG-3774 guard (`refuseLiveCall`) and the resolver. Comparison: `origin()` normal form of both (scheme lower, host
  lower without trailing dot or brackets, effective port), via a new `sameOrigin(a, b)` in netpolicy.cpp.
- Rationale: the transport is the last point every request passes (chat, listing, tool rounds); placing it before the
  live-call guard lets tests observe `net.unchecked_destination` versus `provider.live_refused` without any socket.
- Alternatives: compare inside `consentCheckFor` (bool closure cannot see the request URL; rejected).

## R4 Who sets the checked address
- Decision: the provider factory, when a consent gate is used with a local config: refuse
  `factory.consent_destination_mismatch` if `consentRequest->destination != origin(local->baseUrl)` (same normal form),
  else set `local->checkedOrigin = consentRequest->destination`. Callers with embedded consent may set it directly; the
  studio window wiring is a GUI split.
- Rationale: the factory already validates the consent gate pair (`factory.consent_incomplete`, line 267).
- Alternatives: set it in `localConfigFrom` (has no consent request; rejected).

## R5 Testing without outbound connections
- Decision: planted profile `192.168.77.5:1234`, LocalOnly mode; a temporary consent store file; `MG_NO_LIVE_CALLS=1`
  set by the test (qputenv) so an admitted request ends at `provider.live_refused` with
  `transportCounters().networkObjects` unchanged; mismatch cases end earlier at `net.unchecked_destination`; no-grant
  cases end at `consent.required`. A planted revert slot builds the consent request the MG-139 way (cloud texts,
  version 1) and the request without `checkedOrigin`, and asserts the AC checks would fail.
