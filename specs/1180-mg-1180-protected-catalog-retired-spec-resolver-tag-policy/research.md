# Research: MG-1180

## R1. Build on MG-1003 and MG-1086, do not duplicate

- **Decision**: `resolve` reuses MG-1003's history reader (read bytes at a commit and path, digest check, protocols
  disabled). Retirement rows record the approval as the path and blob of MG-1086's authorization record.
- **Rationale**: one Git seam and one digest rule; the backlog says the lead decides whether DV-10 folds into
  MG-1003/MG-1086, and building on them keeps both options open.
- **Alternatives**: a separate reader (rejected: two digest rules could disagree).

## R2. Catalog format

- **Decision**: plain tab-separated text with a header row; one row per file; fields in the order of FR-001.
- **Rationale**: readable in any editor and in a diff; the append-only check is a prefix comparison of lines.
- **Alternatives**: JSON (rejected: diffs of appended entries are noisier; append-only harder to state plainly).

## R3. Append-only rule

- **Decision**: the base copy's lines must be the first lines of the new copy, unchanged and in order; anything else
  is a finding naming the first differing line.
- **Rationale**: simple, exact and explainable in one sentence.
- **Alternatives**: per-key comparison (rejected: allows reordering, which hides edits in review).

## R4. Protected set sources

- **Decision**: rows are generated once at implementation from MG-1183's `protected.tsv`, the evidence paths of passed
  ledger records, the MG-769 freeze record's run records and the registration paths in `tools/ledger/repath.cpp`;
  afterwards rows are only appended. `protected-check` reports a protected path whose bytes differ from its row.
- **Rationale**: covers every source the owner named; registration paths are read, never edited.
- **Alternatives**: computing the set on every run (rejected: a source silently dropping out would shrink the set).

## R5. Tag policy scope

- **Decision**: only tags whose names start with `archive/`; release tags keep their own owner rule.
- **Rationale**: the resolver never needs a tag; the policy only guards optional archive aids.

## R6. Archived mode in the validators

- **Decision**: when a ledger record's `spec_path` has rows in the retirement catalog, the validators read its records
  through `resolve` instead of the working tree; when it has no rows, behaviour is unchanged.
- **Rationale**: old behaviour kept for every unretired feature (backlog build-input readers table).
