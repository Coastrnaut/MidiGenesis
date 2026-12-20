# Research: MG-1718 audit hash chain

## R1 Where the values are computed
- Decision: in the store's append/link, through one Qt-free core function, inside the store's existing write path.
- Rationale: both stores must agree (FR-010); the store knows the previous row; the SQLite store already serialises
  writes in one connection transaction.
- Alternatives: computing in `AuditingProvider` (misses direct `appendProviderAudit` callers); a SQLite trigger (SQLite
  has no built-in SHA-256; would need an extension, a new dependency).

## R2 Text form hashed
- Decision: `mg.audit.chain/1\n` then `prev:<64 hex>\n`, then one line per append-time field in fixed order,
  `name=<byte length>:<value>\n`, a null written as `name=-\n`; tools joined by `,` (names are `[A-Za-z0-9_-]`).
  Link: `mg.audit.link/1\nchain:<hash>\n` and the four link fields the same way.
- Rationale: length prefixes make the form unambiguous; plain text a person can recompute.
- Alternatives: JSON dump (key order and number formatting become part of the contract).

## R3 Schema change
- Decision: migration 0011 adds `chain_hash` and `link_hash` TEXT columns, nullable, each checked as 64 lowercase hex
  when present; `PRAGMA user_version = 11`.
- Rationale: additive (like 0009/0010); pinned SHA-256 per CLAUDE.md; old rows keep NULL (unchained).
- Alternatives: a separate chain table (two writes per append, more ways to drift).

## R4 Older rows
- Decision: rows before the first chained row are unchained and not a problem; any unchained row after a chained one is
  broken (clarification); linking an unchained row stores no link value.

## R5 Already-met check
- main has no chain: `grep chain_hash src` is empty and validate reads no audit table, so MG-1718 is not already met.
