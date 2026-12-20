# Data model: MG-1718

## provider_audit (migration 0011 additions)
| column | type | rule |
|---|---|---|
| chain_hash | TEXT NULL | NULL (unchained, written before 0011) or 64 lowercase hex |
| link_hash | TEXT NULL | NULL unless linked and chained; 64 lowercase hex |

## ProviderAuditRecord (core struct) additions
- `std::optional<std::string> chainHash` — set by the store at append.
- `std::optional<std::string> linkHash` — set by the store at link (only when chainHash is set).

## AuditChainReport
- `status`: `empty` | `intact` | `broken` (validate also reports `unreadable` when the rows cannot be read)
- `chained`, `unchained`: row counts
- `brokenAt`: seq of the first broken row (broken only)
- `reason`: `chain_mismatch` | `chain_missing` | `chain_malformed` | `link_mismatch` | `link_missing` | `link_unexpected`

## State rules
- Append: `chainHash = auditChainHash(previous chained value or 64 zeros, row)`.
- Link: `linkHash = auditLinkHash(chainHash, link fields)` when chainHash is set; otherwise none.
- Verify (seq order): before the first chained row, unchained rows are counted; from the first chained row on, every row
  must have a well-formed value equal to the recomputed one, and its link value must match exactly when linked.
