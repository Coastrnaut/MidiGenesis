# Data model: MG-1155

## CapabilityFacts

provider, provider_kind, model_id, context_tokens, model_max_output_tokens, tool_use, structured_output, reasoning,
effort_levels[], streaming, system_prompt, remote, tool_schemas[{name, schema_sha256}]. Every value known or `unknown`.

## CapabilityFingerprint

`mg.capfp/1:<hex>`; hex = sha256(canonical JSON of CapabilityFacts). Equal facts -> equal value; one changed fact ->
different value.

## CapabilityRefusal

request_id, setting (`tools`, `structured_output`, `effort`, `max_tokens`), reason (`capability.unsupported`,
`capability.unknown`, `capability.changed`), fingerprint (and `previous_fingerprint` for `changed`). Recorded in the
audit record's failure fields; spy sends 0.

## Records

Audit record gains `capability_fingerprint` (string, always present; `none` for the offline provider). Run records
(`result.json`) carry `capability_fingerprints` per provider/model used.
