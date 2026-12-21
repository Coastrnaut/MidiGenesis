# Research: MG-1459 local critic

- **Decision**: reuse `Host::localModel` (MG-1196) through a ModelProvider adapter in the studio library.
  **Rationale**: the host already enforces loopback resolution, no redirects, one send, the privacy filter and reports
  whether anything was sent. **Alternatives**: a new host hook (more Qt code, duplicate guards); a new provider class in
  `resolveProvider` (would make `local` "available" for every provider-capable command, widening scope).
- **Decision**: unavailable = the host failed with `studio.provider.failed` and `requestSent` false. **Rationale**: the
  s5a test (case 7) shows a closed port yields exactly that; a failure after sending is a provider error (exit 10).
  **Alternatives**: a probe request (rejected in clarification: an extra connection).
- **Decision**: reuse the local consent grant (provider key `openai-compatible@<host:port>`, origin, model,
  `kLocalConsentTextVersion`). **Rationale**: one consent store, same text; the commentary request is smaller than the
  plan the text names. **Alternatives**: a new consent scope (the window has no UI for it).
- **Decision**: share the endpoint parser in a header. **Rationale**: one rule for both commands. Behaviour of s5a unchanged.
