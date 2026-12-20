-- MidiGenesis workspace schema, migration 0011 (MG-1718 provider audit hash chain). Applied inside one transaction after
-- 0010. Contract: specs/1718-mg-1718-mgl-plan-and-diagnostics-operator-measure/contracts/audit-chain.md.
-- chain_hash: SHA-256 of the row's append-time fields and the previous chained row's chain_hash; link_hash: SHA-256 of the
-- chain_hash and the one-time result link. Rows written before this migration keep NULL (unchained) and are not a problem
-- for `midigenesis_ws validate`. Additive only: two nullable bounded columns; no table, index or row is dropped or rewritten.
-- Edit only by adding a new migration file; this file is pinned by its SHA-256 in src/workspace/schema.cpp.

PRAGMA user_version = 11;

ALTER TABLE provider_audit ADD COLUMN chain_hash TEXT CHECK (chain_hash IS NULL OR (length(chain_hash) = 64 AND chain_hash NOT GLOB '*[^0-9a-f]*'));
ALTER TABLE provider_audit ADD COLUMN link_hash TEXT CHECK (link_hash IS NULL OR (length(link_hash) = 64 AND link_hash NOT GLOB '*[^0-9a-f]*'));
