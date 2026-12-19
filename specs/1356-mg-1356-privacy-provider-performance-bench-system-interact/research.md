# Research: MG-1356

## R1 Where to exclude the lookup

- Decision: the adapter measures its own key read and reports it on the result; each timer subtracts it.
- Rationale: the timers (audit wrapper, provider chain) sit outside the adapter and cannot see when the key was read;
  moving their start inside the adapter would mean every decorator in between is timed differently. Subtraction keeps
  one measured span per timer and is exact for a single attempt.
- Alternatives: a callback "key read finished" into each timer (couples decorators); timing only the transport
  (already done by the compatible adapter, but the audit wrapper would then miss decorator time).

## R2 Several attempts

- Decision: `AccountFailoverProvider` sums the lookup time of every attempt into the returned result.
- Rationale: its loop calls the adapter once per account; only the last result is returned, so the earlier lookups
  would otherwise be counted.

## R3 Which results carry the value

- Decision: every result the adapter returns after the key read (success, transport failure, HTTP error, payload-gate
  refusal, missing key, cancelled before request); results refused before the read carry 0.

## R4 Clock

- Decision: `std::chrono::steady_clock` (monotonic), as the audit wrapper already uses.
