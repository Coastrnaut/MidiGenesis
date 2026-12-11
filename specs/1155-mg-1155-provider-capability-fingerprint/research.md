# Research: provider capability fingerprint (MG-1155)

## R1. Fact list (fingerprint input, version 1)

- **Decision**: `provider` (name), `provider_kind`, `model_id`, `context_tokens`, `model_max_output_tokens`,
  `tool_use`, `structured_output`, `reasoning`, `effort_levels` (sorted), `streaming`, `system_prompt`, `remote`,
  `tool_schemas` (sorted list of `{name, schema_sha256}` of the offered tool set). Each value is the known value or the
  string `unknown`.
- **Rationale**: the facts MG-588 derives (`ModelMetadata`, `DerivedParameters`) and `ProviderCapabilities` already
  hold; nothing new is fetched. Request-side values (asked output tokens, chosen effort) are not facts and are excluded
  so the fingerprint names the provider and model, not one request.
- **Alternatives**: hash the raw metadata reply (rejected: carries noise fields and possibly host details; not stable).

## R2. Canonical form

- **Decision**: JSON object, keys sorted bytewise, no whitespace, UTF-8, integers as decimal, booleans `true`/`false`,
  `unknown` as a string; sha256 of those bytes; printed `mg.capfp/1:<64 lowercase hex>`. Adding or removing a fact raises
  the version to `mg.capfp/2`.

## R3. Where the refusal sits

- **Decision**: one check at the outer provider layer before transport: for each asked setting (tools present,
  structured output asked, effort value, `max_tokens`), the fact must be known and support it; else refuse with
  `capability.unsupported` (fact false or limit exceeded) or `capability.unknown`, naming the setting. Settings the
  request does not ask for never cause a refusal (clarification 3).
- **Rationale**: one boundary covers studio, CLI, MCP and `real_validation`; matches the "no silent downgrade" rule.

## R4. Change within a run

- **Decision**: the run keeps the fingerprint of its first send; a later send whose fingerprint differs is refused with
  `capability.changed` and both values recorded; the run's later sends stop; nothing is resent.

## R5. Secret check

- **Decision**: run the MG-1031 scanner over the canonical bytes in the test's scanner fixtures; facts contain no
  header, key, host or path by construction (local servers record `provider_kind`, not the URL).

## R6. GEN census unchanged

- **Decision**: the GEN census (MG-1145) does not read the new field; the test runs the census fixture with and without
  the feature and compares bytes. If MG-1145 has not landed, this check is pending and the gate records it.
