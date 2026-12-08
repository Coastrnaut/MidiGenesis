# Feature Specification: `studio corpus census/read/taxonomy/holdout-verify` and the attribute sidecars

**Feature Branch**: `feat/mg-913-916-corpus-runner-build` (spec directory `913-mg-913-studio-corpus-census-and-read`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: MG-913, Round 7 group G6 (corpus, runner checks and build record), engineering amendment `round7pre1206`
(owner 2026-12-06: "change of plans, i want to execute all of round 7 before running the freeze and experiments";
"Yes, amend both", CLAUDE.md e912ef9cf). Plan: docs/lab/engineering/rounds/round7/round7-plan.md section 6 (G6),
conditions (b) "holdout never opened (synthetic seal stand-in)" and (d). The recorded-plan corpus loader
(scripts/experiments/corpus.py, MG-664, MG-739, MG-776) is the single reader of the recorded LLM data in Round 6. This
feature gives the studio the same loader, census, record listing, attribute sidecar check, MGL diagnostic taxonomy and
holdout seal verification, so the migration waves (M5, M6, M7) can make the experiment scripts short lists of steps.
corpus.py stays in place until MG-965 removes it; holdout unseal stays in corpus.py (it runs only after MG-769).

## Clarifications

### Session 2026-12-07

Autonomous run: each question answered with the recommended default; nothing asked.

- Q: How does holdout-verify learn whether the unseal record is committed after the evidence-build commit, given that
  studio commands launch no processes? → A: Only once an unseal record exists, it runs three read-only git queries with
  fixed arguments and no shell (`log --diff-filter=A`, `status --porcelain`, `merge-base --is-ancestor`) through the
  platform program runner on `--root`; this is the one declared process launch of the corpus group, listed in its
  catalog row; git absent or failing gives exit 3 (FR-007, Edge Cases).
- Q: What shape does `corpus read` print? → A: schema `mg.corpus.records/1`, count and records (each record exactly the
  corpus.py record object, sorted keys), filtered by `--kind` and `--source` together when both are given (FR-004).
- Q: Which text format do `--out`, `--json-out` and `--md` produce? → A: The corpus.py file formats byte for
  byte (indent 1, UTF-8 unescaped, LF, final newline; `corpus attributes` is check-only, so the source list is never rewritten),
  while the envelope printed on stdout stays canonical studio JSON (FR-003, FR-005, FR-006).
- Q: How are rounded ratios (share_lower, share_upper, removal_rate) computed? → A: As Python round(x, 6) on the same
  double (round-half-even on the binary value), printed as the shortest round-trip number, so the JSON values compare
  equal (FR-003, FR-006).
- Q: How large an input must the commands handle? → A: The recorded corpus as it is (under 5,000 records, under 2,000
  files); the census over the recorded development sources finishes in under 60 seconds on the Release build (SC-006).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Census and records of the recorded corpus (Priority: P1)

A migrated experiment script (E13, E56, E58 and the other recorded-data entries) needs the deduplicated records of the
recorded LLM sources and the source census exactly as corpus.py gives them, by calling one studio command.

**Why this priority**: every recorded-data migration reads these records; the census is the committed record of what
the corpus holds (docs/lab/engineering/rounds/round6/results/corpus-census.json).

**Independent Test**: run the census on a planted root and on the recorded development sources of a full checkout, and
compare with corpus.py census on the same root.

**Acceptance Scenarios**:

1. **Given** a root whose listed sources all exist, **When** `studio corpus census --root R` runs, **Then** the result
   equals the document `corpus.py census` writes for R, key for key (sources with file counts and files_sha256,
   metadata files, record tallies, accepted plans, hash mismatches, grades, A4 sharing, offline report cells, output
   caps, unlisted recorded folders, prompt checks and sidecar pins).
2. **Given** a source listing the same identity twice with equal raw fields, **When** the census runs, **Then** the
   later copy is counted in duplicates_collapsed and named in the record's duplicate_files.
3. **Given** two copies of one identity whose raw fields differ, **When** the census runs, **Then** it refuses with the
   corpus.py message naming the identity, the differing fields and both files, and nothing is printed as a result.
4. **Given** `--check FILE` with the committed census, **When** the census equals it byte for byte, **Then** outcome is
   `equal`; otherwise outcome is `differs` with the differing top-level keys.
5. **Given** `studio corpus read --root R --kind cell`, **When** it runs, **Then** the records equal the lines of
   `corpus.py records --kind cell`, in the same order; with `--source ID` only that source's records are listed.

---

### User Story 2 - MGL diagnostic taxonomy with its redaction guard (Priority: P1)

The MG-739 taxonomy counts the MGL diagnostic codes of the recorded attempts by turn and provider, without ever
copying message, plan, prompt or reply text, and refuses when a read field holds an unredacted canary.

**Why this priority**: it feeds the fix ranking and its redaction guard is a privacy rule.

**Independent Test**: build the MG-739 planted fixture root, run the taxonomy and compare with corpus.py taxonomy; plant
a canary and see the refusal.

**Acceptance Scenarios**:

1. **Given** the planted taxonomy root, **When** `studio corpus taxonomy --root R` runs, **Then** the document equals
   `corpus.py taxonomy` on R (codes, unregistered, families, records by class, source, grade and provider, inputs).
2. **Given** `--json-out OUT --md OUT2`, **When** it runs, **Then** both files are byte-identical to corpus.py's; with
   `--check` the outcome is `equal` or `differs` naming the differing files.
3. **Given** a read field that holds `MG739-CANARY-UNREDACTED` or `sk-ant-`, **When** the taxonomy runs, **Then** it
   refuses naming only the record and field, never the text, and writes nothing.

---

### User Story 3 - Holdout seal verification on the seal record only (Priority: P1)

The holdout verification (MG-776) checks the seal record in tests/fixtures/r6/holdout (sealed.sha256 and, after the
unseal, unseal.json and the unsealed copies) and reports one verdict.

**Why this priority**: E43 and E63 read the holdout through this verdict; the holdout itself must never be opened.

**Independent Test**: on a synthetic stand-in seal in a planted git root, each planted state gives the corpus.py
verdict.

**Acceptance Scenarios**:

1. **Given** a planted root with only sealed.sha256, **When** `studio corpus holdout-verify --root R` runs, **Then**
   outcome is `sealed` with the file count and set hash.
2. **Given** an extra file next to the hash file before an unseal record, **Then** outcome is
   `holdout_files_unexpected` listing it.
3. **Given** a planted unseal of the stand-in (copies, unseal.json, committed after the evidence-build commit),
   **Then** outcome is `verified`; a missing copy gives `holdout_files_missing`, a changed copy
   `holdout_hash_mismatch`, an uncommitted record `unseal_not_committed`, a record naming another source commit
   `unseal_not_after_freeze`, each with the corpus.py problem list and not_estimable field.
4. **Given** a malformed hash file (bad line, unsorted, wrong set hash, CR bytes), **Then** it exits 5; an unreadable
   hash file exits 3.

---

### User Story 4 - Frozen attribute sidecars (Priority: P2)

The prompt and holdout attribute sidecars (rule r6-attr-1) are frozen before scoring; a check proves they equal their
regeneration and their pins in corpus_sources.json.

**Why this priority**: the sidecars are already frozen; the check guards them, and E44 and E63 read their rows.

**Independent Test**: on a planted root with the tuning and holdout prompt files, the check and the rows equal
corpus.py attributes.

**Acceptance Scenarios**:

1. **Given** the repository's sidecars, **When** `studio corpus attributes --root R` runs, **Then** outcome is `equal`
   and the result lists both sidecars with their regenerated rows.
2. **Given** a sidecar with one changed byte, **Then** outcome is `differs` with the corpus.py reasons (regeneration
   and pin).
3. **Given** `--write`, **Then** the command refuses with a usage error (exit 2): the sidecars are frozen before
   scoring and only corpus.py (kept until MG-965) may rewrite them, so the studio port is check-only.

### Edge Cases

- A listed source path that does not exist, an unknown kind, a duplicated source id or a wrong schema: refused with
  the corpus.py reason (exit 5).
- A recorded empty model id: reported as null, labelled `unrecorded-model`, never invented.
- A stage file that is not JSON: status `mgl_text` when it starts with `MGL `, else `text`.
- A wire result.json that names a call the wire file does not record: refused as a conflicting duplicate.
- The recorded sources live in the local-only .autonomy/evidence; on a checkout without them the census over the
  recorded sources is skipped with a stated reason, and planted-root tests still run.
- holdout-verify on a root whose git is unavailable after an unseal record exists: exit 3 (the verdict needs the
  commit facts); before an unseal record no git query is made.
- `--root` pointing at or into out/r6-holdout or the holdout backup: refused (exit 7) before anything is read.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST offer `corpus census`, `corpus read`, `corpus attributes`, `corpus taxonomy` and
  `corpus holdout-verify` on both hosts (midigenesis_ws and the Qt-free midigenesis_studio_core), each with the
  mg.studio.cli/1 envelope, the one exit-code table, a closed parameter schema, an output schema and catalog examples;
  they open no song.
- **FR-002**: The loader MUST read only the sources listed in the source list (default
  `scripts/experiments/corpus_sources.json` under `--root`, override `--sources`), in list order, with the corpus.py
  readers for the six kinds (mg286_run, mg286_report, run_meta, wire_tree, mg642_song, client_session), the same
  record fields, grades, unbindable reasons, labels, duplicate handling and A4 plan sharing.
- **FR-003**: `corpus census` MUST give the corpus.py census document (schema midigenesis.r6.corpus_census.v1) as the
  result (equal means JSON-value equality key for key); `--out FILE` writes the corpus.py census text byte-identically;
  `--check FILE` reports outcome `equal` (byte equality with the LF-normalised file) or `differs` (with the differing
  top-level keys) and exits 0; `--check` together with `--out` is a usage error (exit 2).
- **FR-004**: `corpus read` MUST print schema `mg.corpus.records/1`, count and the records (all, or filtered by
  `--kind K` and/or `--source ID`) in corpus.py record order (ascending by identity string, byte order) with the
  corpus.py record fields.
- **FR-005**: `corpus attributes` MUST regenerate both sidecars by rule r6-attr-1, report outcome `equal` or `differs`
  with the corpus.py reasons and the regenerated rows; it is check-only (no write option: the sidecars are frozen).
- **FR-006**: `corpus taxonomy` MUST give the corpus.py taxonomy document (schema midigenesis.r6.mgl_error_taxonomy.v1)
  and markdown, with `--registry`, `--p1 FILE|none`, `--json-out` (the studio `--json` stays the envelope flag), `--md` and `--check`; the redaction guard MUST refuse a
  canary in any read field, naming record and field only.
- **FR-007**: `corpus holdout-verify` MUST give the corpus.py holdout_check document (schema
  midigenesis.r6.holdout_check.v1) with the same outcomes and problem lists, reading only tests/fixtures/r6/holdout,
  the evidence-build record and, after an unseal record exists, the git history of the unseal record through three
  read-only git queries (the corpus group's one declared process launch).
- **FR-008**: No corpus command MUST open, list, copy or hash out/r6-holdout or the holdout backup: a root, sources
  file or source path naming either is refused before any read.
- **FR-009**: The loading, census, sidecar, taxonomy and seal logic MUST live in Qt-free mg_core; the studio commands
  only parse options, call it and print.
- **FR-010**: Errors MUST map to the studio table: usage 2, unreadable file 3, invalid JSON 4, a loader refusal
  (unknown source, conflicting duplicate, wrong schema), an unredacted canary or a malformed seal record 5, a refused
  root or an existing output without `--overwrite` 7.
- **FR-015**: Files written with `--out`, `--json-out` or `--md` MUST use the corpus.py text formats byte for
  byte; rounded ratios MUST equal Python round(x, 6) on the same double.
- **FR-016**: No command MUST copy reply, prompt, plan or message text of a recorded attempt into its output; records
  carry identities, hashes, counts and status values only, as corpus.py records do.
- **FR-017**: Each moved corpus.py function MUST get a row proposal for docs/lab/round6/experiments-path-map.md (old
  path, new command, evidence) in the feature's equivalence log, for research to apply (condition 2).
- **FR-011**: Output MUST be canonical JSON with repository-relative paths and sha256 values only: no absolute path,
  clock, host or random draw.
- **FR-012**: A governance check `governance.r7_corpus_single_reader` MUST fail when any code file outside the allowed
  readers (corpus.py, the mg_core corpus sources and the check itself) names corpus_sources.json or the recorded
  evidence folder; it MUST be proven to fail on a planted second reader.
- **FR-013**: Equivalence with corpus.py MUST be shown on D, S and P inputs (hand-built and planted roots, the MG-739
  and MG-776 stand-ins) and, for the recorded LLM data, only as I-intermediates (census and taxonomy counts already
  committed); never the holdout, its backup or the sealed briefs.
- **FR-014**: The catalog page, studio action audit and generated Python client api block MUST be regenerated through
  their generators; corpus.py MUST stay unchanged.

### Key Entities

- **Source list**: schema, ordered sources (id, kind, path, provider, date), scan roots, prompt sets, frozen pins,
  default output caps.
- **Record**: one deduplicated cell, call, stage or session with provider, model, label, arm, prompt, seed, status,
  hashes, token counts, grade and reason.
- **Census**: per-source file hashes and tallies, grades, accepted plans, output caps and prompt checks.
- **Taxonomy**: per-code first and repair counts by provider, removal counts, families, record classes.
- **Seal record**: sealed.sha256 lines and set hash, unseal.json, evidence-build source commit, verdict.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted corpus roots and on the recorded development sources, the census equals corpus.py's for
  100% of keys, duplicates and conflicts included.
- **SC-002**: The taxonomy JSON and markdown and the sidecar check equal corpus.py's on the planted roots and the
  repository's sidecars.
- **SC-003**: All six holdout verdicts and both malformed-record exits equal corpus.py's on the synthetic stand-in.
- **SC-004**: The governance check fails on a planted second reader and passes on the repository.
- **SC-005**: `ctest -R "^(core\.r7_corpus|cli\.r7_corpus|governance\.r7_corpus_single_reader|core\.r7_corpus_taxonomy|cli\.r7_corpus_holdout_verify)$"`
  passes on the Release build; a test asserts no path under out/r6-holdout is named by any test input or touched.
- **SC-006**: The census over the recorded development sources finishes in under 60 seconds on the Release build.

## Assumptions

- The Python oracle (corpus.py) runs once from a scratch script on the planted roots to produce pinned expected
  outputs; the script, the inputs by class (D, S, P, I) and the per-field verdicts are recorded in
  specs/913-mg-913-studio-corpus-census-and-read/equivalence.md and the script is not committed.
- The planted roots reuse the shapes of tests/r6/corpus/test_corpus_loader.py, tests/r6/mgl/taxonomy/fixture.py and
  tests/r6/holdout/standin.py, committed as small fixture trees or built by the CLI test.
- Defaults are relative to `--root` (default the current directory), where corpus.py defaulted to its own repository;
  with `--root` at the repository the two agree.
- Holdout unseal, the removal of corpus.py and the re-pointing of experiment scripts are out of scope.
