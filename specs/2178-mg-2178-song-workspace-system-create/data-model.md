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
- A chained version is broken when its recomputed hash differs (fields_changed), when a parent's current recordHash
  differs from the one its hash was built with, detected as: the version's own fields unchanged but the hash only
  matches with the parent's old value - in practice reported when the parent is broken (parent_link_changed), when its
  stored value is malformed (hash_damaged), or when a parent id no longer resolves (parent_missing).
- Versions are walked in sequence order from the lowest.
