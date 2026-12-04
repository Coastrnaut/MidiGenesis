# Feature Specification: Citation integrity check in the release

**Feature Branch**: `feat/mg-663-citation-integrity`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-663 (R6-086) Citation integrity check in the release. Why: theme T17 (Reproducible paper build and provenance); enables the experiments of theme T17. Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence. Behaviour: the release carries a recomputed, offline check that the paper's counted sources and cached copies are what its source register says. Basis: Stodden et al. 2016, doi:10.1126/science.aah6168; Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285. Acceptance: on fixtures a review with `verdict: partial` is not counted, a changed cached byte is reported as hash-mismatch, a manuscript DOI absent from the bibliography fails; on the real paper the recount equals the sources.json summary (366 counted links at the time of writing, or the current value with any difference listed); an absent PDF cache is reported `cache absent` (not a failure); tests named here pass. Failure: a counted link that fails the counting rule is counted, a hash mismatch passes, or the check opens a network connection."

## Context

The paper (docs/lab/paper/, owned by the research lead) claims a number of counted literature links per reason, a source
register (`sources.json`, `SOURCES.md`) with cached full-text copies identified by sha256, a bibliography
(`bibliography.bib`) and a manuscript (`manuscript.md`) that cites works by DOI and arXiv id. Persistent identifiers and
recorded hashes only support reproducibility if a reader can recompute them (Stodden et al. 2016,
doi:10.1126/science.aah6168; Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285). This feature adds an offline,
read-only citation integrity check, `python -I scripts/r6/paper/citation_integrity.py`, that recomputes those numbers
from the committed files and reports every disagreement. It never edits the paper and never opens a network
connection.

## Clarifications

### Session 2026-12-04

- Q: Import or copy the counting rule? → A: Import `countable` from docs/lab/paper/tools/integrate.py by path with importlib (single source); a parity test fails if its behaviour changes.
- Q: Run build_sources.py itself? → A: No: it writes into docs/lab/paper/; the check reimplements only its read-only offline hash comparison and never writes there.
- Q: OpenAlex or Crossref? → A: Neither: the check is offline; resolution data come from the resolution cache already in sources.json.
- Q: Disagreement with SOURCES.md? → A: Reported line by line for the research lead; the check does not edit the register.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Recount the counted links (Priority: P1)

The lead verifying evidence runs the check on the paper directory and gets the number of counted links recomputed from
the worker files (`lit/C##.json`) and the independent reviews (`lit/review-*.json`) with the paper's own counting rule,
compared with the summary recorded in `sources.json` and `SOURCES.md`.

**Why this priority**: The counted-link total is the paper's headline evidence number; a recount that silently counts a
link failing the rule would make every other check meaningless.

**Independent Test**: Run the check on a small synthetic paper fixture with known link verdicts and on the real paper;
compare the recount with the expected totals. Named test: `governance.r6_citations_recount`.

**Acceptance Scenarios**:

1. **Given** a fixture whose review gives one link `verdict: partial` (identity, locator and finding all "yes"),
   **When** the check runs, **Then** that link is not counted and appears in the report with use verdict `partial`.
2. **Given** a fixture whose recorded summary says one more counted link than the recount finds, **When** the check
   runs, **Then** the recount check is `fail`, the report lists the field, recorded value and recomputed value, and the
   overall `result.outcome` is `fail`.
3. **Given** a fixture link that satisfies the counting rule twice within one reason (the same work listed twice),
   **When** the check runs, **Then** it is counted once.
4. **Given** the real paper directory, **When** the check runs, **Then** the recomputed counted-link total and verdict
   tallies are reported next to the `sources.json` summary values and the `SOURCES.md` summary line; the
   recount check is `pass` when they are equal, otherwise every differing field is listed. The value at the time of
   writing of the brief (366) and the current recorded value are both shown, with the difference stated.
5. **Given** the paper's counting rule changes behaviour (a parity case table of review records with known
   countable/not-countable answers), **When** the parity test runs, **Then** it fails, so the check never drifts from
   the paper's single rule silently.

---

### User Story 2 - Verify the cached copies by hash (Priority: P1)

An experiment runner with the gitignored PDF cache present runs the check and learns whether every cached copy still has
the sha256 the source register records; without the cache (CI, fresh clone) the check still runs and says so.

**Why this priority**: Cached full texts are the evidence that a reviewer read the stated version; a mismatch that
passes would hide a changed or replaced source.

**Independent Test**: Run the check on a fixture cache directory with one byte changed in one file and on a missing
cache directory. Named test: `governance.r6_citations_cache_hashes`.

**Acceptance Scenarios**:

1. **Given** a fixture cache whose files match the recorded sha256, **When** the check runs, **Then** each record is
   `hash-verified` and the cache check is `pass`.
2. **Given** the same fixture with one byte changed in one cached file, **When** the check runs, **Then** that record is
   reported `hash-mismatch` with the recorded and recomputed sha256, the cache check is `fail` and `result.outcome` is
   `fail`.
3. **Given** no cache directory exists, **When** the check runs, **Then** the cache check is reported `cache absent`,
   it is not a failure, and the other checks still run and decide the outcome.
4. **Given** a cache directory that exists but lacks one recorded file, **When** the check runs, **Then** that record is
   reported `file absent` (listed, not a failure), and the other records are still hashed.

---

### User Story 3 - Resolve every manuscript identifier (Priority: P2)

The research lead receives, line by line, every DOI, arXiv id and citation key used in `manuscript.md` that does not
resolve to `bibliography.bib` and the source register, so the reference list can be fixed by the person who owns it.

**Why this priority**: Unresolvable identifiers break the persistent-identifier chain, but they are a reporting task
for the paper owner rather than a counting error.

**Independent Test**: Run the check on a fixture manuscript that cites one DOI absent from the fixture bibliography and
register. Named test: `governance.r6_citations_keys`.

**Acceptance Scenarios**:

1. **Given** a fixture manuscript citing a DOI that is in neither the bibliography nor the register, **When** the check
   runs, **Then** the identifier is reported `missing` with its manuscript line number, the keys check is `fail` and
   `result.outcome` is `fail`.
2. **Given** a fixture manuscript citing a DOI that is absent from the bibliography but present in the register as a
   compared system or as a contrary ("but see") or partial work, **When** the check runs, **Then** it is reported `exempt` with that
   reason and is not a failure.
3. **Given** a fixture manuscript citing a DOI present in the bibliography but absent from the register, **When** the
   check runs, **Then** it is reported `register-gap` and the keys check is `fail`.
4. **Given** a fixture manuscript citing a DOI that is in the register but not in the bibliography and whose register
   record is neither a compared system nor a contrary or partial work, **When** the check runs, **Then** it is reported
   `bib-gap` and the keys check is `fail`.
5. **Given** a fixture manuscript using a bracketed citation key (`[@key]`) not in the bibliography, **When** the check
   runs, **Then** the key is reported `missing` and the keys check is `fail`.
6. **Given** the real paper, **When** the check runs, **Then** every unresolved identifier is listed with its line
   number for the research lead and the paper files are byte-identical afterwards.

---

### User Story 4 - Offline, read-only release check (Priority: P1)

Anyone running the release check needs assurance that it neither contacts the network nor writes into the paper.

**Why this priority**: The constitution's offline default and the research-ownership rule for docs/lab/paper/ are hard
constraints; breaking either means not done.

**Independent Test**: Run the check with all socket connections made to raise; compare hashes of the paper files before
and after. Covered in each of the three named tests.

**Acceptance Scenarios**:

1. **Given** network connections are made to fail inside the test, **When** the check runs on fixtures and on the
   real paper, **Then** it completes with exit code 0 and no connection attempt is recorded.
2. **Given** the paper directory, **When** the check runs, **Then** every file under it has the same sha256 afterwards
   and the reports are written only to the chosen output directory.
3. **Given** a missing input file (for example no `sources.json`), **When** the check runs, **Then** it exits 3 (io)
   with a message naming the file; malformed JSON exits 4 (parse); a bad option exits 2 (usage).

### Edge Cases

- A review file names a link that no worker file lists: ignored for the recount, listed under `orphan reviews`.
- Later review rounds override earlier ones for the same reason and work (round numbers sorted numerically, as the
  paper's rule does).
- A link without any review is `unreviewed`, never counted.
- A link marked `supports` whose access is not `full_text` is `not_counted`.
- A register record with a cache file name but no recorded sha256 is `name-only`: listed, not hashed against anything.
- A DOI written with a trailing period, a `https://doi.org/` prefix or upper case is normalised before matching.
- An empty manuscript or one with no identifiers yields a keys check `pass` with 0 identifiers.
- A register cache file path that is absolute or climbs out of the cache directory (`..`) is never opened; the record
  is reported `file absent`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The check MUST recount, per reason and in total, the links of `lit/C##.json` that satisfy the paper's
  counting rule: an independent review with identity ok, locator checked, finding accurate and verdict `supports`, the
  link's access `full_text`, each work counted at most once per reason. The rule MUST be the one defined in the paper's
  own integration tool (single source, loaded from that file at run time), not a copy; a parity test over a fixed
  table of review records fails if that rule's behaviour changes.
- **FR-002**: The check MUST classify every link use as counted, not_counted, partial, rejected, unreviewed or contrary,
  with the same meaning as the source register, and compare totals and verdict tallies with the `sources.json`
  summary and the counted-links figure of `SOURCES.md`, listing every differing field with recorded and recomputed
  values.
- **FR-003**: The check MUST recompute the sha256 of every cached copy the register records (cache file and recorded
  sha256) found in the cache directory and report each as `hash-verified`, `hash-mismatch`, `file absent` or
  `name-only` (works without a cache file are counted as `not-cached`); a `hash-mismatch` MUST make the cache check
  fail.
- **FR-004**: When no cache directory exists, the cache check MUST report `cache absent` and MUST NOT fail.
- **FR-005**: The check MUST extract every DOI, arXiv id and bracketed citation key from `manuscript.md` with its line
  number and classify each as `ok` (in bibliography and register), `exempt` (register only, as a compared system or a
  contrary/partial work), `bib-gap` (register only, not exempt), `register-gap` (bibliography only) or `missing`
  (neither; for a citation key: not a bibliography key); `bib-gap`, `register-gap` and `missing` MUST make the keys
  check fail.
- **FR-006**: The check MUST write `citation-integrity.json` and `citation-integrity.md` to an output directory given
  on the command line (default under `out/`) and nowhere else; it MUST NOT write into docs/lab/paper/.
- **FR-007**: The check MUST make no network connection (zero outbound connections, 0 USD, no provider) and MUST NOT
  run the paper's source-register builder; it repeats only that builder's read-only hash comparison, and resolution
  data come only from the resolution cache already stored in `sources.json` (no OpenAlex, Crossref or arXiv lookup).
- **FR-008**: Exit codes MUST follow the round's exit-code table (R6-061): 0 the check ran (verdict in
  `result.outcome`, `pass` or `fail`), 1 internal error, 2 usage, 3 io, 4 parse; no new codes. The JSON report
  carries `result.outcome` and one status per check (`recount`, `cache_hashes`, `keys`).
- **FR-009**: Paper/register disagreements MUST be reported line by line for the research lead; the check never edits
  the register, the bibliography or the manuscript.
- **FR-010**: The fixture run MUST reproduce a committed golden report (`tests/r6/paper/citations/report-golden.json`)
  apart from run-specific fields (paths, time), so any change in counting behaviour shows as a diff.
- **FR-011**: The check MUST read no credential, key file or environment secret, and the report MUST contain only
  file paths (repository-relative where inside the repository, otherwise as given on the command line), sha256
  values, identifiers, counts and statuses.
- **FR-012**: Evidence of the test runs (command, exit code, log sha256, revision) MUST be stored under
  `.autonomy/evidence/MG-663/`, and one real-paper report MUST be committed under
  `docs/lab/engineering/rounds/round6/evidence-release/`.

### Key Entities

- **Link use**: one link or contrary entry of a reason in `lit/C##.json`, with its review and use verdict.
- **Register record**: one work in `sources.json` with cache file, recorded sha256, compared-system flag and uses.
- **Manuscript identifier**: a DOI, arXiv id or citation key found in `manuscript.md`, with line number and status.
- **Integrity report**: the JSON and Markdown output with the three check statuses, differences and the outcome.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the fixtures, 100% of planted defects are detected: the partial-verdict link is not counted, the
  changed byte gives `hash-mismatch`, the unlisted DOI gives `missing`, the register-gap DOI gives `register-gap`, the register-only DOI without exemption gives `bib-gap`.
- **SC-002**: On the real paper, the recomputed counted-link total equals the `sources.json` summary value, or each
  differing field is listed; the report states both the brief's 366 and the current recorded value.
- **SC-003**: 0 network connection attempts in every test run; 0 changed bytes under docs/lab/paper/.
- **SC-004**: Without a cache directory the check still exits 0 and reports `cache absent`.
- **SC-005**: The three named tests `governance.r6_citations_recount`, `governance.r6_citations_cache_hashes` and
  `governance.r6_citations_keys` pass in the Release test preset, and the check on the real paper finishes in under
  60 seconds.

## Assumptions

- The paper's counting rule lives in docs/lab/paper/tools/integrate.py; the check loads it read-only.
- The cache directory defaults to the gitignored docs/lab/pdf/ of the repository (the brief's "docs/pdf/"), with an
  option to point elsewhere.
- Resolution data (OpenAlex, arXiv) come only from what `sources.json` already records; nothing is looked up.
- The check is Python standard library only, run with `python -I`; it touches no product code, so the Qt-free core is
  unaffected.
- Out of scope: editing the paper or register, building the PDF cache, Debug builds, provider calls.
