-- MidiGenesis workspace schema, migration 0010 (build provenance per revision; MG-645, R6-003, paper reasons C19-R1 and
-- C20-R1). Applied inside one transaction after 0009.
-- Every revision also records the build that produced it: compiler id and full version (e.g. "MSVC 19.50.35717.0"), the
-- /fp mode mg_core was compiled with and the build type; 0009 already records the engine version. Revisions written
-- before this migration keep their rows and read 'unknown' for the three values (the column default).
-- Additive only: three bounded columns with a default; no table, index or row is dropped or rewritten.
-- Edit only by adding a new migration file; this file is pinned by its SHA-256 in src/workspace/schema.cpp.

PRAGMA user_version = 10;

ALTER TABLE revisions ADD COLUMN build_compiler TEXT NOT NULL DEFAULT 'unknown' CHECK (length(CAST(build_compiler AS BLOB)) BETWEEN 1 AND 64);
ALTER TABLE revisions ADD COLUMN build_fp_mode TEXT NOT NULL DEFAULT 'unknown' CHECK (length(CAST(build_fp_mode AS BLOB)) BETWEEN 1 AND 64);
ALTER TABLE revisions ADD COLUMN build_type TEXT NOT NULL DEFAULT 'unknown' CHECK (length(CAST(build_type AS BLOB)) BETWEEN 1 AND 64);
