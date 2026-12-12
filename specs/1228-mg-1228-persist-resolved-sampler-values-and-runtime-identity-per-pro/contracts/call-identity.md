# Contract: provider call identity (MG-1228)

- `SamplerSettings` {optional temperature, topP (double); optional topK, seed (int64)}: what the route sends.
- `RuntimeIdentity` {weightsSha256 + source, runtimeName, runtimeVersion as known-or-unavailable}.
- `weightsFromFile(path)`: known (sha256File, source file) or unavailable (reason = the read error code).
- `cloudRuntime()`: all three unavailable, reason "cloud provider: weights and runtime are not reported".
- `resolveCallIdentity(call, providerName, kind, req, settings, runtime)` -> record; max_tokens from `req.maxTokens`.
- `CallIdentityLog(path)`: `append(record)` (durable, one line; error `identity.write_failed`); `appendNext(make)`
  gives the next call number and appends; `readAll()` -> `{records, badLines: [{line, reason}]}`. Thread-safe; programs
  sharing a file take turns through a named process lock.
- Next call number = max(highest readable number, count of non-empty lines) + 1.
- `ProviderFactory::setCallIdentityLog(log)`: layer `call_identity` directly around the adapter in every chain.
- `IdentityRecordingProvider(inner, log, resolver)`: `send` resolves and appends first; on append failure returns a
  failed response (kind InvalidRequest, code `identity.write_failed`) without calling `inner.send`; otherwise forwards.
- No prompt, system, tool text, credential or path in a record.
