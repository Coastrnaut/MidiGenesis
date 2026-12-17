# Contract: catalogue metadata document (schema_version 1)

```
{ "schema": "midigenesis.catalog-metadata", "schema_version": 1, "unknown_fields": "ignore", "count": N,
  "entries": [ { "id", "name", "version", "category", "prefix", "roles": [..], "enabled", "seed_policy",
                 "sustained", "class": "profile|action|selector|other",
                 "params": [ { "name", "unit", "min", "max", "default", "integer", "opt_in", "truncated" } ],
                 "surfaces": { "generator": true,
                               "profile": null | { "fields": [..], "effect", "constraint", "adapter",
                                                   "percussion_only", "attack_motion" },
                               "policy_selector": bool, "policy_action": bool } } ] }
```

Canonical JSON (sorted keys), entries sorted by id. Migrations file: `{"migrations":[{"id","param"?,"kind","reason"}]}`
with kind in removed | param_removed | unit | bounds | default | integer | surface | class.
