# Implementation Plan: Citation integrity check in the release

**Branch**: `feat/mg-663-citation-integrity` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/663-mg-663-citation-integrity-check-in-the-release/spec.md`

## Summary

MG-663 (R6-086) adds `scripts/r6/paper/citation_integrity.py`, an offline, read-only check of the paper's sources. It
(1) recounts counted links per reason from `docs/lab/paper/lit/C##.json` and `lit/review-*.json` with the counting rule
`countable` loaded by path from `docs/lab/paper/tools/integrate.py` (importlib, single source) and compares the totals
with the `sources.json` summary and the `SOURCES.md` summary line; (2) recomputes the sha256 of cached PDFs in the
gitignored cache directory against each register record's recorded hash, as `tools/build_sources.py --offline` does,
without running that tool; (3) checks that every DOI, arXiv id and citation key in `manuscript.md` resolves to
`bibliography.bib` and `sources.json`. It writes `citation-integrity.json` and `citation-integrity.md` to an output
directory (default `out/r6/paper/citation-integrity/`; the committed real-paper evidence copy goes to
`docs/lab/engineering/rounds/round6/evidence-release/`). Three ctests guard it.

## Technical Context

**Language/Version**: Python 3 (standard library only), always run with `python -I`

**Primary Dependencies**: none beyond the standard library; the counting rule is loaded from
`docs/lab/paper/tools/integrate.py` (itself stdlib-only, import has no side effects: `main()` is guarded)

**Storage**: files only (JSON/Markdown inputs read-only; two report files written to the output directory)

**Testing**: `unittest` driven by one test script with three groups, registered as ctests
`governance.r6_citations_recount`, `governance.r6_citations_cache_hashes`, `governance.r6_citations_keys`

**Target Platform**: Windows x64 developer machines and the `windows-ci` runner (no PDF cache there)

**Project Type**: CLI script (research-provenance tooling), no product code

**Performance Goals**: real paper (about 612 register records, about 900 link uses, about 2,300 manuscript lines)
checked in under 60 s; with the 853-file cache present the hashing dominates

**Constraints**: zero outbound connections; never writes under `docs/lab/paper/`; never runs `build_sources.py` or
`integrate.py main()`; no credentials read; exit codes from the R6-061 table only

**Scale/Scope**: one script (~400 lines), one test script, small synthetic fixtures

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: no build change; the only CMake edit is one `include()` of the feature's `.cmake` test registration file from `tests/governance/CMakeLists.txt` (per-area list). |
| II Local-first, offline, deterministic core | Pass: no network module imported; tests patch sockets to fail and assert zero attempts; output sorted and deterministic for the same inputs. mg_core untouched (Qt-free). |
| III Modular, safe optional integrations | Pass: no provider, no remote service; resolution data only from `sources.json`'s stored cache. |
| IV Verified MIDI correctness | Not applicable (no MIDI). |
| V Test-first, evidence-backed | Pass: the three named tests are written first and fail before the script exists; evidence under `.autonomy/evidence/MG-663/`. |
| VI Honest, measurable quality | Pass: differences are reported, never hidden; the brief's 366 and the current recorded value are both shown. |
| VII Provenance, privacy, licence | Pass: improves citation provenance; the report holds file paths, hashes and identifiers only; MIT licence unchanged. |

Post-design re-check: unchanged, all pass.

## Design

### Command line

`python -I scripts/r6/paper/citation_integrity.py [--paper-dir DIR] [--pdf-dir DIR ...] [--rule-file FILE]
[--out-dir DIR] [--reference-counted N] [--json]` (contract: [contracts/cli.md](contracts/cli.md)).

- `--paper-dir`: default `<repo>/docs/lab/paper`.
- `--pdf-dir`: repeatable; default search list `<repo>/docs/lab/pdf`, `<repo>/docs/pdf` (the brief's name). The first
  existing directory is used; none existing gives `cache absent`.
- `--rule-file`: default `<repo>/docs/lab/paper/tools/integrate.py`, independent of `--paper-dir`, so fixture runs use
  the real rule.
- `--reference-counted`: the brief's value at the time of writing, default 366; reported next to the current recorded
  value with the difference (informational, never decides the outcome).
- `--out-dir`: default `<repo>/out/r6/paper/citation-integrity`; refused (exit 2) when it lies inside the paper dir.
- `--json`: also print the JSON report on stdout. A one-line summary
  `citation-integrity: <outcome> recount <s> cache_hashes <s> keys <s>` always goes to stdout.

### Recount (FR-001, FR-002)

Load `integrate.py` with `importlib.util.spec_from_file_location` under a private module name; use its `countable`,
`norm_key` and `review_order`. Reviews: `lit/review-*.json` sorted by `review_order`, later entries override earlier ones
per `(reason, norm_key(work_key))` (same as `integrate.load_reviews`, reimplemented because that function globs relative
to the working directory). For each `lit/C01..C20.json`, each reason, each link: counted when
`countable(review) and access == "full_text" and key not yet counted in this reason`; otherwise the use verdict follows
`build_sources.load_links` (unreviewed, rejected, partial for `partial`/`weak`, not_counted for `supports` failing
another check, else the raw verdict). Contrary entries with a work key are `contrary`. Compared fields:
`links_total`, `contrary_entries`, `counted_links`, every `verdicts.<v>` key (union of both sides) against
`sources.json` `summary`, and the counted-links figure parsed from the `SOURCES.md` line
`counted links: N`. Informational only: the provenance-gated count (`integrate.py` additionally requires a recorded
source and cache hash for revision >= 3 links) next to `evidence-register.json` `verifiedLinks` when present; review
entries matching no link are listed as `orphan_reviews`. Per-reason counts are in the JSON. Status `pass` when all
compared fields agree, else `fail` with one difference line per field.

### Cache hashes (FR-003, FR-004)

For each `sources.json` work with `cache_file`: recorded hashes = `cache_sha256_all` (fall back to `[cache_sha256]`
when `cache_status` is `hash-verified`). No recorded hash: `name-only`. Cache directory missing: whole check
`cache absent` (status `absent`, not a failure). File missing in an existing directory: `file absent` (listed, not a
failure). Otherwise sha256 in 1 MiB chunks: in the recorded set = `hash-verified`, else `hash-mismatch` (fail) with
recorded and recomputed hash. Works without `cache_file` are counted as `not-cached`. `cache_file` paths are confined to
the cache directory (`..` or absolute paths are reported `file absent`, never opened outside).

### Keys (FR-005)

Scan `manuscript.md` line by line: DOIs (`doi:10.x/...`, `https://doi.org/10.x/...`), arXiv ids
(`arXiv:NNNN.NNNNN[vN]`, old-style `archive/NNNNNNN`), citation keys (`[@key]`, `@key` inside a bracketed group,
`\cite{a,b}`). Normalise (lower case, strip `doi:`/URL prefix, trailing `.,;:)]>*` and backticks, arXiv version
suffix). Bibliography index: `doi`, `eprint`, `10.48550/arxiv.<id>` DOIs mapped to arXiv ids, and entry keys.
Register index: `doi`, `arxiv` and `doi:`/`arxiv:` work keys. Status per identifier: `ok` (both), `exempt` (register
only and the record is a compared system or has a `contrary`/`partial` use; reason given), `bib-gap` (register
only, not exempt, fail), `register-gap` (bibliography only, fail), `missing` (neither, fail; for citation keys: not a
bibliography key). Each identifier is reported once with all its line numbers. Keys check `pass` when no
`bib-gap`/`register-gap`/`missing`.

### Outcome and exit codes (FR-008)

`result.outcome` = `fail` if any check is `fail`, else `pass` (`absent` does not fail). Exit 0 whenever the check
ran; 1 internal error (unexpected exception, traceback on stderr); 2 usage (argparse, out dir inside paper dir);
3 io (paper dir, `sources.json`, `manuscript.md`, `bibliography.bib`, `SOURCES.md` or the rule file missing or
unreadable); 4 parse (malformed JSON in an input, rule file without `countable`).

### Report

JSON `{"schema": "mg.r6.citation_integrity/1", "ok": true, "result": {"outcome", "checks": {"recount", "cache_hashes",
"keys"}}, "inputs": [{path, sha256}], "run": {paper_dir, pdf_dir, rule_file, rule_sha256, reference_counted}}`, keys
sorted, `ensure_ascii=False`, paths repo-relative with `/` where inside the repository. No wall-clock time (the report is
deterministic for the same inputs). Lists of non-`hash-verified` records and non-`ok` identifiers are complete; verified
records are counted only. Markdown mirrors it with one line per difference for the research lead.

### Golden report (FR-010)

`tests/r6/paper/citations/report-golden.json` = the fixture run's report without `inputs` and `run` (paths and
input hashes differ between checkouts and line-ending settings). The test regenerates and compares; `--update-golden`
on the test script rewrites it.

## Files

```text
scripts/r6/paper/citation_integrity.py         # the check (new)
tests/r6/paper/citations/
├── citations.cmake                             # registers the three ctests (included from tests/governance/CMakeLists.txt)
├── test_citations.py                           # unittest groups: recount | cache | keys
├── report-golden.json                          # golden fixture report (deliverable)
└── fixtures/paper/                             # synthetic paper dir
    ├── lit/C01.json, lit/C02.json, lit/review-C01-C02.json
    ├── sources.json, SOURCES.md, bibliography.bib, manuscript.md, evidence-register.json
tests/governance/CMakeLists.txt                 # one include() line
docs/lab/engineering/rounds/round6/evidence-release/citation-integrity.{json,md}   # real-paper evidence run
.autonomy/evidence/MG-663/                       # test logs, commands, exit codes, sha256, revision
```

Fixture cache files are not committed: the cache test writes deterministic bytes into a temporary directory (so
line-ending conversion cannot change a hash) and the fixture `sources.json` records their sha256.

**Structure Decision**: script under `scripts/r6/paper/`, tests and fixtures under `tests/r6/paper/citations/`; no
`src/` change.

## Test design (named tests)

- `governance.r6_citations_recount`: parity table for `countable` (8 cases: each of identity/locator/finding/verdict
  failing, `partial`, `weak`, upper-case `Supports`, `ok (...)` identity) with fixed expected answers; fixture recount
  (partial not counted, duplicate counted once, unreviewed and non-full-text not counted, review override by later
  round, planted summary mismatch reported as a difference); real paper recount (exit 0; pass with equal values or
  fail with every differing field listed; reference 366 and current value shown); exit codes 2/3/4; zero socket
  attempts; paper files byte-identical. Pass line `r6_citations_recount: OK`.
- `governance.r6_citations_cache_hashes`: verified, one changed byte -> `hash-mismatch` and outcome fail, missing dir
  -> `cache absent` and exit 0, missing file -> `file absent`, name-only, path escaping the cache dir refused, real
  paper without cache -> `cache absent` (or, when a cache is present locally, no crash and counts reported); zero socket
  attempts. Pass line `r6_citations_cache_hashes: OK`.
- `governance.r6_citations_keys`: missing DOI fails, exempt compared-system DOI, bib-gap, register-gap, missing citation key,
  DOI normalisation, empty manuscript passes with 0 identifiers, golden report equality, real paper scan lists every
  unresolved identifier with line numbers and leaves the paper unchanged; static check that the script imports none of
  `socket`, `urllib`, `http`, `ssl`, `ftplib`, `smtplib`, `subprocess`. Pass line `r6_citations_keys: OK`.

## Assumptions

- The brief's "docs/pdf/" is the cache directory that `build_sources.py` now calls `docs/lab/pdf` (moved with the plans
  on 2026-12-03); both are searched, `docs/lab/pdf` first.
- The comparison target for the recount is the `sources.json` summary (built by `build_sources.py`, whose counted rule
  has no provenance gate); the provenance-gated count of `integrate.py` is reported for information only.
- At the time of planning the real recorded summary is 369 counted links (the brief said 366); the report shows both.
- Manuscript identifiers cited by design without a bibliography entry (compared systems, "but see" contrary works,
  Appendix J.3) are `exempt` when the register marks them so; anything else absent from the bibliography fails.
- The R6-061 exit-code table (0, 1 internal, 2 usage, 3 io, 4 parse) applies even though R6-061 may merge later; no
  other code is used.
- Real-paper tests must not depend on research content staying fixed: they assert structure (differences listed when
  values differ), not specific totals.

## Known issues

- LOW (analyze round 1): User Story 4 (offline, read-only) has no phase of its own; its scenarios are tested inside the
  three named tests (T006, T009, T012), as the spec's Independent Test states.

## Complexity Tracking

No constitution violations.
