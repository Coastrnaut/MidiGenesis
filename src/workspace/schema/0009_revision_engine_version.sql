-- MidiGenesis workspace schema, migration 0009 (engine version per revision; research paper/code mismatch item 8, claim
-- C19-R1 "engine version in lineage"). Applied inside one transaction after 0008.
-- The workspace row names only the program that created the workspace (workspace.app_version); from this schema on each
-- revision also records the engine (mg_core generator and evaluation build, e.g. "midigenesis 1.2.3") that produced it.
-- Revisions written before this migration keep their rows unchanged and read back with an unknown engine version (NULL).
-- Additive only: one nullable bounded column; no table, index or row is dropped or rewritten.
-- Edit only by adding a new migration file; this file is pinned by its SHA-256 in src/workspace/schema.cpp.

PRAGMA user_version = 9;

ALTER TABLE revisions ADD COLUMN engine_version TEXT CHECK (engine_version IS NULL OR length(CAST(engine_version AS BLOB)) BETWEEN 1 AND 64);
