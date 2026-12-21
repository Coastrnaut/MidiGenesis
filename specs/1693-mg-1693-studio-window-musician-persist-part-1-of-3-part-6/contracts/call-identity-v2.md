# Contract: call identity record, schema 2 (MG-1693)

Schema `mg.provider_call_identity/2`. Same as MG-1228's schema 1 (specs/1228-.../contracts/call-identity.md) plus:

```json
"runtime": {
  "weights_sha256": {...}, "runtime_name": {...}, "runtime_version": {...},
  "context_length": {"state": "known", "value": "8192", "source": "settings"}
}
```

or `"context_length": {"state": "unavailable", "reason": "..."}`.

- Writers always write schema 2.
- Readers accept schema 1 and 2. A schema 1 record has context length unavailable "not recorded by schema 1". A schema 2
  record without `context_length`, with a value that is not a positive whole number, or with a source other than
  `settings` is `identity.malformed`.
- Field comparison names `runtime.context_length`.
