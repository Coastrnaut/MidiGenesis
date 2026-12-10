# Data model: MG-1007

- **TaxonomyRow**: kind `name`|`reg`, prefix, capability (non-empty), origin override (`core|r6|r7` or empty).
  Validation: unknown kind, empty capability, bad origin, repeated pattern → exit 2.
- **CatalogRow** (catalog.tsv, schema `mg.capability_catalog/1`): name, config, platform, capability, origin,
  critical (`yes`/empty), flags (`;`-joined of will-fail, disabled, may-skip, retry), needs_review (`yes`/empty),
  reason (`unmapped`, `flagged`, `critical`; `;`-joined). Sorted by config, platform, name.
- **Denominator** (summary): `denominator <capability> <config>/<platform> registrations=N critical=C honest=H`.
- **Removal** (summary): `removal <name> -> <successor>: mapped|blocked (<why>)|unknown`.
- **Change** (summary): `denominator-change <capability> <config>/<platform> <old> -> <new>`; defect
  `critical test dropped <name> (<config>/<platform>)`.
