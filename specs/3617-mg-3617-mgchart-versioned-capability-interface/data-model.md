# Data model: MG-3617

See contracts/catalog-metadata.md (gated) for the document shape.

- **Metadata document**: schema, schema_version (1), unknown_fields ("ignore"), count, entries sorted by id.
- **Entry**: id, name, version, category, prefix, roles, enabled, seed_policy, sustained, class, params, surfaces.
- **Parameter**: name, unit (audited, never "unspecified"), min, max, default, integer, opt_in, truncated.
- **Migration row**: id, param (optional), kind in removed | param_removed | unit | bounds | default | integer |
  surface | class, reason (non-empty).
- **Change** (compare output): id, param, kind (adds schema | version for refused documents), detail.

State: accepted snapshot -> candidate derivation -> compare -> (no breaking change | declared migration) -> snapshot
rewritten by metadata-write.
