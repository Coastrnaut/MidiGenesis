# Feature Specification: MG-1116 Citations check sources (F43-D2)

**Feature Branch**: `round8/specs-wave5` (Spec Kit through analyze; implement waits for the start condition)

**Created**: 2026-12-10

**Status**: Draft (pipelined: specify, clarify, plan, checklist, tasks, analyze; no implement, no converge yet)

**Input**: User description: "MG-1116 (F43-D2) Citations check sources. Source: round8-plan.md #### MG-1116 and count-record.md section 12 id D2. Scope: the citations check (scripts/experiments/citations.py, tests/r6/paper/citations/test_citations.py, governance.r6_citations_*) reads tools/integrate.py's counting rule, SOURCES.md, sources.json, bibliography.bib, evidence-register.json and the C##/review-*.json files; move the counting rule to its Round 8 C++ home (after the Round 8 C++ citations work, MG-1017) and repoint the check to the merged topic files (sources.md, assertionoutline.md) or pinned sources; SOURCES.md -> sources.md as a two-step git mv with its readers in the same change. Predecessor MG-1099. Start after the experiments end. Acceptance: governance.r6_citations_recount gives the same counted links before and after; integrate.py writes nothing before its 8 outputs merge; no reader of a deleted path remains; spec names the tests for each."

## Context

- The citations check (`scripts/experiments/citations.py`, its tests `tests/r6/paper/citations/test_citations.py`, CTest `governance.r6_citations_recount`, `governance.r6_citations_keys`, `governance.r6_citations_cache_hashes`, `governance.r6_citations_source_pins`) loads the paper's counting rule from `docs/lab/paper/tools/integrate.py` by path (its `main()` is guarded, so nothing is written) and reads `SOURCES.md`, `sources.json`, `bibliography.bib`, `evidence-register.json`, `evidence/literature/C##.json` and `review-*.json` under `docs/lab/paper/`.
- Research's merge map (research/paper e34ec8af3, MG-1121) merges these paper files into topic files: `sources.md` (from `SOURCES.md` and the source lists) and `assertionoutline.md` (claims, reasons, evidence). The paper merge (MG-1121) cannot remove the files this check reads until the check reads something else.
- The plan entry speaks of `integrate.py`'s "8 outputs". Read at the design base, its `main()` opens 10 paths for writing (relative to the paper folder): `redteam-register.md`, `redteam-register.json`, `evidence-register.json`, `claim-evidence-matrix.csv`, `bibliography.bib`, `search-log.jsonl`, `screening.csv`, `counterarguments.md`, `assertionoutline.md`, `validation-report.md`. The guard of FR-005 covers all 10 (the larger set), because running it would overwrite `assertionoutline.md`, which the owner said must not be lost. All are research-owned paper files.
- The Round 8 C++ citations work (MG-1017, native offline `mg_evidence sources check`) is the counting rule's new home; this feature starts after it.
- Owner answer 2 (2026-12-10 09:26 EST, verbatim): "researches merge plan, but dont lose the assertion outline".

## Clarifications

### Session 2026-12-10

Autonomous run (CLAUDE.md "never stop a run to ask"): each question was answered with the recommended option as a reversible agent decision, reported to the lead in the hand-back.

- Q: Which counts must match before and after? → A: All the recount reports today: counted links per reason and in total, the provenance-gated count (the rule including recorded source for revision 3 and later), and the agreement with the `sources.json` summary and the `SOURCES.md`/`sources.md` summary line.
- Q: Does this feature delete `docs/lab/paper/tools/integrate.py`? → A: No. It removes every reader of it; the file's fate belongs to research's merge map (MG-1121).
- Q: What happens to the recount in `scripts/experiments/citations.py`? → A: CTest `governance.r6_citations_recount` is switched to the C++ `mg_evidence sources` recount once parity holds; the Python `recount` subcommand then becomes a thin call to it (or is removed with the Round 8 C++ move), and nothing in it loads `integrate.py`.
- Q: Is the `SOURCES.md` -> `sources.md` rename done here even before research merges its content? → A: Yes, byte-unchanged, because research's map names `sources.md` as the target and the rename only changes readers; research is told in the hand-back, and the content merge stays research's (MG-1121).
- Q: How is the Python rule's result recorded as the parity baseline without running research code later? → A: Once, on the base commit, the current check's recount output (per reason, totals, provenance-gated count) is saved as a fixture under `tests/r6/paper/citations/` with the base SHA in its header; the parity test compares the C++ rule against that fixture.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Same counted links from the new sources (Priority: P1)

Research and the reviewers need the citations check to keep giving the same counted-link figure after the paper files it reads are merged, so the paper's citation claims stay verified.

**Why this priority**: the recount is a governance check on the paper's numbers; a silent change would break the claim.

**Independent Test**: run the recount before (old sources, Python rule) and after (new sources, C++ rule) on the same commit content and compare the counted links per reason and the total.

**Acceptance Scenarios**:

1. **Given** the base commit, **When** the recount runs with the old sources, **Then** it records the counted links (total and per reason) as the baseline.
2. **Given** the change's commit, **When** `governance.r6_citations_recount` runs against the merged topic files or pinned sources with the C++ rule, **Then** the counted links (total and per reason) equal the baseline exactly.

---

### User Story 2 - Counting rule has one home (Priority: P1)

Engineering needs the counting rule in maintained C++, so the check no longer imports a research script by path.

**Independent Test**: the check runs with no Python import of `integrate.py`; the C++ rule gives the baseline on the base commit's inputs.

**Acceptance Scenarios**:

1. **Given** the base commit's literature JSON, **When** the C++ rule counts it, **Then** the result equals the Python rule's result for every reason.
2. **Given** the change's commit, **When** the tree is searched for readers of `docs/lab/paper/tools/integrate.py`, **Then** none remains in tests, tools, scripts, cmake or CI.

---

### User Story 3 - SOURCES.md becomes sources.md safely (Priority: P2)

Research's map renames `SOURCES.md` to `sources.md`; on Windows a case-only rename needs two steps, and every reader must follow in the same change.

**Independent Test**: after the change, `sources.md` exists with the same bytes as the old `SOURCES.md` (or research's merged text), no reader names `SOURCES.md`, and the check passes.

**Acceptance Scenarios**:

1. **Given** the rename, **When** it is committed, **Then** it is two `git mv` steps (to a temporary name, then to `sources.md`) and all readers change in the same commit range of one change.
2. **Given** the change's commit, **When** readers of `docs/lab/paper/SOURCES.md` are searched (case-sensitive), **Then** none remains.

---

### User Story 4 - integrate.py writes nothing early (Priority: P2)

Research needs its paper files untouched until it merges the files `integrate.py` writes itself: no part of this change may run `integrate.py`'s writer.

**Independent Test**: during the change and its tests, none of the 10 paths `integrate.py` writes is created or modified.

**Acceptance Scenarios**:

1. **Given** the check and its tests run, **When** the 10 written paths' hashes are compared before and after, **Then** they are unchanged.

### Edge Cases

- A test fixture copy of `SOURCES.md` under `tests/` (for example `tests/r6/paper/citations/fixtures/paper/SOURCES.md`, `tests/evidence/sources/fixtures/*/SOURCES.md`): test inputs; they are renamed only if the check's new reader expects `sources.md`, in the same change, and their bytes stay the same.
- The merged topic file is not yet on main when this feature starts: the check reads the old sources by pinned commit and sha256 (git objects) instead; the topic-file reader follows when MG-1121 lands.
- Research's map changes the counted-link figure on purpose (new sources): that is research's change, recorded by research; this feature proves only equality on the same content.
- A disagreement between the C++ rule and the Python rule on any reason: the feature does not land; the difference is reported to research with the reason id.
- The check is research-relevant: its output wording does not change unless research agrees.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The paper's counting rule MUST be implemented in C++ in the MG-1017 `mg_evidence sources` home and give, on the base commit's literature JSON, the same counted links per reason and in total as `integrate.py`'s `countable` rule.
- **FR-002**: The citations check MUST read the merged topic files (`sources.md`, `assertionoutline.md`) when they exist, or else the old sources by pinned commit and sha256 from git objects; it MUST NOT read `docs/lab/paper/tools/integrate.py`.
- **FR-003**: `governance.r6_citations_recount` MUST give the same counted links (total and per reason), the same provenance-gated count and the same summary agreement before and after the change on the same content.
- **FR-004**: `SOURCES.md` -> `sources.md` MUST be done as two `git mv` steps with every reader changed in the same change.
- **FR-005**: No step of this change or its tests MAY run `integrate.py`'s `main()` or write any of the 10 paths it writes (Context), `assertionoutline.md` included; their bytes stay unchanged until research merges them.
- **FR-010**: The check, the rule and their tests MUST run offline (no network connection) and read the paper only (never `out/` or the sealed holdout).
- **FR-006**: After the change, no reader (tests, tools, scripts, cmake, CI) of a deleted or renamed path MAY remain.
- **FR-007**: The other citations checks (`governance.r6_citations_keys`, `_cache_hashes`, `_source_pins`) MUST pass unchanged on the change's commit.
- **FR-008**: The feature MUST NOT edit research-owned paper text beyond the rename; research performs merges (MG-1121).
- **FR-009**: The spec and tasks MUST name the test for each acceptance item (test map below).

### Test map

| Acceptance item | Test |
|---|---|
| Same counted links before and after (SC-001) | `governance.r6_citations_recount` on the change's commit, compared with the baseline recorded from the base commit |
| C++ rule equals the Python rule (SC-002) | new CTest `governance.r8_citations_rule_parity` (C++ rule vs recorded Python results on the base commit's literature JSON and on the planted fixtures under `tests/r6/paper/citations/fixtures/`) |
| `integrate.py` writes nothing (SC-003) | `governance.r8_citations_rule_parity` hashes the 10 written paths before and after the run |
| No reader of a deleted path (SC-004) | new CTest `governance.r8_citations_readers` (no hit of `tools/integrate.py` or `SOURCES.md` paths in tests, tools, scripts, cmake, .github) |
| Other citation checks unchanged (SC-005) | `governance.r6_citations_keys`, `governance.r6_citations_cache_hashes`, `governance.r6_citations_source_pins` |

### Key Entities

- **Counting rule**: decides which literature links count per reason; old home `integrate.py`, new home C++.
- **Baseline**: counted links per reason and total on the base commit.
- **Source pin**: commit and sha256 of an old source file read from git objects.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Counted links: 0 difference (total and per reason) before and after.
- **SC-002**: C++ rule vs Python rule: 0 differences on the base literature JSON and on every planted fixture.
- **SC-003**: The 10 paths `integrate.py` writes: 0 bytes changed by this feature.
- **SC-004**: 0 readers of `tools/integrate.py` or `SOURCES.md` remain.
- **SC-005**: The other three citation checks pass.

## Assumptions

- MG-1017 (native `mg_evidence sources check`) is recorded before implement; it is a start condition (soft predecessor) beside MG-1099.
- Research's merge map names `sources.md` and `assertionoutline.md` as the targets; if research changes the names, this feature follows by a wording note.
- The citations Python (`scripts/experiments/citations.py`) is kept until the parity proof passes, then reduced or retired under the Round 8 C++ move (not here).
- Ledger binding and status for Round 8 ids live on `round8/integ`; this spec edits no ledger.
