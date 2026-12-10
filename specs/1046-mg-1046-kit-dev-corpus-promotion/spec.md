# Feature Specification: Kit dev corpus, regression check and promotion record (MG-1046)

**Feature Branch**: `round8/mg-1042-1110-expkit` (spec folder `specs/1046-mg-1046-kit-dev-corpus-promotion`)

**Created**: 2026-12-09

**Status**: Draft (pipelined: specify..analyze; implement waits for MG-1045 implement)

**Input**: User description: "MG-1046 (F46 KIT-06, group G10): versioned dev corpus of synthetic public briefs
(deterministic, offline, all attempts, unknown version fails), planted melody/groove boundary regression caught by an
independent diagnostic, promotion record mg.kit.promotion/1 with explicit evidence level, limits and version and no
universal score, corpus drift as a separate version and denominator with no tuning on withheld data; consumes F19
lifecycle (MG-1069 later). Acceptance R8F37-AC01, AC02, AC04, AC05."

Sources: round8-plan.md entry MG-1046; round8-master-plan.md 5.4 KIT-06 ("same dev set/seed/version comparisons,
actual regression and decision record, corpus drift, new definition timing and no unrelated build, no universal
score") and section 6 R8F37-AC01, AC02, AC04, AC05; F46 planning note 3.6 (record fields) and 3.7 (F19 seam: F19
owns a separate lifecycle table that references promotion record ids; F46 owns the record format and the writer).

## Clarifications

### Session 2026-12-09

- Q: How are the 12 briefs of `kit-dev` v1 split between dev and withheld? → A: 8 `dev`, 4 `withheld`, named in
  the corpus file; runs and regress reports use the `dev` split unless a definition names `withheld` with purpose
  `evaluation`.
- Q: What exactly do the two planted-defect diagnostics count? → A: `boundary_crossing` = notes on the melody-role
  track whose onset is in section k and whose end is after section k's end; `offgrid_at_boundary` = drum-role onsets
  in the first bar of a section whose tick is not a multiple of PPQ/4 (a sixteenth). Both come from note tuples and
  the section plan, not from the generator.
- Q: Which version does a promotion compare against? → A: The record names `base {id, version}`: the subject's last
  `promote` record if one is given with `--records DIR`, else the shipped baseline; a base that is not the last
  promoted version is refused (`evidence.kit.base_stale`).
- Q: Can a promotion record be changed after it is written? → A: No. Records are write-once (file name = sha256); a
  later decision writes a new record with `supersedes` naming the earlier record id.
- Q: Where does the exclusion list for brief texts live? → A: `resources/kit/corpus-exclusions.json` (artist and
  song names, matched case-insensitively as whole words); empty matches pass; the list is data, not code.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A versioned dev corpus runs the same way twice, offline (Priority: P1)

The kit ships a dev corpus: a versioned set of synthetic, public briefs written for the project (no copied music),
with its own id, version, brief list and sha256. A local baseline run over it (MG-1043 `kit plan` and `kit run` with a
native operation) gives byte-identical artifacts on a second run, records every attempt and makes no network
connection. A definition that names a corpus version the kit does not have is refused.

**Why this priority**: R8F37-AC01.

**Independent Test**: run the baseline definition on `dev-corpus` version 1 twice in mode `offline_development`;
compare `index.csv` and every artifact sha256; read the spy counts; plan with corpus version 9.

**Acceptance Scenarios**:

1. **Given** corpus `kit-dev` version 1 (12 briefs), **When** the baseline runs twice, **Then** both runs list 8 dev briefs x
   3 seeds = 24 attempts, every artifact sha256 is equal and real sends are 0.
2. **Given** a definition naming `kit-dev` version 9, **When** `kit plan` runs, **Then** it refuses with
   `evidence.kit.corpus_unknown` naming the id and version.
3. **Given** a corpus file whose content does not match its recorded sha256, **When** it is loaded, **Then** it is
   refused (`evidence.kit.corpus_hash`).

---

### User Story 2 - A planted regression is caught by an independent diagnostic (Priority: P1)

A planted defect in a candidate operation (a melody note crossing a section boundary into the next section, and a
drum hit shifted off the bar line at a section boundary) is compared with the baseline on the same corpus, seeds and
version. The comparison uses diagnostics that do not come from the candidate's own code (the independent checks of
MG-1045 and named event diagnostics), and the report states the found fault without any aesthetic claim.

**Why this priority**: R8F37-AC02 (independent fault detected; no automatic aesthetic claim).

**Independent Test**: a test-only operation version `planted_boundary/1` that wraps the baseline and applies the two
planted defects; compare; read the report.

**Acceptance Scenarios**:

1. **Given** baseline and `planted_boundary/1` on `kit-dev` v1, **When** `kit regress` runs, **Then** it reports
   `boundary_crossing` (melody) and `offgrid_at_boundary` (drums) with the affected briefs and counts, and the
   baseline has 0 of each.
2. **Given** the regression report, **When** it is read, **Then** it holds only diagnostic names, counts and briefs,
   and no field or sentence claims better or worse music.
3. **Given** baseline compared with itself, **When** `kit regress` runs, **Then** it reports 0 findings.

---

### User Story 3 - Promotion record with explicit evidence level (Priority: P1)

After a comparison, a reviewer writes a promotion decision for a strategy or recipe version. `kit promote` writes
`mg.kit.promotion/1` with the subject (kind, id, version), use case or role, corpus id and version, comparison ids
(definition and attempt ids), evidence level (`technical`, `owner_listening`, `study`), decision (`promote`,
`keep_experimental`, `demote`, `retire_candidate`), limits, next hypothesis, date and reviewer. The record has no
score field. A claim broader than the evidence level allows is refused.

**Why this priority**: R8F37-AC04 (evidence level, limits and version explicit; no unsupported broad claim); the F19
seam.

**Independent Test**: write a record for a planted comparison with evidence level `technical` and limited owner
feedback; try to promote with a scope wider than the evidence; try a record with a score field.

**Acceptance Scenarios**:

1. **Given** a completed comparison and reviewer input, **When** `kit promote` runs, **Then** the record holds every
   required field, references the comparison and corpus by id, version and sha256, and validates.
2. **Given** evidence level `technical` and a `use_case` of `all`, **When** `kit promote` runs with decision
   `promote`, **Then** it refuses (`evidence.kit.claim_too_broad`): `technical` promotes only for the roles and
   corpus named in the comparison.
3. **Given** an input record with a field `score` (or any field not in the schema), **When** it is validated,
   **Then** it is refused.
4. **Given** `owner_listening` evidence, **When** the record is written, **Then** it must cite a listening packet key
   sha256 (MG-1045) and the number of pairs judged, else it is refused.

---

### User Story 4 - Corpus drift is a new version with its own denominator (Priority: P2)

Changing the dev corpus (adding, removing or editing a brief) produces a new corpus version with its own sha256 and
brief count. A report never mixes versions: results of v1 and v2 are reported as separate rows with separate
denominators, and a change record lists what changed. Withheld briefs (a held-out split named in the corpus) are
never used by any tuning step: a definition whose purpose is `tuning` may not reference them.

**Why this priority**: R8F37-AC05.

**Independent Test**: create v2 from v1 by adding 2 briefs and editing 1; run `kit corpus diff`; build a report
over runs on both versions; plan a tuning definition on the withheld split.

**Acceptance Scenarios**:

1. **Given** v1 (12 briefs: 8 dev, 4 withheld) and v2 (14 briefs: 2 dev briefs added, 1 dev brief edited), **When** `kit corpus diff` runs, **Then** the change record
   lists 2 added and 1 edited brief by id with their sha256 values.
2. **Given** runs on v1 and v2, **When** `kit report` runs, **Then** it shows two groups whose denominators are each
   run's planned units (8 x 3 = 24 and 10 x 3 = 30) and never a combined row.
3. **Given** a definition with `purpose: tuning` that names the withheld split, **When** `kit plan` runs, **Then** it
   refuses (`evidence.kit.withheld_tuning`).
4. **Given** an edited brief that keeps its id but not its content, **When** the corpus is loaded under the old
   version, **Then** it is refused by the sha256 check.

### Edge Cases

- A corpus with zero briefs or more than 500 briefs is refused.
- A brief id duplicated within a corpus version is refused.
- A brief text that names an artist or copyrighted song title from the project's exclusion list is refused (no
  artist imitation, constitution).
- A promotion record for a subject version that never appeared in the cited comparison is refused.
- A `retire_candidate` decision must list known callers (may be empty with `callers_checked: true`); F19 decides the
  actual retirement.
- A regression comparison whose two runs used different corpus versions or seeds is refused
  (`evidence.kit.not_comparable`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The kit MUST ship dev corpus `kit-dev` version 1 (`mg.kit.corpus/1`: id, version, purpose `dev`,
  briefs with id, text and parameters, splits `dev` and `withheld`, sha256 over the canonical content) with 12
  synthetic briefs written for the project.
- **FR-002**: Loading a corpus MUST check its sha256, unique brief ids, brief count 1-500 and the exclusion list;
  a definition naming an unknown corpus id or version is refused (`evidence.kit.corpus_unknown`).
- **FR-003**: A baseline run over the corpus in `offline_development` MUST be deterministic (equal artifact sha256
  across two runs), list every attempt and show real sends 0.
- **FR-004**: `kit regress --base-run DIR --candidate-run DIR --out FILE` MUST refuse runs with different corpus
  version or seeds, apply the independent diagnostics (MG-1045 checks plus the event diagnostics
  `boundary_crossing` and `offgrid_at_boundary`), and report per diagnostic the counts and briefs for each run; the
  report has no quality or preference field. Counting units (research rulings 2026-12-10 section 21, a5 item 6b,
  spec ambiguity resolved without changing the counts): "Each diagnostic reports raw event counts in its named unit
  (`note`, `onset`, `artifact`) per arm, with the number of attempts scanned and the number of attempts with at least
  one finding; counts are detectors, not rates, and any rate uses attempts with a finding over planned attempts, never
  events over units; arms are never pooled." The exit-5 detector fires when any arm of the candidate has a finding.
- **FR-005**: A test-only operation `planted_boundary/1` MUST exist only in test builds' operation table (never in
  the shipped catalog).
- **FR-006**: `kit promote --input FILE --out FILE` MUST write `mg.kit.promotion/1` with: `subject {kind: strategy |
  recipe, id, version}`, `use_case` (role or use case list), `corpus {id, version, sha256}`, `comparisons [{definition
  id, sha256, attempt ids}]`, `evidence_level` (`technical` | `owner_listening` | `study`), `decision` (`promote` |
  `keep_experimental` | `demote` | `retire_candidate`), `limits` (non-empty text), `next_hypothesis`, `date`,
  `reviewer`, `base {id, version}`, optional `supersedes` (record id), `callers[]` and `callers_checked` for `retire_candidate` only, and no other field; records are write-once.
- **FR-007**: `kit promote` MUST refuse a claim broader than its evidence: `technical` may not name a use case outside
  the comparison's roles; `owner_listening` requires a packet key sha256 and judged pair count; `study` requires a
  study registration id; `promote` with `technical` evidence must list limits naming the corpus version.
- **FR-008**: Changing a corpus MUST produce a new version; `kit corpus diff --old FILE --new FILE` writes the change
  record (added, removed, edited ids with sha256).
- **FR-009**: `kit report --runs DIR... --out FILE` MUST group results by corpus id and version, give each group its
  own denominator, and never combine versions.
- **FR-010**: `kit plan` MUST refuse a definition with `purpose: tuning` that references the `withheld` split.
- **FR-011**: The promotion record MUST be readable by F19's lifecycle table by record id (the file name is the
  record's sha256); this feature writes no lifecycle state itself.
- **FR-012**: All commands MUST be Qt-free, network-free, deterministic; tests use the dev corpus and planted
  operations only.

- **FR-013**: `kit regress` diagnostics MUST follow the Clarifications definitions (melody-role notes crossing their
  section end; drum-role onsets off the sixteenth grid in a section's first bar).

### Key Entities

- **Corpus (`mg.kit.corpus/1`)**: id, version, purpose, briefs, splits, sha256.
- **Change record (`mg.kit.corpus_change/1`)**: old and new version, added/removed/edited ids.
- **Regression report (`mg.kit.regress/1`)**: per diagnostic counts and briefs for base and candidate.
- **Promotion record (`mg.kit.promotion/1`)**: fields of FR-006.
- **Grouped report (`mg.kit.report/1`)**: rows per corpus version with denominators.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** (R8F37-AC01): 2 of 2 baseline runs give equal sha256 for every artifact; real sends 0; unknown version
  refused.
- **SC-002** (R8F37-AC02): both planted defect kinds are reported with the right briefs; baseline 0; self-comparison
  0 findings; 0 preference fields in the report.
- **SC-003** (R8F37-AC04): the valid record validates; the too-broad claim, the score field and the uncited
  listening claim are refused (3 of 3).
- **SC-004** (R8F37-AC05): the change record lists 2 added and 1 edited; the report has 2 groups (24, 30 planned units)
  and no combined row; the withheld tuning definition is refused.

## Assumptions

- MG-1043 supplies plan/run and the operation registry; MG-1045 supplies the independent checks and the listening
  packet key; MG-1069 (F19-b) owns the lifecycle table and reads promotion records later.
- The 12 briefs are short structured descriptions (key, metre, tempo, section plan, role list) written for the
  project; their texts are public and carry no artist or song references.
- `boundary_crossing` and `offgrid_at_boundary` are small event diagnostics computed from note tuples and section
  boundaries; they are not quality metrics.

## Out of Scope

- Changing strategy or recipe lifecycle state (MG-1069); any study or listening collection; any universal score.
- Timing of a new definition and build impact measurement ("new definition timing and no unrelated build" of KIT-06):
  proven by MG-1042's data-only test (no relink); this feature cites it.
