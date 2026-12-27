# Data Model: MG-2178

## RevisionRecord (extended)
| Field | Type | Rule |
|---|---|---|
| recordHash | optional string | 64 lowercase hex; nullopt = unchained (saved before the migration) |

## RevisionChainReport (new, read-only)
| Field | Type | Rule |
|---|---|---|
| status | enum | intact (no broken, >= 1 chained) / broken / none (no chained versions) |
| chained, unchained | count | every version counted once |
| brokenAt | optional revision id | lowest sequence broken version |
| broken | list (<= 20) | {revision, reason}; reason in fields_changed, parent_link_changed, hash_damaged, parent_missing |
| moreBroken | count | broken versions beyond the 20 listed |

## Rules
- Versions are walked in sequence order from the lowest; every version is counted once as chained or unchained.
- A chained version is checked by recomputing its hash from its stored fields and its parents' stored recordHash values:
  - `hash_damaged`: its stored value is not 64 lowercase hex.
  - `parent_missing`: a parent id no longer resolves to a stored version.
  - `fields_changed`: the recomputed hash differs and every parent is itself intact (the change is in this record).
  - `parent_link_changed`: the recomputed hash differs and a parent is broken (the damage started earlier).
- An unchained parent contributes "-" to the hash, so a chained child of a pre-feature version is checked normally.
