# Feature Specification: Recipe lifecycle and promotion

**Feature Branch**: `round8/mg-1068-1069-recipes` (group G16; spec folder `specs/1069-mg-1069-recipe-lifecycle-promotion`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1069 (Round 8, handle F19-b, group G16, wave 3, start PRE: branch only, merged into main only through the
Round 8 batch gates). Master plan `round8-master-plan.md` section R8F19 ("Promote/demote per task; retire only with
dependency/evidence review"), the kit table row KIT-06 (release/promotion: same dev set, seed and version comparisons,
an actual decision record, no universal score) and acceptance R8F19-AC02 (role specificity), AC04 (evidence grade),
AC05 (retirement) and AC06 (version change). Predecessors: MG-1068 (the recipes interface, catalog, `mg.recipe/1`
document and `mg.recipe.compose/1` manifest) and MG-1044 (kit attempt records, `index.csv` integrity and the run
folder layout). Plan scope: role-specific promotion, evidence grade, retirement with external callers, version-change
pairs, a separate lifecycle table, promotion writes through the kit.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: What makes recorded evidence stale besides a changed recipe document? → A: A change in the versions of the
  strategies the recipe uses (each role's `strategy@version` as recorded in the decision). The product build version
  alone does not make evidence stale; it is recorded for reference only.
- Q: Where does the lifecycle table live, and what does a reader see without one? → A: The kit commands take the table
  path explicitly (`--table FILE`); no table ships with the product. `recipes status` without `--table` reports every
  built-in recipe as "no decision".
- Q: What is an approved migration for retirement, given the built-in catalog is code? → A: A migration approval file
  (`mg.recipe.migration/1`: from `id@version`, to `id@version`, non-empty reason, reviewer, date) cited by the retire
  decision. Because retirement never removes the document, a retired version still resolves directly; the approval
  tells callers where to move.
- Q: Which status changes are allowed? → A: `candidate`, `promote` and `demote` decisions apply from any status except
  `retired`; `retired` is final for that (recipe, version, use case) in this feature (a returning recipe gets a new
  version). A decision that would not change anything (same status, grade and evidence hash) is still recorded.
- Q: Who and when is recorded, and from where? → A: Every decision takes `--reviewer` (a simple id, 1..48 of
  `[a-z0-9_.-]`) and `--date YYYY-MM-DD` as inputs; neither is read from the machine (user name or clock), so records
  stay deterministic and carry no machine identity.

## User Scenarios & Testing *(mandatory)*

The users are the catalog and research reviewers who decide which recipe versions are offered as defaults for which
task, and the people and tools that read that decision (the `recipes` CLI, later the studio). A recipe (MG-1068) is a
versioned combination of existing strategies; this feature records, separately from the recipe documents, what is
known about each recipe version for each use, and refuses decisions the evidence does not support.

### User Story 1 - Promote a recipe version for one use, with its evidence grade (Priority: P1)

A reviewer has composed songs from `pop_first_sketch` v1 (MG-1068 `recipes compose --manifest`) into a kit run folder
and wants to record that v1 is promoted for the use "pop first sketch" with the roles it was checked on. The decision
names the evidence grade the run actually supports. Technical evidence (files intact, manifests match, every declared
role present and inside its range) is labelled as technical only and never as listening-validated.

**Why this priority**: Promotion is the decision the lifecycle exists for; AC02 and AC04 are about how it is scoped
and labelled.

**Independent Test**: Build a small run folder of composed songs and manifests for one recipe, record a promotion for
one use case and its roles, then read the lifecycle table and the decision record: the entry is scoped to that use and
those roles, its grade is `technical`, its label says technical checks only, and there is no score anywhere.

**Acceptance Scenarios**:

1. **Given** a run folder whose index lists composed songs and their manifests for `pop_first_sketch` v1 and every
   file matches its listed size and sha256, **When** the reviewer promotes v1 for use case `pop_first_sketch` with
   roles `bass,lead`, **Then** the lifecycle table gains one entry (recipe, version, use case, roles, status
   `promoted`, grade `technical`) and a decision record is written that names the run folder listing sha256, the recipe
   document sha256, the generator version and the label "technical checks only; not listening-validated".
2. **Given** the same evidence, **When** a reader asks for the status of `pop_first_sketch` v1 for a different use case
   (for example `techno_bass`), **Then** the answer is "no decision" (not promoted): a promotion for one use never
   carries over to another (AC02).
3. **Given** a promotion request that asks for grade `listening`, **When** no recorded listening result exists in the
   evidence, **Then** it is refused (`recipe.lifecycle.no_listening_evidence`) and nothing is written (AC04).
4. **Given** a promotion request with a numeric score or rank field, **When** it is checked, **Then** it is refused:
   the table and the decision record have no score field (AC02, "no universal score").
5. **Given** a run folder where one listed file's sha256 differs, or an attempt never reached a terminal line, or a
   manifest names another recipe version, **When** the reviewer promotes, **Then** it is refused with the code of the
   first defect and nothing is written.

---

### User Story 2 - Stale evidence blocks promotion (Priority: P1)

A recipe document or one of its strategies changes after its evidence was recorded. The old evidence must not keep a
promotion alive or support a new one.

**Why this priority**: AC04's negative case: stale evidence prevents unsupported promotion.

**Independent Test**: Record a promotion, then present a catalog in which the same id and version has a different
document: the status reads `stale`, and a new promotion that cites the old run is refused.

**Acceptance Scenarios**:

1. **Given** a promoted entry whose recorded recipe document sha256 differs from the current document of the same id
   and version, **When** the status is read, **Then** it is reported `stale` (not `promoted`) with the reason.
2. **Given** the same mismatch, **When** a promotion cites evidence whose manifests name the old document hash or an
   older generator version, **Then** it is refused (`recipe.lifecycle.stale_evidence`).
3. **Given** a recipe id and version whose document changed, **When** any decision is requested for it, **Then** it is
   refused (`recipe.lifecycle.version_unchanged`): a changed recipe needs a new version (see US4).

---

### User Story 3 - Retire only after a caller audit and an approved migration (Priority: P2)

A reviewer suspects `rock_first_sketch` v1 duplicates another recipe and wants to retire it. Saved songs and manifests
outside the catalog may still reference it.

**Why this priority**: AC05: retain until a safe migration is approved; no deletion to meet a count.

**Independent Test**: Point the caller audit at a folder holding a manifest and a project that reference the recipe;
retirement is refused until a migration entry and its approval exist; after retirement the recipe still resolves
(through the migration) and its document is still in the catalog.

**Acceptance Scenarios**:

1. **Given** a folder of saved manifests and projects, **When** the reviewer runs the caller audit for a recipe
   version, **Then** it lists every file that references it (by recipe id and version) with its sha256, and writes the
   caller map.
2. **Given** at least one caller and no approved migration from that version to a replacement, **When** the reviewer
   retires it, **Then** it is refused (`recipe.lifecycle.callers_unmigrated`) and the entry is retained.
3. **Given** an approved migration and a paired comparison of the old and replacement recipes on the same seeds (the
   regression map), **When** the reviewer retires, **Then** the entry's status becomes `retired`, the decision record
   names the caller map and the regression map, and the recipe document is not removed.
4. **Given** any request that would delete an entry or a recipe document, **When** it is checked, **Then** it is
   refused (`recipe.lifecycle.no_delete`): the lifecycle never removes entries.

---

### User Story 4 - A changed recipe is a new version with a paired old/new comparison (Priority: P2)

A reviewer modifies the rhythm of a recipe and publishes it as v2. The decision about v2 needs the paired comparison of
v1 and v2 on the same seeds and settings, the intended differences and the limitations. Weak evidence demotes.

**Why this priority**: AC06.

**Independent Test**: A run folder with v1 and v2 manifests on the same seeds supports a v2 decision that names the
pair; a run where the seeds differ or one side is missing is refused; a weak result on a promoted version demotes it.

**Acceptance Scenarios**:

1. **Given** a run folder with manifests of v1 and v2 for the same seeds and tempo, **When** the reviewer
   records v2 for a use case with stated intended differences and limitations, **Then** the decision record names the
   pair (each seed with both MIDI sha256 values), the differences and the limitations, and the grade is `paired`.
2. **Given** a run folder where some seed has only one side, or the settings differ between the sides, **When** the
   reviewer records v2, **Then** it is refused (`recipe.lifecycle.unpaired`).
3. **Given** an empty intended-differences or limitations text, **When** the reviewer records v2, **Then** it is
   refused (`recipe.lifecycle.missing_rationale`).
4. **Given** a promoted entry, **When** the reviewer records new evidence for it that fails a technical check (a
   declared role missing or a note outside its declared range in any composed song), **Then** the entry is demoted
   (status `demoted`) with the failing check in the decision record, instead of the promotion staying in place.

---

### Edge Cases

- A decision for a recipe id that is not in the catalog (and not a migration source): refused (`recipe.unknown`, the
  MG-1068 code); the lifecycle never invents an entry for an unknown recipe.
- A decision that cites an empty run folder (no index rows) or one with no manifest for the recipe: refused
  (`recipe.lifecycle.no_evidence`).
- Two decisions for the same recipe, version and use case: the later one replaces the entry's status and grade; both
  decision records are kept, and the entry names the latest decision.
- A lifecycle table that is missing: read as empty (every status "no decision"); a table that does not parse, has an
  unknown member or a duplicate (recipe, version, use case): refused (`recipe.lifecycle.bad_table`), never repaired.
- A decision output that already exists: refused, never overwritten; the table is replaced atomically, so a failed
  decision leaves it unchanged.
- An index path that escapes the run folder: refused before any file is opened (the MG-1044 rule).
- Use case and role names: the use case is a simple lowercase id (3..48 characters, `[a-z][a-z0-9_]*`); roles are the
  MG-1068 track roles, each must be a role the recipe declares.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001 Separate lifecycle table**: Lifecycle state lives in one table document (`mg.recipe.lifecycle/1`), separate
  from recipe documents and from the built-in catalog; no recipe document gains a status, grade or score member. The
  table holds one entry per (recipe id, version, use case) with: roles (non-empty subset of the recipe's roles),
  status, grade, the recipe document sha256 and each role's `strategy@version` the evidence was recorded against, the
  generator build version (reference only), and the latest
  decision record's file name and sha256. Its members are closed; entries are sorted by recipe id, version, use case.
- **FR-002 Status set**: The closed status set is `candidate`, `promoted`, `demoted`, `retired`. A version with no
  entry for a use case has status "no decision". A reader also derives `stale` (FR-006) at read time; `stale` is never
  stored.
- **FR-003 Grade set**: The closed evidence grade set is `technical` (every composed file intact and its manifest
  consistent, every declared role present with all notes inside its declared range), `paired` (technical, plus an
  old/new pair on the same seeds and settings, FR-010) and `listening` (reserved: requires a recorded listening result
  in the evidence; this feature has no such reader, so a request for it is refused with
  `recipe.lifecycle.no_listening_evidence`). Each grade has a fixed label; the `technical` and `paired` labels state
  "not listening-validated".
- **FR-004 Use-case scope, no universal score**: A decision is always for one use case and an explicit list of roles.
  A status lookup answers only for the (recipe, version, use case) asked; no decision applies to another use case. No
  table entry, decision record or output carries a numeric score, rank or "best" flag, and a request that supplies one
  is refused (`recipe.lifecycle.bad_request`).
- **FR-005 Evidence through the kit**: Every decision cites one kit run folder (MG-1044 layout: `index.csv` with
  `path,bytes,sha256` rows, optional `attempts.jsonl`). Before deciding, every index path is checked for escape, every
  listed file for presence, size and sha256, and every attempt in `attempts.jsonl` must have a terminal line; any
  defect refuses the decision with the MG-1044 finding code wrapped as `recipe.lifecycle.evidence_integrity`. The
  evidence for a recipe version is the set of indexed `mg.recipe.compose/1` manifests naming it, each with its indexed
  MIDI file (manifest `midi.sha256` equals the indexed sha256).
- **FR-006 Staleness**: An entry is `stale` when its recorded recipe document sha256 differs from the current
  document's sha256 for the same id and version, or when any recorded role `strategy@version` differs from the
  current strategy version. A promotion whose evidence manifests name another document hash, another recipe version
  or another strategy version is refused (`recipe.lifecycle.stale_evidence`). The generator build version is recorded
  for reference and does not by itself make evidence stale.
- **FR-007 Version discipline**: A decision for an id and version whose current document hash differs from the hash
  in its existing entry is refused (`recipe.lifecycle.version_unchanged`); a changed recipe must carry a new version.
- **FR-008 Technical checks**: For each evidence song: the MIDI file re-reads; it has one note track per recipe role
  named after the role; every pitched role's notes lie inside the recipe's declared range; the manifest's recipe id,
  version and seed match. A failure on a `promote` request refuses it (`recipe.lifecycle.checks_failed`) unless the entry is already `promoted`; a failure recorded against a `promoted` entry
  demotes it (FR-011).
- **FR-009 Retirement**: Retiring a version requires (a) a caller map produced by the caller audit for that version
  (FR-012) and (b) when the map lists any caller, an approved migration from the version to a replacement recipe
  version (a migration approval file `mg.recipe.migration/1` with from and to `id@version`, a non-empty reason, the
  reviewer and the date) and a regression
  map: a paired comparison of the old and the replacement versions on the same seeds (FR-010). Missing parts refuse
  with `recipe.lifecycle.callers_unmigrated` or `recipe.lifecycle.unpaired`. A retired entry keeps its recipe document
  in the catalog and stays resolvable (directly or through the migration).
- **FR-010 Pairs**: A paired comparison holds, for every seed in the evidence, one manifest of each side with equal
  seed and tempo (the title does not change the music and is not part of the compose manifest); a seed with one side or unequal settings is refused (`recipe.lifecycle.unpaired`). The
  decision record lists each pair (seed, both MIDI sha256 values, both note counts per role) plus the reviewer's
  intended differences and limitations, both required and non-empty (`recipe.lifecycle.missing_rationale`). Grade
  `paired` is given only with a pair; a request for `paired` without one is refused (`recipe.lifecycle.unpaired`). The
  side named by the request (`--recipe`, `--version`) is the new side; the other (`--pair-with`) is the old side.
- **FR-011 Demotion**: A `demote` decision (explicit, or the result of recording failing evidence against a promoted
  entry) sets status `demoted` and names the failing check or the reviewer's reason. Weak evidence (failing technical
  checks, unpaired version change) never leaves a version promoted.
- **FR-012 Caller audit**: The caller audit reads the files under one named folder (`.json` manifests and `.mgproj`
  projects, at most 10000 files, each at most 8 MiB) and lists each file that references the recipe id and version
  (a manifest's `recipe` object, or a project's `recipe` metadata `id@version`), with its relative path and sha256, in
  path order. It writes the caller map (`mg.recipe.callers/1`) and changes nothing else.
- **FR-018 Transitions and identity**: `candidate`, `promote` and `demote` apply from any status except `retired`,
  which is final for its (recipe, version, use case). Each decision takes the reviewer (1..48 of `[a-z0-9_.-]`) and the
  date (`YYYY-MM-DD`) as inputs; a decision on a retired entry is refused (`recipe.lifecycle.retired`), and a `demote` or `retire` for a (recipe, version,
  use case) with no entry is refused (`recipe.lifecycle.no_entry`).
- **FR-013 No deletion**: No decision removes a table entry, a decision record or a recipe document; a request to do
  so is refused (`recipe.lifecycle.no_delete`).
- **FR-014 Decision record**: Each accepted decision writes one decision record (`mg.recipe.decision/1`, refused if
  the file exists) naming: decision kind, recipe id, version, use case, roles, resulting status and grade and label,
  the run folder listing sha256 and its index sha256, the recipe document sha256, the generator version, the evidence
  songs (manifest and MIDI sha256), the technical check results, pairs and rationale when present, caller map and
  migration when present, the reviewer and the decision date. The table is then replaced atomically; a failure after
  the record is written leaves the previous table unchanged and reports the orphan record path. The table's sha256 is
  read at the start and checked again just before the replace; a table changed by another writer in between refuses
  the decision (`recipe.lifecycle.table_changed`, the record is not written). Concurrent writers are otherwise not
  supported.
- **FR-015 Read-only status for the product**: The product reads the table without changing it: `midigenesis recipes
  status [--table FILE] [--use-case ID] [--json]` lists each entry with its status (or `stale`), grade and label
  (without `--table`, every built-in recipe reads "no decision"; no table ships with the product);
  `recipes list` is unchanged. Decisions and the caller audit are kit commands (`mg_evidence kit recipe-decide`,
  `mg_evidence kit recipe-callers`), so the product never writes the lifecycle.
- **FR-016 Offline and deterministic**: No command here calls a provider or opens a connection; the same inputs give
  byte-identical decision records, caller maps and tables (the decision date is an input, not the clock).
- **FR-017 Exit codes**: usage 2, I/O 3, parse 4, validation and refusal 5 (`recipe.lifecycle.*`), the MG-1044 path
  escape 7; each refusal prints `[code] field: message`.

### Key Entities

- **Lifecycle table** (`mg.recipe.lifecycle/1`): entries keyed by recipe id, version and use case.
- **Lifecycle entry**: roles, status, grade, recipe sha256, generator version, latest decision file and sha256.
- **Decision record** (`mg.recipe.decision/1`): one accepted decision with its evidence, checks, pairs, rationale,
  caller map and migration references.
- **Caller map** (`mg.recipe.callers/1`): the files under an audited folder that reference a recipe version.
- **Evidence run folder**: an MG-1044 kit run folder holding MG-1068 compose manifests and their MIDI files.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each of the five built-in recipes, a promotion from a run of three seeds yields an entry scoped to
  exactly the requested use case and roles, grade `technical`, a label stating it is not listening-validated, and no
  score field in the table, the record or the CLI output (AC02, AC04).
- **SC-002**: Each planted defect (changed file hash, missing terminal line, wrong recipe version in a manifest, stale
  document hash, note outside range, missing role, unpaired seed, empty rationale, retirement with an unmigrated
  caller, delete request, listening grade without listening evidence, score field) is refused with its own code and
  leaves the table byte-identical (AC04, AC05, AC06).
- **SC-003**: After a retirement, every caller listed in the caller map still resolves (directly or through the
  approved migration) and the retired recipe's document is still served by `recipes show` (AC05).
- **SC-004**: A version-change decision names every seed of the pair with both MIDI hashes and records the intended
  differences and limitations; recording failing evidence against a promoted entry leaves it `demoted` (AC06).
- **SC-006**: A decision over a run of 15 composed songs completes in under 5 seconds on the record machine, and a
  status listing in under 100 ms.
- **SC-005**: Repeating any decision on a fresh copy of the same inputs gives byte-identical records and tables.

## Assumptions

- The evidence songs are composed with MG-1068 `recipes compose --out --manifest` and collected under a kit run folder
  with an `index.csv`; a kit operation that composes recipes inside `kit run` is not required for this feature.
- The technical checks reuse the product's own MIDI reader through the kit integrity path; the independent oracle
  (`mg_oracle_recipe`, MG-1068) is used by tests to cross-check the same files.
- Listening evidence (MG-1045 blind packets) is not available to this feature; the `listening` grade stays reserved and
  refused until a later feature adds its reader.
- The lifecycle table for the built-in recipes starts empty (no decision recorded); any real promotion needs real
  evidence and is a reviewer's act, outside this feature's tests, which use temporary tables.
- Paths, ids and file formats follow MG-1068 (recipe ids, roles, manifests) and MG-1044 (run folder, index, attempts,
  path escape, no overwrite).
