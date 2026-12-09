# R8F36 planning note: minimal native offline citation and source checks

Status: static planning only (no MG ids, no runs, no network). Branch round8/plan-f27-f06. docs/lab/paper and the
other docs/lab research folders are research-owned: engineering builds the native check, research decides which
of its tools retire. No change to docs/lab/paper/* from engineering. `evidence.py release pins` and the citation
test are RC1-era inputs; nothing changes before X06.

## 1. Scope

R8F36 (phase 5; entry 08, 31, 33; owner/reviewer research utilities): keep only a useful offline citation/source
check for the two remaining research documents (after F43's pruning); reuse structured source refs and existing
stats/table output where consumed; no manuscript framework. Census citations.py, build_sources, integrate,
reread, X1-X8, cookbook, params, songs, ep-pilot, p1; retire unused one-offs with refs; fold active behavior into
the F46 kit or workspace export, not a port quota.
Exit: offline checks for valid/missing refs and privacy, deterministic needed output, caller disposition; no
automatic publication, no network dependency.

Acceptance references: R8F36-AC01 citation (source-specific issue, no network), AC02 table (hand dataset with
null/failure, deterministic denominators), AC03 claim mapping (missing source flagged), AC04 active use (port if
active, retire if not), AC05 privacy (no private locator exposed), AC06 stats (historical fixture vs native,
no altered result).

## 2. Current facts

- scripts/experiments/citations.py (493 lines, MG-663): offline, read-only. Checks `recount` (links per reason in
  evidence/literature/C##.json and review-*.json, counting rule loaded by path from docs/lab/paper/tools/
  integrate.py), `cache_hashes` (sha256 of cached PDFs; absent cache is "cache absent", not a failure) and `keys`
  (every DOI, arXiv id and [@key] in manuscript.md resolves to bibliography.bib and sources.json). Schema
  mg.r6.citation_integrity/1; exit codes 0/1/2/3/4. Registered by tests/r6/paper/citations/citations.cmake:2-5
  with tests/r6/paper/citations/test_citations.py (493 lines, planted roots).
- docs/lab/paper/tools: build_sources.py 769 (writes sources.json/csv and SOURCES.md; resolves PDF URLs, one path
  uses OpenAlex/arXiv over the network), integrate.py 500 (merge worker and review files; holds the counting
  rule), reread_audit.py 534 (offline), citation_health.py 341, downloads.py 300 and oa.py 300 (network, metered
  OpenAlex), test_integrate_redteam.py 45.
- docs/lab/paper/exp: X1-X8 paper v1 experiments and analyses (14 files: x12_run/analyze, x3_run, x4_run,
  x567_run, x8_run/analyze, posthoc_*, stats.py 133, briefs.py, common.py).
- Lab one-offs: cookbook (3), params (3), songs (2), songs2 (3), ep-pilot/build.py, p1/extract.py,
  mg621-sentence (2), keep_songs.py; Round 6 renderers docs/lab/round6/tools (20); RP studies
  docs/lab/eng-support/tools (15). Full rows in F35-python-inventory.tsv.
- The structured inputs a native check can read: bibliography.bib, sources.json, evidence/literature/C##.json,
  review-*.json, manuscript.md citation keys.

## 3. Proposed design

One native command, offline, in the research-tools build (F27-C): `mg_evidence sources check` (verb chosen after
the F46 runner inventory), reading structured files only:
- keys: every citation key/DOI/arXiv id in the listed documents resolves to one source record; unknown, duplicate
  or unreferenced records are named per source (AC01, AC03).
- recount: the counting rule becomes a small documented data table (not code loaded from integrate.py by path).
- cache: sha256 of cached files when present; absent cache is reported, never a failure, never a download.
- privacy: a public summary never prints private locators (MidiGenesis-out paths, local absolute paths, tokens);
  planted secret and private path are blocked (AC05).
- table: if a remaining document needs result tables, reuse mg_evidence tables/claims (existing C++) with the
  independent stats oracle (F33) for any recomputation; denominators include failures (AC02, AC06).
No network module is linked; the transport spy (F39) shows zero attempts.

Disposition defaults (research decides):
- Fold into the native check: citations.py, the counting rule of integrate.py, the key/cache parts of
  build_sources.py, reread_audit.py if still used.
- Retire (network, F38 deferred): downloads.py, oa.py, the URL-resolution part of build_sources.py.
- Retire with refs: X1-X8 (paper v1; AC06 compare only if an active consumer needs a number), Round 6 renderers,
  RP studies, archive helper, specs/rp-158 checker.
- Re-express as F46 data-only definitions if research still needs the comparison: cookbook/params sweeps,
  songs/songs2 builders, ep-pilot, mg621-sentence; else retire. keep_songs.py behavior already exists in the
  experiment index rule (out/experiments index.csv).

## 4. File ownership

F36 touches: new native sources for the check (under tools/evidence or the F09 path), its tests on planted
roots (replacing tests/r6/paper/citations/test_citations.py when proven), scripts/experiments/citations.py
deletion after proof. Research touches docs/lab/** tools and their retirement commits. Not: F33 stats, F46 kit,
F43 document pruning.

## 5. Equivalence evidence (dev, synthetic and planted inputs only)

- Planted paper roots of tests/r6/paper/citations: the native check gives the same finding set (by source id and
  reason) and the same exit class as citations.py; one planted missing key, one duplicate, one hash mismatch, one
  absent cache.
- Recount on a synthetic literature folder: same per-reason counts as integrate.py's rule.
- Privacy: planted token and private path absent from the public summary.
- No network: transport spy zero; no network library in the link (link check like OracleIndependence.cmake).

## 6. Risks and open questions

- Q1: Which two research documents remain after F43? Default: manuscript.md and its source register; research
  confirms.
- Q2: Keep cache_hashes at all? Default yes, report-only.
- Q3: Does research still need build_sources.py to regenerate sources.json? Default: native check reads it; the
  register is edited as data, regeneration retires with the network path.
- Risk: changing the counting rule silently. Mitigation: rule as data with a golden recount on a synthetic folder.
