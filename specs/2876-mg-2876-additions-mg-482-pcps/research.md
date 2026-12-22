# Research: MG-2876

- Decision: prove AC-1 at the adapter level with the account failover decorator around the Claude adapter, base URL
  `http://localhost:<port>` and a planted resolver. Rationale: a name (not a literal address) is what makes the resolved-address
  check run; the resolver counts calls per request and can answer differently for the second one. Alternative: a literal
  127.0.0.1 URL (rejected: no lookup happens, so the check is not exercised).
- Decision: AC-2..AC-5 by named existing tests (proof table in spec.md). Rationale: each is already proved under MG-486, MG-482,
  MG-493, MG-487, MG-179 and MG-1358; repeating them would duplicate tests.
