# Contract: `mg.auth/1` validator (Qt-free, mg_core)

`Result<AuthorizationRecord> parseAuthorization(std::string_view bytes)`
`AuthorizationVerdict checkAuthorization(const AuthorizationRecord&, const AuthorizationRequest&, std::int64_t nowUtcMillis, std::int64_t shareCapMicros)`

Refusal codes (first failure wins, in this order):
1. `auth.missing` (no file given when required; raised by the caller)
2. `auth.malformed` (size, UTF-8, JSON, duplicate key, wrong type, bad timestamp/decimal/id form)
3. `auth.unknown_field` (field name in the message)
4. `auth.missing_field`
5. `auth.mismatch` (field: mode, provider, model, share, command)
6. `auth.not_yet_valid` / `auth.expired`
7. `auth.over_share` (cap_usd micro > shareCapMicros; equal accepted)
8. `auth.clock_unavailable` (the caller could not read the UTC clock; checked before 6)

`auth.provider_swap` is raised by the tool's provider pin at send time, not by the validator.
Messages never contain the approval quote.
