# Data model: MG-3611 · F04 registration census

## CatalogCensus

| Field | Meaning |
|---|---|
| registered | number of registrations (disabled included) |
| historical | number of historical IDs |
| added | registered, not historical (sorted) |
| removed | historical, not registered (sorted) |
| duplicates | repeated in either list (sorted) |
| disabled | registered but disabled (sorted) |
| ok() | removed empty and duplicates empty |

## Census report row (TSV, one per ID in the union)

id, status (registered | disabled | added | missing), class (profile | action | selector | other), category, prefix,
version, fixture_version, enabled, roles, seed_policy, sustained, params (name[min..max def D int optin]),
profile_adapter, profile_fields, profile_effect, attack_motion, percussion_only, policy_selector, policy_action,
fixture_sha256.

## Class rule

profile if a performance adapter exists; else action if listed as a policy action; else selector if listed as a policy
selector; else other. One primary class per ID; the other surfaces stay as flags.
