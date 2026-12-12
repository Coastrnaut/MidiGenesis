# B1: merge map for research-owned files outside `docs/lab/paper` (MG-1099, second map)

Draft by a research agent, 2026-12-10 (EST). Plan only. It moves, merges, edits and deletes nothing.

Checked on `research/paper` at 9d4884ca2 (2026-12-10 11:09 EST). Companion to
[../agents-1210/a9-paper-merge-map.md](../agents-1210/a9-paper-merge-map.md) (the 562 files under `docs/lab/paper`) and
to rulings §26 in [../rulings-2026-12-10.md](../rulings-2026-12-10.md) (owner: "Count them"; "researches merge plan, but
dont lose the assertion outline"; "Count after fixing (Recommended)"). It follows the earlier plans where they still
fit: [../lab-consolidation-map.md](../lab-consolidation-map.md) (383 files at 026197f34),
[../consolidation-map-addendum.md](../consolidation-map-addendum.md) and section 6.2 of
[../rev06-16-internal-paper-plan.md](../rev06-16-internal-paper-plan.md). Section 5 lists where this map differs.

## 0. Method

- **Scope.** Every tracked file under `docs/lab/` except `docs/lab/engineering/**` and `docs/lab/paper/**`. List command:
  `git ls-files -- ':(icase)docs/lab/' ':(exclude,icase)*holdout*' ':(exclude)docs/lab/engineering/**' ':(exclude)docs/lab/paper/**'`
  gives **557** files. No path containing "holdout" was opened, listed, searched or hashed.
- **`docs/lab/pdf`** is a gitignored folder junction to the private MG-doc clone (`docs/lab/.gitignore`: `/pdf`). It has
  no tracked files and is outside every count here. Only its existence was checked; no PDF was opened.
- **Files added after 9d4884ca2.** By 78344a10e (11:32 EST) 13 files were committed in `agents-1210b/`. They are not
  in the 557 and were not grepped for readers. Proposed targets, same rules: b2, b5, b15 (red team, summary to T8) into
  T9; b3 into T7; b4, b6, b12 into T5; b7 into T2; b8 into T3; b9 (full-song route hand-off) into T10; b10 into T11;
  b11 into T8; b13 into T1. This file (b1) goes into T8 once the cut is done. With them the scope is 570 (571 with b1).
- **Targets.** Only three kinds, as briefed:
  - a topic file of the a9 map: T1 `paper/README.md`, T2 `paper/manuscript.md`, T3 `paper/technical-report.md`,
    T4 `paper/assertionoutline.md`, T5 `paper/experiments.md`, T6 `paper/deviations.md`, T7 `paper/sources.md`,
    T8 `paper/reviews.md`, T9 `paper/candidate-studies.md`, T10 `paper/findings-backlog.md`,
    T11 `docs/lab/songwriter-guide.md`. "Merge" means the useful content moves into that file; then the source file is
    deleted, with its history in git.
  - a **record** (a separate file that keeps its bytes for good).
  - **delete** (history stays in git). "Delete (hand-off: X)" means the file is not research content (product
    reference, role prompts, test data). It leaves the research set; engineering or the PM gives it a home (X) first.
    It does not count as a research file, but it still needs a place under the 39-file cap or in `tests/`.
  - **Pin, then delete** (or then merge) is a delete that waits: the file is byte-preserved until the named event, then
    deleted after an explicit amendment, with its path, last commit and blob id in the README history locator table.
    This is rulings §26 item 3 ("bytes kept at a named commit and listed in the README's history locator table count
    as byte-preserved").
- **Readers.** One `git grep -o -F` over the whole repository (holdout excluded) for two forms of each path:
  `lab/<path>` and `../<path>`. A hit in the file itself is dropped. "code N" lists hits in `tests/`, `tools/`,
  `scripts/`, `src/`, `include/`, `cmake/`, `.github/`, `.claude/` and the CMake root files (first four shown).
  "docs" counts citing files in `docs/lab/engineering/` (eng), the rest of `docs/lab/` (research) and everything else
  (other: mostly `specs/`, `.autonomy/`, root Markdown). **[SCR]** marks a path cited by
  `docs/lab/engineering/rounds/round5/research/song-craft-register.md`; CTest `governance.round5_research` fails if
  such a path does not exist. Limits: bare same-folder links (`[x](x.md)`) and paths built at run time are not found.
  A separate folder-level grep found these folder readers, added to the rows: `cycles/` and `catalog/`
  (`tests/catalog/CMakeLists.txt`, `tests/tools/lab_tool.cpp`, `tests/tools/catalog_tool.cpp`), the `songs/`, `songs2/`
  and `ep-pilot/` MGL files (`tests/cmake/x1_census.cmake`), and `round6/e17-transition-variants/`
  (`tools/evidence/entries/e17.cpp`, `tests/r6/e17/test_e17.py`).
- **Risk.** high = byte-for-byte preservation; medium = code readers, [SCR], or a frozen record names it; low = none of
  these.

## 1. Files that must be preserved byte-for-byte

Checked against `tools/ledger/repath.cpp` (`kRegistrationFixed` plus every tracked `*frozen.json` and the whole string
values it names), the deviation logs on `main` (`git show main:docs/lab/paper/deviations.md`, items 1-47) and the owner
preserve list in the brief.

| File (under `docs/lab/`) | Why | Current bytes | Target |
|---|---|---|---|
| `round6/experiments-r6.md` | `repath.cpp` fixed list; `scripts/experiments/frozen.json` hashes its 42 entries | unchanged (registration) | **Record 1** (already one of the a9 eight) |
| `research-review-audit/rc1-supplement-spend-plan.md` | deviations.md item 36: sha256 0802454d…4205 at 943095e2f | sha256 matches | Pin until X06, then delete |
| `research-review-audit/midi-lane-studies-protocol.md` | item 43 (T2): sha256 9c4900dd…cb24f at ec5c4bf0a | sha256 matches | Pin until X06, then delete |
| `research-review-audit/t2-order.txt` | item 43: sha256 7438a6cc…6fe7 | sha256 matches | Pin until X06, then delete |
| `research-review-audit/t1b-protocol.md` | item 44 (T1b): sha256 d63e947c…4b41 at cc00354b1 | sha256 matches | Pin until X06, then delete |
| `research-review-audit/rr-replication-protocol.md` | item 45 (RR): sha256 26228457…72bd at c255a3fc2 | sha256 matches | Pin until X06, then delete |
| `research-review-audit/study400-funding-triggers.md` | sealed funding-trigger rule (owner "Approve both (Recommended)", 2026-12-09; sealed rule at aa9786350); owner preserve list | sealed | **Pin until the 400 USD study ends** (see section 3) |
| `research-review-audit/study400-funding-triggers-amendment-001.md`, `-002.md`, `-003.md`, `-004.md` | sealed amendments to that rule (001 at 35c4038c3, 002 at cee7b2dd0, 003 owner "Add the guard (Recommended)") | sealed | **Pin until the 400 USD study ends** |
| `round6/prompts.md` | owner preserve list; CLAUDE.md scope header; 8 code readers | unchanged | Pin until X06, then delete after readers move |
| `round6/tools/**` (20 Python files) | owner preserve list ("tools/**"); generators of `experiments-r6.md` (its line 3 names `r6_experiments.py`) | unchanged | Pin until X06, then delete |
| `round6/e17-transition-variants/` (27) | registered by the 2026-12-06 E17 row of `paper/v2/deviation-log.md`; `manifest.sha256`; read by `e17.cpp` | unchanged | Pin until X06; engineering moves the bytes unchanged to `tests/`, then delete |
| `research-review-audit/rev13-reproduction-plan.md` | deviations.md item 38: section 4 tolerances "fixed before any output"; `trackA-commands.md` cites sha256 2d81d5ba… at 44ec59b40 | content pinned by commit | Pin until X06 (reproduction done), then merge into T9 |
| `research-review-audit/trackA-scripts/*.py` (3) | sha256 pinned in `trackA-commands.md` (table and step TS-2) | pinned | Pin until the Track A record exists, then delete |

Out of scope but on the owner list, for completeness: `scripts/experiments/frozen.json` and `multiplicity_registry.json`
(scripts), `engineering/rounds/round6/claim-table-rules.md` (engineering), and `paper/deviations.md`,
`v2/deviation-log.md`, `v2/decision-rules.md`, `v2/rp031-protocol.md`, `preregistration.json` (a9 map). No tracked
`*frozen.json` names a file in this map's scope as a whole string value. `eng-support/redteam-verification.md` is named
inside a sentence of `engineering/rounds/round6/contracts/seam-metrics.frozen.json`; `repath.cpp` takes only whole
values and their first word, so it is not a registration path. It is still a cited source of a frozen contract and gets
a locator row when it goes.

Nothing in this map edits any of these files. No bundling: putting pinned files into one file would change their bytes
and break the recorded sha256.

## 2. Summary

Every one of the 557 files has exactly one target. Where content goes to two places, the reason names the second.

| Target | Files |
|---|---:|
| T1 `paper/README.md` | 6 |
| T2 `paper/manuscript.md` | 5 |
| T3 `paper/technical-report.md` | 17 |
| T4 `paper/assertionoutline.md` | 26 |
| T5 `paper/experiments.md` | 14 |
| T6 `paper/deviations.md` | 0 |
| T7 `paper/sources.md` | 10 |
| T8 `paper/reviews.md` | 59 |
| T9 `paper/candidate-studies.md` | 33 |
| T10 `paper/findings-backlog.md` | 37 |
| T11 `songwriter-guide.md` (includes the topic file itself) | 18 |
| **Topics, total** | **225** |
| Record (`round6/experiments-r6.md`) | 1 |
| Pin until X06, then delete (5 deviation-pinned protocol files, `round6/prompts.md`, `round6/tools/**` 20, E17 variants 27) | 53 |
| Pin until X06, then merge into T9 (`rev13-reproduction-plan.md`) | 1 |
| Pin until the Track A record exists, then delete (`trackA-scripts/*.py`) | 3 |
| Pin until the 400 USD study ends (funding-trigger rule and amendments 001-004) | 5 |
| Delete (history in git; pointer line in T8 or the README locator table where cited) | 102 |
| Delete (hand-off: engineering volume, PM role material or `tests/`) | 167 |
| **Total** | **557** |

Hand-offs by folder: `reference/` 67, `cycles/` 32, `design/` 19, `process/` 10, `research-review-audit/` 9 (Round 8
oracle, golden and fixture inputs), `agents/` 5, the 20 MGL inputs of `songs/`, `songs2/` and `ep-pilot/` (to
`tests/fixtures/`, hash-checked by `tests/fixtures/x1_census/hashes_v*.tsv`), and `README.md`, `.gitignore`, `macos.md`,
`promoted.json`, `owner/owner-validation.md`.

By folder: `research-review-audit/` 214, `reference/` 67, `round6/` 56, `eng-support/` 45, `cycles/` 32, `songs2/` 20,
`songs/` 19, `design/` 19, top level 15, `ep-pilot/` 11, `round7/` 10, `process/` 10, `prompt-kit/` 9, `agents/` 9,
`mg621-sentence/` 5, `params/` 4, `p1/` 3, `cookbook/` 3, `round8/` 2, `owner/` 2, `catalog/` 2. Sum 557.

Code readers: 91 of the 557 files have at least one hit in code. All of them wait until Round 8 repoints or replaces the
reader. None of the 214 `research-review-audit/` files has a code reader.

## 3. Does research still end at 19 files?

**Yes, at the end state**, under two conditions. Outside `docs/lab/paper` only two research files remain:
`songwriter-guide.md` (topic 11) and `round6/experiments-r6.md` (record 1). Both are already in the a9 count. So the
end state is **11 topic files + 8 records = 19**, with record 8 being `paper/preregistration.json` now and the 400 USD
study protocol once it is registered (rulings §26 item 1; `rev14-new-study-protocol-draft.md` is its draft).

The conditions, and the counts on the way:

| Period | Extra research files beyond the 19 | Research total | Packet total (README case 34) |
|---|---|---:|---:|
| Now until X06 | 54 pinned until X06 + 3 Track A scripts + 5 funding files, plus every file not yet merged | well over 19 | over 39 (the cut runs after the experiments) |
| After X06 and Track A, while the 400 USD study runs | 5 funding-trigger files (rule + amendments 001-004) | **24** | **39**, at the cap |
| After the 400 USD study ends | none | **19** | 34 |

Condition 1: rulings §26 item 3 (named commit + locator row counts as byte-preserved) also covers the five files pinned
by sha256 in `deviations.md` items 36, 43, 44 and 45. They are hash-pinned working files, not registration files, so
the ruling reads as covering them. If the owner wants them kept as files instead, the end state is **24**.

Condition 2: the five sealed funding-trigger files leave when the study ends, or earlier under open question 1. Until
then research is at 24.

Records stay at **8** in every case (1 of them outside `docs/lab/paper`). This map adds no record.

## 4. The map

Columns: path under `docs/lab/`; target; reason; readers (section 0); risk.

### `agents/`

| Path (under `docs/lab/`) | Target | Reason | Readers | Risk |
|---|---|---|---|---|
| `agents/README.md` | Delete (hand-off: PM role material) | session resume prompts for engineering/PM roles | docs: eng 0, research 2, other 0 | low: needs an engineering, PM or tests/ home first |
| `agents/build-engineer.md` | Delete (hand-off: PM role material) | session resume prompts for engineering/PM roles | docs: eng 0, research 0, other 0 | low: needs an engineering, PM or tests/ home first |
| `agents/engineering-lead.md` | Delete (hand-off: PM role material) | session resume prompts for engineering/PM roles | docs: eng 0, research 2, other 0 | low: needs an engineering, PM or tests/ home first |
| `agents/project-manager.md` | Delete (hand-off: PM role material) | session resume prompts for engineering/PM roles | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `agents/readiness/mg-769-readiness.md` | T8 reviews.md | MG-769 readiness record | docs: eng 1, research 3, other 0 | low |
| `agents/research-lead.md` | Delete (hand-off: PM role material) | session resume prompt; research rules live in CLAUDE.md | docs: eng 1, research 2, other 0 | low: needs an engineering, PM or tests/ home first |
| `agents/steering/2026-12-06.md` | T8 reviews.md | owner steering record of 2026-12-06 (decisions) | docs: eng 3, research 4, other 0 | low |
| `agents/steering/freeze-readiness-template.md` | Delete | template, used | docs: eng 1, research 1, other 0 | low |
| `agents/steering/round7-research-design.md` | T9 candidate-studies.md | Round 7 research design | docs: eng 1, research 3, other 0 | low |

### `catalog/`

| Path (under `docs/lab/`) | Target | Reason | Readers | Risk |
|---|---|---|---|---|
| `catalog/integration.md` | Delete | generated by catalog_tool; CTest checks freshness; delete after readers move | code 2: tests/catalog/CMakeLists.txt, tests/tools/catalog_tool.cpp; docs: eng 1, research 2, other 0 ; folder reader: tests/catalog/CMakeLists.txt, tests/tools/catalog_tool.cpp | medium: code readers; wait until Round 8 repoints them |
| `catalog/semantic-diversity.md` | Delete | generated by catalog_tool; CTest checks freshness; delete after readers move | code 2: tests/catalog/CMakeLists.txt, tests/tools/catalog_tool.cpp; docs: eng 1, research 2, other 0 ; folder reader: tests/catalog/CMakeLists.txt, tests/tools/catalog_tool.cpp | medium: code readers; wait until Round 8 repoints them |

### `cookbook/`

| Path (under `docs/lab/`) | Target | Reason | Readers | Risk |
|---|---|---|---|---|
| `cookbook/listening_pairs.py` | Delete | sweep behind engine-cookbook.md; delete after readers move | docs: eng 1, research 1, other 4 | low |
| `cookbook/score.py` | Delete | sweep behind engine-cookbook.md; delete after readers move | docs: eng 1, research 1, other 0 | low |
| `cookbook/sweep.py` | Delete | sweep behind engine-cookbook.md; delete after readers move | code 1: tests/support/melody_guard_sweep.h; docs: eng 1, research 2, other 3 | medium: code readers; wait until Round 8 repoints them |

### `cycles/`

| Path (under `docs/lab/`) | Target | Reason | Readers | Risk |
|---|---|---|---|---|
| `cycles/c01_lead_pop_bands/brief.json` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c01_lead_pop_bands/report.json` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c01_lead_pop_bands/report.md` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c01_lead_pop_bands/review.json` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c02_bass_common_practice/brief.json` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c02_bass_common_practice/report.json` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c02_bass_common_practice/report.md` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c02_bass_common_practice/review.json` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c03_drums_electronic/brief.json` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c03_drums_electronic/report.json` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c03_drums_electronic/report.md` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c03_drums_electronic/review.json` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c04_sequence_stepwise/brief.json` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c04_sequence_stepwise/report.json` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c04_sequence_stepwise/report.md` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c04_sequence_stepwise/review.json` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c05_arpeggio_register/brief.json` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c05_arpeggio_register/report.json` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c05_arpeggio_register/report.md` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c05_arpeggio_register/review.json` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c06_lead_leap_band/brief.json` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c06_lead_leap_band/report.json` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c06_lead_leap_band/report.md` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c06_lead_leap_band/review.json` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c07_bass_interval_band/brief.json` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c07_bass_interval_band/report.json` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c07_bass_interval_band/report.md` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c07_bass_interval_band/review.json` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c08_drums_syncopation_band/brief.json` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c08_drums_syncopation_band/report.json` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c08_drums_syncopation_band/report.md` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |
| `cycles/c08_drums_syncopation_band/review.json` | Delete (hand-off: tests/fixtures) | MG-255 discovery-lab data; CTest catalog.discovery_lab reruns every brief | docs: eng 0, research 1, other 0 ; folder reader: tests/catalog/CMakeLists.txt (catalog.discovery_lab), tests/tools/lab_tool.cpp | medium: folder read by code; wait until Round 8 moves it to tests/ |

### `design/`

| Path (under `docs/lab/`) | Target | Reason | Readers | Risk |
|---|---|---|---|---|
| `design/orchestration/agent-coordination.md` | Delete (hand-off: engineering volume 08, roles) | MG-211 role design notes | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `design/orchestration/bass-specialist.md` | Delete (hand-off: engineering volume 08, roles) | MG-211 role design notes | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `design/orchestration/composition-state.md` | Delete (hand-off: engineering volume 08, roles) | MG-211 role design notes | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `design/orchestration/context-compression.md` | Delete (hand-off: engineering volume 08, roles) | MG-211 role design notes | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `design/orchestration/counterpoint-specialist.md` | Delete (hand-off: engineering volume 08, roles) | MG-211 role design notes | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `design/orchestration/critique-iteration.md` | Delete (hand-off: engineering volume 08, roles) | MG-211 role design notes | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `design/orchestration/expression-specialist.md` | Delete (hand-off: engineering volume 08, roles) | MG-211 role design notes | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `design/orchestration/form-specialist.md` | Delete (hand-off: engineering volume 08, roles) | MG-211 role design notes | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `design/orchestration/genre-specialist.md` | Delete (hand-off: engineering volume 08, roles) | MG-211 role design notes | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `design/orchestration/harmony-specialist.md` | Delete (hand-off: engineering volume 08, roles) | MG-211 role design notes | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `design/orchestration/independent-critic.md` | Delete (hand-off: engineering volume 08, roles) | MG-211 role design notes | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `design/orchestration/lead-composer.md` | Delete (hand-off: engineering volume 08, roles) | MG-211 role design notes | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `design/orchestration/melody-specialist.md` | Delete (hand-off: engineering volume 08, roles) | MG-211 role design notes | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `design/orchestration/music-theorist.md` | Delete (hand-off: engineering volume 08, roles) | MG-211 role design notes | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `design/orchestration/orchestrator.md` | Delete (hand-off: engineering volume 08, roles) | MG-211 role design notes | docs: eng 0, research 2, other 0 | low: needs an engineering, PM or tests/ home first |
| `design/orchestration/percussion-specialist.md` | Delete (hand-off: engineering volume 08, roles) | MG-211 role design notes | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `design/orchestration/revision-specialist.md` | Delete (hand-off: engineering volume 08, roles) | MG-211 role design notes | code 1: include/midigenesis/orchestration/revision_specialist.h; docs: eng 0, research 3, other 0 | medium: code readers; wait until Round 8 repoints them |
| `design/orchestration/rhythm-specialist.md` | Delete (hand-off: engineering volume 08, roles) | MG-211 role design notes | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `design/orchestration/transition-specialist.md` | Delete (hand-off: engineering volume 08, roles) | MG-211 role design notes | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |

### `eng-support/`

| Path (under `docs/lab/`) | Target | Reason | Readers | Risk |
|---|---|---|---|---|
| `eng-support/bug-audit/BRIEF.md` | T10 findings-backlog.md | RP-178 audit, fixed in MG-828..835; delete after readers move | docs: eng 0, research 2, other 0 | low |
| `eng-support/bug-audit/area-1-first-run.md` | T10 findings-backlog.md | RP-178 audit, fixed in MG-828..835; delete after readers move | docs: eng 3, research 6, other 3 | low |
| `eng-support/bug-audit/area-2-workspace.md` | T10 findings-backlog.md | RP-178 audit, fixed in MG-828..835; delete after readers move | docs: eng 3, research 4, other 3 | low |
| `eng-support/bug-audit/area-3-midi-render.md` | T10 findings-backlog.md | RP-178 audit, fixed in MG-828..835; delete after readers move | docs: eng 4, research 5, other 4 | low |
| `eng-support/bug-audit/area-4-mgl.md` | T10 findings-backlog.md | RP-178 audit, fixed in MG-828..835; delete after readers move | code 1: tests/r6/mgl_parity/SOURCES.md; docs: eng 3, research 4, other 3 | medium: code readers; wait until Round 8 repoints them |
| `eng-support/bug-audit/area-5-orchestration.md` | T10 findings-backlog.md | RP-178 audit, fixed in MG-828..835; delete after readers move | docs: eng 3, research 3, other 6 | low |
| `eng-support/bug-audit/area-6-cli-mcp.md` | T10 findings-backlog.md | RP-178 audit, fixed in MG-828..835; delete after readers move | docs: eng 0, research 2, other 0 | low |
| `eng-support/bug-audit/area-7-coverage.md` | T10 findings-backlog.md | RP-178 audit, fixed in MG-828..835; delete after readers move | code 1: tests/r6/end_user_paths/README.md; docs: eng 3, research 5, other 2 | medium: code readers; wait until Round 8 repoints them |
| `eng-support/bug-audit/area-8-docs.md` | T10 findings-backlog.md | RP-178 audit, fixed in MG-828..835; delete after readers move | docs: eng 2, research 3, other 1 | low |
| `eng-support/bug-audit/summary.md` | T10 findings-backlog.md | RP-178 audit, fixed in MG-828..835; delete after readers move | docs: eng 0, research 4, other 0 | low |
| `eng-support/bug-audit/verification.md` | T10 findings-backlog.md | RP-178 audit, fixed in MG-828..835; delete after readers move | docs: eng 3, research 5, other 1 | low |
| `eng-support/claims-code-delta.md` | T10 findings-backlog.md | RP-166..173 study; one entry each | docs: eng 0, research 6, other 8 | low |
| `eng-support/cli-scriptability.md` | T10 findings-backlog.md | RP-166..173 study; one entry each | docs: eng 0, research 5, other 10 | low |
| `eng-support/gate-time-profile.md` | T10 findings-backlog.md | RP-166..173 study; one entry each | docs: eng 0, research 2, other 6 | low |
| `eng-support/golden-churn.md` | T10 findings-backlog.md | RP-166..173 study; one entry each | docs: eng 0, research 2, other 8 | low |
| `eng-support/opportunities-a.md` | T10 findings-backlog.md | RP-177 ranked list (study ideas to T9) | docs: eng 0, research 5, other 2 | low |
| `eng-support/opportunities-b.md` | T10 findings-backlog.md | RP-177 ranked list (study ideas to T9) | docs: eng 0, research 1, other 1 | low |
| `eng-support/opportunities-c.md` | T10 findings-backlog.md | RP-177 ranked list (study ideas to T9) | docs: eng 0, research 1, other 1 | low |
| `eng-support/opportunities-d.md` | T10 findings-backlog.md | RP-177 ranked list (study ideas to T9) | docs: eng 0, research 1, other 1 | low |
| `eng-support/opportunities.md` | T10 findings-backlog.md | RP-177 ranked list (study ideas to T9) | docs: eng 1, research 4, other 6 | low |
| `eng-support/process-friction.md` | T10 findings-backlog.md | RP-166..173 study; one entry each | docs: eng 4, research 8, other 8 | low |
| `eng-support/python-check-profile.md` | T10 findings-backlog.md | RP-166..173 study; one entry each | docs: eng 0, research 2, other 5 | low |
| `eng-support/r5-traceability.md` | T10 findings-backlog.md | RP-166..173 study; one entry each | docs: eng 3, research 6, other 7 | low |
| `eng-support/redteam-verification.md` | T8 reviews.md | red-team follow-through; named in a v2/deviation-log.md row and inside a sentence of seam-metrics.frozen.json (not a registration path: repath.cpp takes whole string values only) | docs: eng 5, research 4, other 8 | medium: named by a frozen or sealed record; delete leaves a locator row (commit + blob) |
| `eng-support/rp167-data.json` | Delete | data of done studies | docs: eng 0, research 9, other 6 | low |
| `eng-support/rp173-data.json` | Delete | data of done studies | docs: eng 0, research 5, other 6 | low |
| `eng-support/source-register-validator-spec.md` | T7 sources.md | RP-174 method | docs: eng 0, research 6, other 4 | low |
| `eng-support/theory-definitions/README.md` | T3 technical-report.md | RP-183 input to MG-725 (frozen spec is authoritative) | docs: eng 0, research 1, other 1 | low |
| `eng-support/theory-definitions/definitions.md` | T3 technical-report.md | RP-183 input to MG-725 (frozen spec is authoritative) | docs: eng 0, research 2, other 2 | low |
| `eng-support/theory-definitions/fixture-cases.md` | T3 technical-report.md | RP-183 input to MG-725 (frozen spec is authoritative) | docs: eng 1, research 1, other 1 | low |
| `eng-support/tools/check_opportunities.py` | Delete | one-off probes | docs: eng 1, research 3, other 5 | low |
| `eng-support/tools/rp166_gate_profile.py` | Delete | one-off probes | docs: eng 1, research 2, other 4 | low |
| `eng-support/tools/rp167_check.py` | Delete | one-off probes | docs: eng 1, research 2, other 7 | low |
| `eng-support/tools/rp167_mine.py` | Delete | one-off probes | docs: eng 1, research 3, other 5 | low |
| `eng-support/tools/rp169_probe.py` | Delete | one-off probes | docs: eng 1, research 3, other 6 | low |
| `eng-support/tools/rp169_report.py` | Delete | one-off probes | docs: eng 1, research 4, other 4 | low |
| `eng-support/tools/rp170_golden_churn.py` | Delete | one-off probes | docs: eng 1, research 2, other 4 | low |
| `eng-support/tools/rp172_hygiene_probe.py` | Delete | one-off probes | docs: eng 1, research 2, other 2 | low |
| `eng-support/tools/rp172_report.py` | Delete | one-off probes | docs: eng 1, research 1, other 2 | low |
| `eng-support/tools/rp172_run.py` | Delete | one-off probes | docs: eng 1, research 3, other 8 | low |
| `eng-support/tools/rp172_trace.py` | Delete | one-off probes | docs: eng 1, research 1, other 2 | low |
| `eng-support/tools/rp173_trace.py` | Delete | one-off probes | docs: eng 1, research 3, other 4 | low |
| `eng-support/tools/rp174_layout.py` | Delete | one-off probes | docs: eng 1, research 2, other 4 | low |
| `eng-support/tools/rp174_replay.py` | Delete | one-off probes | docs: eng 1, research 2, other 3 | low |
| `eng-support/tools/rp174_validate.py` | Delete | one-off probes | docs: eng 1, research 1, other 5 | low |

### `ep-pilot/`

| Path (under `docs/lab/`) | Target | Reason | Readers | Risk |
|---|---|---|---|---|
| `ep-pilot/01_ignition.mgl` | Delete (hand-off: tests/fixtures) | X1 census inputs; engineering moves bytes unchanged (hashes_v1/v2.tsv) | code 2: tests/fixtures/x1_census/hashes_v1.tsv, tests/fixtures/x1_census/hashes_v2.tsv; docs: eng 0, research 3, other 1 ; folder reader: tests/cmake/x1_census.cmake | medium: code readers; wait until Round 8 repoints them |
| `ep-pilot/02_long_watch.mgl` | Delete (hand-off: tests/fixtures) | X1 census inputs; engineering moves bytes unchanged (hashes_v1/v2.tsv) | code 2: tests/fixtures/x1_census/hashes_v1.tsv, tests/fixtures/x1_census/hashes_v2.tsv; docs: eng 0, research 1, other 0 ; folder reader: tests/cmake/x1_census.cmake | medium: code readers; wait until Round 8 repoints them |
| `ep-pilot/03_squall_line.mgl` | Delete (hand-off: tests/fixtures) | X1 census inputs; engineering moves bytes unchanged (hashes_v1/v2.tsv) | code 2: tests/fixtures/x1_census/hashes_v1.tsv, tests/fixtures/x1_census/hashes_v2.tsv; docs: eng 0, research 1, other 0 ; folder reader: tests/cmake/x1_census.cmake | medium: code readers; wait until Round 8 repoints them |
| `ep-pilot/04_first_light.mgl` | Delete (hand-off: tests/fixtures) | X1 census inputs; engineering moves bytes unchanged (hashes_v1/v2.tsv) | code 2: tests/fixtures/x1_census/hashes_v1.tsv, tests/fixtures/x1_census/hashes_v2.tsv; docs: eng 0, research 1, other 0 ; folder reader: tests/cmake/x1_census.cmake | medium: code readers; wait until Round 8 repoints them |
| `ep-pilot/BIBLE.md` | T11 songwriter-guide.md | worked album-bible example | code 1: tests/fixtures/album/album.json; docs: eng 0, research 2, other 2 | medium: code readers; wait until Round 8 repoints them |
| `ep-pilot/REPORT.md` | T11 songwriter-guide.md | pilot P0 findings; [SCR] | code 3: include/midigenesis/composer/album.h, tests/fixtures/mgl/lint/README.md, tests/fixtures/mgl/lint/p0/r0_01_ignition.mgl; docs: eng 1, research 2, other 4; [SCR] | medium: code readers; wait until Round 8 repoints them |
| `ep-pilot/build.py` | Delete | one-off; [SCR] | code 1: include/midigenesis/composer/album_metrics.h; docs: eng 2, research 3, other 5; [SCR] | medium: code readers; wait until Round 8 repoints them |
| `ep-pilot/midi/01_ignition_s1.mid` | Delete | committed outputs; the census regenerates its own | docs: eng 0, research 1, other 0 | low |
| `ep-pilot/midi/02_long_watch_s1.mid` | Delete | committed outputs; the census regenerates its own | docs: eng 0, research 1, other 0 | low |
| `ep-pilot/midi/03_squall_line_s1.mid` | Delete | committed outputs; the census regenerates its own | docs: eng 0, research 1, other 0 | low |
| `ep-pilot/midi/04_first_light_s1.mid` | Delete | committed outputs; the census regenerates its own | docs: eng 0, research 1, other 0 | low |

### `mg621-sentence/`

| Path (under `docs/lab/`) | Target | Reason | Readers | Risk |
|---|---|---|---|---|
| `mg621-sentence/README.md` | T10 findings-backlog.md | MG-621 proposal and outcome | docs: eng 1, research 2, other 3 | low |
| `mg621-sentence/reference_recurrence.json` | Delete | prototype and its data | docs: eng 0, research 1, other 0 | low |
| `mg621-sentence/reference_recurrence.py` | Delete | prototype and its data | docs: eng 1, research 1, other 2 | low |
| `mg621-sentence/results.json` | Delete | prototype and its data | docs: eng 0, research 1, other 0 | low |
| `mg621-sentence/sentence_lab.py` | Delete | prototype and its data | docs: eng 1, research 1, other 2 | low |

### `owner/`

| Path (under `docs/lab/`) | Target | Reason | Readers | Risk |
|---|---|---|---|---|
| `owner/listening-loop.md` | T11 songwriter-guide.md | MG-632 listening loop: how to rank variants by ear | docs: eng 4, research 2, other 0 | low |
| `owner/owner-validation.md` | Delete (hand-off: engineering volume 07/09) | owner check runbook; read by repo_check | code 2: tools/repo_check/checks/owner_scripts.cpp, tools/repo_check/checks/owner_walkthrough.cpp; docs: eng 13, research 4, other 10 | medium: code readers; wait until Round 8 repoints them |

### `p1/`

| Path (under `docs/lab/`) | Target | Reason | Readers | Risk |
|---|---|---|---|---|
| `p1/PLAN.md` | T5 experiments.md | cap and protocol of P1a | docs: eng 0, research 1, other 0 | low |
| `p1/RESULTS.md` | T5 experiments.md | paid pilot P1a record; studio corpus default input; recorded help text names it; [SCR] | code 5: include/midigenesis/analysis/corpus.h, scripts/experiments/corpus.py, src/cli/studio_corpus.cpp, tests/evidence/entries/m9/real/help.json +1 more; docs: eng 6, research 17, other 15; [SCR] | medium: code readers; wait until Round 8 repoints them |
| `p1/extract.py` | Delete | one-off | docs: eng 1, research 1, other 3 | low |

### `params/`

| Path (under `docs/lab/`) | Target | Reason | Readers | Risk |
|---|---|---|---|---|
| `params/REPORT.md` | T11 songwriter-guide.md | lead-engine parameter notes; [SCR] | code 1: tests/core_standalone/chord_aware_engines_check.cpp; docs: eng 1, research 5, other 2; [SCR] | medium: code readers; wait until Round 8 repoints them |
| `params/refine.py` | Delete | one-off sweep scripts | docs: eng 1, research 2, other 0 | low |
| `params/sweep.py` | Delete | one-off sweep scripts | docs: eng 1, research 3, other 3 | low |
| `params/tables.py` | Delete | one-off sweep scripts | docs: eng 1, research 2, other 0 | low |

### `process/`

| Path (under `docs/lab/`) | Target | Reason | Readers | Risk |
|---|---|---|---|---|
| `process/cleanup-2026-12/docs-inventory.md` | Delete (hand-off: engineering volume 07 / PM) | process records, mostly done; speckit.md and documentation-modernization.md go to engineering or the PM | docs: eng 0, research 3, other 0 | low: needs an engineering, PM or tests/ home first |
| `process/cleanup-2026-12/lab-inventory.csv` | Delete (hand-off: engineering volume 07 / PM) | process records, mostly done; speckit.md and documentation-modernization.md go to engineering or the PM | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `process/cleanup-2026-12/path-map.md` | Delete (hand-off: engineering volume 07 / PM) | process records, mostly done; speckit.md and documentation-modernization.md go to engineering or the PM | docs: eng 0, research 0, other 0 | low: needs an engineering, PM or tests/ home first |
| `process/cleanup-2026-12/scripts-inventory.md` | Delete (hand-off: engineering volume 07 / PM) | process records, mostly done; speckit.md and documentation-modernization.md go to engineering or the PM | docs: eng 3, research 5, other 3 | low: needs an engineering, PM or tests/ home first |
| `process/cpp-tooling-renames.md` | Delete (hand-off: engineering volume 07 / PM) | process records, mostly done; speckit.md and documentation-modernization.md go to engineering or the PM | docs: eng 0, research 8, other 4 | low: needs an engineering, PM or tests/ home first |
| `process/documentation-modernization.md` | Delete (hand-off: engineering volume 07 / PM) | process records, mostly done; speckit.md and documentation-modernization.md go to engineering or the PM | docs: eng 1, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `process/rp186-engineering-followup.md` | Delete (hand-off: engineering volume 07 / PM) | process records, mostly done; speckit.md and documentation-modernization.md go to engineering or the PM | docs: eng 0, research 2, other 6 | low: needs an engineering, PM or tests/ home first |
| `process/scripts-consolidation-plan.md` | Delete (hand-off: engineering volume 07 / PM) | process records, mostly done; speckit.md and documentation-modernization.md go to engineering or the PM | code 8: cmake/agent_slot.cmake, cmake/build_token.cmake, cmake/gate.cmake, cmake/owner/owner_common.cmake +4 more; docs: eng 5, research 7, other 9 | medium: code readers; wait until Round 8 repoints them |
| `process/speckit.md` | Delete (hand-off: engineering volume 07 / PM) | process records, mostly done; speckit.md and documentation-modernization.md go to engineering or the PM | code 1: tools/repo_check/checks/no_python_tooling.cpp; docs: eng 0, research 3, other 7 | medium: code readers; wait until Round 8 repoints them |
| `process/stale-script-refs-rp181.md` | Delete (hand-off: engineering volume 07 / PM) | process records, mostly done; speckit.md and documentation-modernization.md go to engineering or the PM | docs: eng 0, research 3, other 5 | low: needs an engineering, PM or tests/ home first |

### `prompt-kit/`

| Path (under `docs/lab/`) | Target | Reason | Readers | Risk |
|---|---|---|---|---|
| `prompt-kit/01-album-bible.md` | T11 songwriter-guide.md | stage prompt; src/orchestration/prompt_kit.cpp is now authoritative; delete after readers move | code 1: src/orchestration/prompt_kit.cpp; docs: eng 0, research 1, other 0 | medium: code readers; wait until Round 8 repoints them |
| `prompt-kit/02-tracklist-arc.md` | T11 songwriter-guide.md | stage prompt; src/orchestration/prompt_kit.cpp is now authoritative; delete after readers move | code 1: src/orchestration/prompt_kit.cpp; docs: eng 0, research 1, other 0 | medium: code readers; wait until Round 8 repoints them |
| `prompt-kit/03-s0-song-spec.md` | T11 songwriter-guide.md | stage prompt; src/orchestration/prompt_kit.cpp is now authoritative; delete after readers move | code 1: tests/tools/real_validation.cpp; docs: eng 0, research 1, other 2 | medium: code readers; wait until Round 8 repoints them |
| `prompt-kit/04-s1-mgl-plan.md` | T11 songwriter-guide.md | stage prompt; src/orchestration/prompt_kit.cpp is now authoritative; delete after readers move | code 2: src/orchestration/prompt_kit.cpp, tests/core_standalone/prompt_kit_check.cpp; docs: eng 0, research 1, other 0 | medium: code readers; wait until Round 8 repoints them |
| `prompt-kit/05-s2-hook-themes.md` | T11 songwriter-guide.md | stage prompt; src/orchestration/prompt_kit.cpp is now authoritative; delete after readers move | code 1: src/orchestration/prompt_kit.cpp; docs: eng 0, research 1, other 0 | medium: code readers; wait until Round 8 repoints them |
| `prompt-kit/06-s5-critique-diff.md` | T11 songwriter-guide.md | stage prompt; src/orchestration/prompt_kit.cpp is now authoritative; delete after readers move | code 1: src/orchestration/prompt_kit.cpp; docs: eng 0, research 1, other 0 | medium: code readers; wait until Round 8 repoints them |
| `prompt-kit/07-pairwise-judge.md` | T11 songwriter-guide.md | stage prompt; src/orchestration/prompt_kit.cpp is now authoritative; delete after readers move | code 2: src/orchestration/prompt_kit.cpp, tests/fixtures/judge/fixed-set.json; docs: eng 1, research 2, other 2; [SCR] | medium: code readers; wait until Round 8 repoints them |
| `prompt-kit/README.md` | T11 songwriter-guide.md | kit overview and P1/P2 test rules; [SCR] | docs: eng 1, research 1, other 0; [SCR] | medium: song-craft register cites it (governance.round5_research); repoint first |
| `prompt-kit/test-protocol.md` | T11 songwriter-guide.md | kit overview and P1/P2 test rules; [SCR] | docs: eng 1, research 1, other 3; [SCR] | medium: song-craft register cites it (governance.round5_research); repoint first |

### `reference/`

| Path (under `docs/lab/`) | Target | Reason | Readers | Risk |
|---|---|---|---|---|
| `reference/README.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 1, other 1 | low: needs an engineering, PM or tests/ home first |
| `reference/architecture/adr/0001-qt-free-network-free-core.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 1, other 1 | low: needs an engineering, PM or tests/ home first |
| `reference/architecture/adr/0002-mgl-in-core.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 1, other 1 | low: needs an engineering, PM or tests/ home first |
| `reference/architecture/adr/0003-orchestration-state-in-core.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 1, other 1 | low: needs an engineering, PM or tests/ home first |
| `reference/architecture/adr/0004-provider-transport-in-service-layer.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 1, other 1 | low: needs an engineering, PM or tests/ home first |
| `reference/architecture/adr/0005-mcp-tool-service-process.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 1, other 1 | low: needs an engineering, PM or tests/ home first |
| `reference/architecture/adr/0006-cli-and-studio-composition.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 1, other 1 | low: needs an engineering, PM or tests/ home first |
| `reference/architecture/adr/0007-unified-provider-factory.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 2, other 1 | low: needs an engineering, PM or tests/ home first |
| `reference/architecture/adr/0008-workspace-single-authority.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 1, other 1 | low: needs an engineering, PM or tests/ home first |
| `reference/architecture/boundaries.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 1, other 1 | low: needs an engineering, PM or tests/ home first |
| `reference/architecture/portability.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 1, research 3, other 0 | low: needs an engineering, PM or tests/ home first |
| `reference/catalog/README.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `reference/catalog/engine-limits.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 4: include/midigenesis/generators/engine_limits.h, src/cli/main.cpp, src/generators/engine_limits.cpp, tests/tools/catalog_tool.cpp; docs: eng 0, research 2, other 1 | medium: code readers; wait until Round 8 repoints them |
| `reference/catalog/strategies.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 6: src/evolution/lab.cpp, tests/r6/e17/test_e17.py, tests/r6/e17/test_e17_entry.py, tests/tools/catalog_tool.cpp +2 more; docs: eng 0, research 2, other 4 | medium: code readers; wait until Round 8 repoints them |
| `reference/cli/command-catalog.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 12: cmake/goldens_update.cmake, cmake/regen_generated.cmake, src/cli/studio_catalog.cpp, src/cli/studio_catalog.h +8 more; docs: eng 1, research 2, other 88 | medium: code readers; wait until Round 8 repoints them |
| `reference/cli/cookbook-experiments.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 10: .claude/skills/r6-run-experiment/families/critique-theory-mgl.md, .claude/skills/r6-run-experiment/families/metric-validity.md, .claude/skills/r6-run-experiment/families/pipeline-provenance.md, .claude/skills/r6-run-experiment/families/plan-adherence.md +6 more; docs: eng 1, research 1, other 6 | medium: code readers; wait until Round 8 repoints them |
| `reference/cli/parity-map.json` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 2: cmake/regen_generated.cmake, tests/cli/studio/parity/parity_check.cpp; docs: eng 0, research 3, other 10 | medium: code readers; wait until Round 8 repoints them |
| `reference/cli/parity-report.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 1: tests/cli/studio/parity/parity_check.cpp; docs: eng 2, research 1, other 8 | medium: code readers; wait until Round 8 repoints them |
| `reference/cli/studio-action-audit.json` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 6: cmake/goldens_update.cmake, cmake/regen_generated.cmake, tests/cli/CMakeLists.txt, tests/cli/studio/audit/studio_action_audit.cmake +2 more; docs: eng 0, research 1, other 5 | medium: code readers; wait until Round 8 repoints them |
| `reference/cli/studio-action-audit.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 3: cmake/goldens_update.cmake, tools/repo_check/checks/goldens.cpp, tools/repo_check/checks/studio_action_audit.cpp; docs: eng 0, research 1, other 1 | medium: code readers; wait until Round 8 repoints them |
| `reference/cli/studio-cli.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 1: src/cli/studio_core.h; docs: eng 1, research 2, other 10 | medium: code readers; wait until Round 8 repoints them |
| `reference/evolution/mutation-catalog.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 1: src/evolution/mutation_catalog.cpp; docs: eng 0, research 2, other 0 | medium: code readers; wait until Round 8 repoints them |
| `reference/guides/ai-composer.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 1: tools/repo_check/checks/guide_facts.cpp; docs: eng 0, research 3, other 0 | medium: code readers; wait until Round 8 repoints them |
| `reference/guides/api-mcp-setup.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 1, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `reference/guides/arrangement-templates.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 1: tests/unit/test_arrangement_templates.cpp; docs: eng 0, research 2, other 1 | medium: code readers; wait until Round 8 repoints them |
| `reference/guides/build.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 1, other 1 | low: needs an engineering, PM or tests/ home first |
| `reference/guides/campaigns.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 1: tests/repo_check/drivers/r6-288-perf-runners.cmake; docs: eng 0, research 2, other 3 | medium: code readers; wait until Round 8 repoints them |
| `reference/guides/composer-session.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 1, other 1 | low: needs an engineering, PM or tests/ home first |
| `reference/guides/daw-compatibility.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 2: cmake/owner/reaper_import.cmake, tools/repo_check/checks/owner_scripts.cpp; docs: eng 1, research 4, other 0 | medium: code readers; wait until Round 8 repoints them |
| `reference/guides/developer-architecture.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 1: tools/repo_check/checks/guide_facts.cpp; docs: eng 0, research 2, other 1 | medium: code readers; wait until Round 8 repoints them |
| `reference/guides/engines.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `reference/guides/generator-browser.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `reference/guides/generator-pipelines.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 1, other 1 | low: needs an engineering, PM or tests/ home first |
| `reference/guides/genre-profiles.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 1: tests/unit/test_genre_profiles.cpp; docs: eng 0, research 2, other 1 | medium: code readers; wait until Round 8 repoints them |
| `reference/guides/instrument-preview.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 1, other 1 | low: needs an engineering, PM or tests/ home first |
| `reference/guides/pairwise-judge.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `reference/guides/privacy-security.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 1: tools/repo_check/checks/guide_facts.cpp; docs: eng 0, research 3, other 1 | medium: code readers; wait until Round 8 repoints them |
| `reference/guides/professional.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 1: tools/repo_check/checks/round3_guides.cpp; docs: eng 0, research 2, other 0 | medium: code readers; wait until Round 8 repoints them |
| `reference/guides/prompt-aliases.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 1, research 1, other 1 | low: needs an engineering, PM or tests/ home first |
| `reference/guides/provider-operations.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 4: src/ai/response_isolation.cpp, tests/tools/hybrid_run.cpp, tests/tools/provider_smoke.cpp, tools/repo_check/checks/online_offer_docs.cpp; docs: eng 1, research 3, other 2 | medium: code readers; wait until Round 8 repoints them |
| `reference/guides/provider-privacy-notice.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 1: tools/repo_check/checks/provider_privacy.cpp; docs: eng 1, research 2, other 1 | medium: code readers; wait until Round 8 repoints them |
| `reference/guides/quickstart.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 1: tools/repo_check/checks/round3_guides.cpp; docs: eng 0, research 2, other 0 | medium: code readers; wait until Round 8 repoints them |
| `reference/guides/regression-library.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `reference/guides/song-and-album.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 3: cmake/MidiGenesisInstall.cmake, tools/repo_check/checks/guide_audit_facts.cpp, tools/repo_check/checks/song_album_guide.cpp; docs: eng 0, research 2, other 1 | medium: code readers; wait until Round 8 repoints them |
| `reference/guides/troubleshooting.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 1: tools/repo_check/checks/guide_audit_facts.cpp; docs: eng 0, research 2, other 0 | medium: code readers; wait until Round 8 repoints them |
| `reference/guides/tutorial.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `reference/guides/visual-bridge.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 1: cmake/MidiGenesisInstall.cmake; docs: eng 0, research 2, other 1 | medium: code readers; wait until Round 8 repoints them |
| `reference/guides/workspace-cli.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 1: cmake/MidiGenesisInstall.cmake; docs: eng 0, research 2, other 1 | medium: code readers; wait until Round 8 repoints them |
| `reference/guides/workspace-format.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 2: tools/repo_check/checks/guide_audit_facts.cpp, tools/repo_check/checks/round3_guides.cpp; docs: eng 0, research 3, other 2 | medium: code readers; wait until Round 8 repoints them |
| `reference/mcp/end-to-end.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 1: tests/core_standalone/mcp_check.cpp; docs: eng 0, research 2, other 0 | medium: code readers; wait until Round 8 repoints them |
| `reference/mcp/host-configuration.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 2: include/midigenesis/mcp/host_config.h, src/mcp/host_config.cpp; docs: eng 0, research 3, other 1 | medium: code readers; wait until Round 8 repoints them |
| `reference/mcp/protocol.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 10: include/midigenesis/mcp/protocol.h, include/midigenesis/mcp/quotas.h, include/midigenesis/mcp/server.h, src/mcp/main.cpp +6 more; docs: eng 0, research 3, other 3 | medium: code readers; wait until Round 8 repoints them |
| `reference/metrics/README.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 2, other 1 | low: needs an engineering, PM or tests/ home first |
| `reference/metrics/calibration.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 1: tests/unit/test_calibration.cpp; docs: eng 2, research 3, other 0 | medium: code readers; wait until Round 8 repoints them |
| `reference/metrics/evaluation-view.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 1, research 2, other 0 | low: needs an engineering, PM or tests/ home first |
| `reference/metrics/metric-catalog.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 2, research 4, other 2 | low: needs an engineering, PM or tests/ home first |
| `reference/metrics/preferences.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 1, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `reference/metrics/ranking.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 2, research 3, other 0 | low: needs an engineering, PM or tests/ home first |
| `reference/mgl/README.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 1, other 1 | low: needs an engineering, PM or tests/ home first |
| `reference/mgl/coverage-matrix.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 2: tests/mgl/CMakeLists.txt, tools/repo_check/checks/docs_check.cpp; docs: eng 0, research 2, other 3 | medium: code readers; wait until Round 8 repoints them |
| `reference/mgl/grammar.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `reference/mgl/model-reference.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 4: tests/mgl/CMakeLists.txt, tests/r6/mgl_parity/parity_check.cpp, tests/r6/mgl_parity/reference_check.cpp, tools/repo_check/checks/docs_check.cpp; docs: eng 0, research 5, other 2 | medium: code readers; wait until Round 8 repoints them |
| `reference/production/daw-import-checklist.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | code 1: tests/generators/CMakeLists.txt; docs: eng 0, research 2, other 1 | medium: code readers; wait until Round 8 repoints them |
| `reference/production/midi-production-export.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 1, other 2 | low: needs an engineering, PM or tests/ home first |
| `reference/root/CONTRIBUTING.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 1, other 2 | low: needs an engineering, PM or tests/ home first |
| `reference/root/README.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 2, other 2 | low: needs an engineering, PM or tests/ home first |
| `reference/samples/README.md` | Delete (hand-off: engineering volumes 02-05, 07) | product and developer reference moved here by RP-186; not research content | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |

### `research-review-audit/`

| Path (under `docs/lab/`) | Target | Reason | Readers | Risk |
|---|---|---|---|---|
| `research-review-audit/agents-1210/a1-rc1-analysis-status.md` | T5 experiments.md | run inventory, per-entry status, spend or run check | docs: eng 0, research 1, other 0 | low |
| `research-review-audit/agents-1210/a2-xc04-05-reconciliation.md` | T5 experiments.md | run inventory, per-entry status, spend or run check | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/agents-1210/a3-disclosure-addendum-draft.md` | T3 technical-report.md | detail behind the manuscript (verification, metric validity, limitations, RC1 entry detail) | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/agents-1210/a4-offline-and-closeout-tracker.md` | T1 README.md | README body, data and sharing rules, or RC1 closeout record | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/agents-1210/a5-r8-stats-rulings-draft.md` | T10 findings-backlog.md | research positions and proposals for engineering (Round 8 asks, opportunities) | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/agents-1210/a6-r8-1102-1103-1083h-draft.md` | T10 findings-backlog.md | research positions and proposals for engineering (Round 8 asks, opportunities) | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/agents-1210/a7-r8-misc-rulings-draft.md` | T10 findings-backlog.md | research positions and proposals for engineering (Round 8 asks, opportunities) | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/agents-1210/a8-study400-plan.md` | T9 candidate-studies.md | plan to finish the 400 USD study | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/agents-1210/a9-paper-merge-map.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/c05-c20-manuscript-edits.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/consolidation-map-addendum.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 3, other 0 | low |
| `research-review-audit/continuity-oracle-proposal.md` | T9 candidate-studies.md | 400 USD study design, kit or rationale | docs: eng 0, research 1, other 0 | low |
| `research-review-audit/design-gap-routes.md` | T9 candidate-studies.md | 400 USD study design, kit or rationale | docs: eng 0, research 1, other 0 | low |
| `research-review-audit/directness-disagreements.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 1, other 0 | low |
| `research-review-audit/discordance-yield.md` | T9 candidate-studies.md | 400 USD study design, kit or rationale | docs: eng 0, research 1, other 0 | low |
| `research-review-audit/doc-count-40.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/doc-cut-decision-packet.md` | T1 README.md | README body, data and sharing rules, or RC1 closeout record | docs: eng 0, research 1, other 0 | low |
| `research-review-audit/experiments-discrepancies.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 1, other 0 | low |
| `research-review-audit/experiments-inventory-draft.md` | T5 experiments.md | run inventory, per-entry status, spend or run check | docs: eng 0, research 1, other 0 | low |
| `research-review-audit/experiments-merge-log.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 1, other 0 | low |
| `research-review-audit/g21d-key-profile.md` | Delete (hand-off: engineering / Round 8 study kit; one row in T10) | Round 8 oracle, golden and fixture inputs; named by round8/integ work inputs (not frozen) | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `research-review-audit/goldens-second-pass.md` | Delete (hand-off: engineering / Round 8 study kit; one row in T10) | Round 8 oracle, golden and fixture inputs; named by round8/integ work inputs (not frozen) | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `research/paper:docs/lab/research-review-audit/h2-h3-power-check.md` | T9 candidate-studies.md | 400 USD study design, kit or rationale | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/h3-lock-literature.md` | T9 candidate-studies.md | 400 USD study design, kit or rationale | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/lab-consolidation-map.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/ledger-audit-2026-12-09.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 1, other 0 | low |
| `research/paper:docs/lab/research-review-audit/listening-plan-owner-60min-draft.md` | T9 candidate-studies.md | 400 USD study design, kit or rationale | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/lit-sweep-2026-12.md` | T7 sources.md | literature method, sweep or register fix | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/lit-sweep-integration.md` | T7 sources.md | literature method, sweep or register fix | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/manuscript-exploratory-study-fixes.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/manuscript-fix-pass-2026-12-09.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/manuscript-repro-order-fixes.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/manuscript-study400-consistency.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/manuscript-study400-fixes.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/manuscript-tonight-fixes.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/manuscript-tonight-review.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/mg1106-amendment-001.md` | Delete (hand-off: engineering / Round 8 study kit; one row in T10) | Round 8 oracle, golden and fixture inputs; named by round8/integ work inputs (not frozen) | docs: eng 0, research 0, other 0 | low: needs an engineering, PM or tests/ home first |
| `research-review-audit/mg1106-port-rules-goldens.md` | Delete (hand-off: engineering / Round 8 study kit; one row in T10) | Round 8 oracle, golden and fixture inputs; named by round8/integ work inputs (not frozen) | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `research-review-audit/midi-frozen-vs-optimised-draft.md` | T3 technical-report.md | detail behind the manuscript (verification, metric validity, limitations, RC1 entry detail) | docs: eng 0, research 1, other 0 | low |
| `research-review-audit/midi-lane-studies-protocol.md` | Pin until X06, then delete | sha256 cited by a deviations.md item on main (36, 43, 44, 45); current bytes equal the cited sha256 | docs: eng 0, research 1, other 0 | **high**: byte-for-byte; sha256 cited in deviations.md; delete only after X06 + amendment, locator row |
| `research/paper:docs/lab/research-review-audit/midi-tooluse-evidence.md` | T9 candidate-studies.md | 400 USD study design, kit or rationale | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/midi-tooluse-literature.md` | T9 candidate-studies.md | 400 USD study design, kit or rationale | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/midi-tooluse-synthesis.md` | T9 candidate-studies.md | 400 USD study design, kit or rationale | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/midi-tooluse-traces.md` | T3 technical-report.md | detail behind the manuscript (verification, metric validity, limitations, RC1 entry detail) | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/money-wording-pass.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/option3-400-proposal.md` | T9 candidate-studies.md | 400 USD study design option 3 (split, final-n rule, cap-stop rule); funding-trigger sources | docs: eng 0, research 1, other 0 | low |
| `research/paper:docs/lab/research-review-audit/option3-400-redteam.md` | T8 reviews.md | red team; findings and dispositions | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/oracle-independence-criteria.md` | T3 technical-report.md | detail behind the manuscript (verification, metric validity, limitations, RC1 entry detail) | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/paper-package-manifest.md` | T1 README.md | README body, data and sharing rules, or RC1 closeout record | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/paper-readme-draft.md` | T1 README.md | README body, data and sharing rules, or RC1 closeout record | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/r05-design-memo.md` | T9 candidate-studies.md | 400 USD study design, kit or rationale | docs: eng 0, research 2, other 0 | low |
| `research-review-audit/r08-full-reads.md` | T7 sources.md | literature method, sweep or register fix | docs: eng 0, research 1, other 0 | low |
| `research/paper:docs/lab/research-review-audit/r08-novelty-prep.md` | T9 candidate-studies.md | 400 USD study design, kit or rationale | docs: eng 0, research 1, other 0 | low |
| `research-review-audit/r08-register-integration.md` | T4 assertionoutline.md | verdict, separation or link change per claim and reason (summary to T8) | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/r14-audit-rules-redteam.md` | T8 reviews.md | red team; findings and dispositions | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/r14-audit-rules.md` | T9 candidate-studies.md | 400 USD study design, kit or rationale | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/r14-brief-authoring.md` | T9 candidate-studies.md | 400 USD study design, kit or rationale | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/r14-corpus-licences.md` | T9 candidate-studies.md | 400 USD study design, kit or rationale | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/r14-corpus-procedure.md` | T9 candidate-studies.md | 400 USD study design, kit or rationale | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/r14-example-validation.md` | T9 candidate-studies.md | 400 USD study design, kit or rationale | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/r8-key-profile-sources.md` | Delete (hand-off: engineering / Round 8 study kit; one row in T10) | Round 8 oracle, golden and fixture inputs; named by round8/integ work inputs (not frozen) | docs: eng 0, research 0, other 0 | low: needs an engineering, PM or tests/ home first |
| `research-review-audit/r8-oracle-coverage-ruling.md` | T8 reviews.md | research review and ruling on Round 8 oracle protocols | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/r8-oracle-protocol-review-2.md` | T8 reviews.md | research review and ruling on Round 8 oracle protocols | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/r8-oracle-protocol-review.md` | T8 reviews.md | research review and ruling on Round 8 oracle protocols | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/rc1-corpus-entries-ruling-draft.md` | T5 experiments.md | run inventory, per-entry status, spend or run check | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/rc1-disclosure-register.md` | T3 technical-report.md | detail behind the manuscript (verification, metric validity, limitations, RC1 entry detail) | docs: eng 0, research 4, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rc1-fill-crosswalk.md` | T3 technical-report.md | detail behind the manuscript (verification, metric validity, limitations, RC1 entry detail) | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rc1-fill-fixes.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/rc1-supplement-block-checks.md` | T5 experiments.md | run inventory, per-entry status, spend or run check | docs: eng 0, research 2, other 0 | low |
| `research-review-audit/rc1-supplement-spend-plan.md` | Pin until X06, then delete | sha256 cited by a deviations.md item on main (36, 43, 44, 45); current bytes equal the cited sha256 | docs: eng 0, research 5, other 0 | **high**: byte-for-byte; sha256 cited in deviations.md; delete only after X06 + amendment, locator row |
| `research-review-audit/register-identity-fixes.md` | T7 sources.md | literature method, sweep or register fix | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/repro-order-wording.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev-integration-log-1.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev-integration-log-2.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev-integration-log-3.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev-redteam-fix-log-b.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev-redteam-fix-log.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev-status-2026-12-09.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 1, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev-tonight-redteam.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 1, other 0 | low |
| `research-review-audit/rev01-archive-reconciliation.md` | T7 sources.md | literature method, sweep or register fix | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev01-link-ledger.csv` | T7 sources.md | REV-01 link data | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev02-fixes-C01.md` | T4 assertionoutline.md | verdict, separation or link change per claim and reason (summary to T8) | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev02-fixes-C02.md` | T4 assertionoutline.md | verdict, separation or link change per claim and reason (summary to T8) | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev02-fixes-C03.md` | T4 assertionoutline.md | verdict, separation or link change per claim and reason (summary to T8) | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/rev02-fixes-C04.md` | T4 assertionoutline.md | verdict, separation or link change per claim and reason (summary to T8) | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev02-fixes-C05.md` | T4 assertionoutline.md | verdict, separation or link change per claim and reason (summary to T8) | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev02-fixes-C06.md` | T4 assertionoutline.md | verdict, separation or link change per claim and reason (summary to T8) | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev02-fixes-C07.md` | T4 assertionoutline.md | verdict, separation or link change per claim and reason (summary to T8) | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev02-fixes-C08.md` | T4 assertionoutline.md | verdict, separation or link change per claim and reason (summary to T8) | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev02-fixes-C09.md` | T4 assertionoutline.md | verdict, separation or link change per claim and reason (summary to T8) | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev02-fixes-C10.md` | T4 assertionoutline.md | verdict, separation or link change per claim and reason (summary to T8) | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev02-fixes-C11.md` | T4 assertionoutline.md | verdict, separation or link change per claim and reason (summary to T8) | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev02-fixes-C12.md` | T4 assertionoutline.md | verdict, separation or link change per claim and reason (summary to T8) | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev02-fixes-C13.md` | T4 assertionoutline.md | verdict, separation or link change per claim and reason (summary to T8) | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev02-fixes-C14.md` | T4 assertionoutline.md | verdict, separation or link change per claim and reason (summary to T8) | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev02-fixes-C15.md` | T4 assertionoutline.md | verdict, separation or link change per claim and reason (summary to T8) | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev02-fixes-C16.md` | T4 assertionoutline.md | verdict, separation or link change per claim and reason (summary to T8) | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev02-fixes-C17.md` | T4 assertionoutline.md | verdict, separation or link change per claim and reason (summary to T8) | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev02-fixes-C18.md` | T4 assertionoutline.md | verdict, separation or link change per claim and reason (summary to T8) | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev02-fixes-C19.md` | T4 assertionoutline.md | verdict, separation or link change per claim and reason (summary to T8) | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev02-fixes-C20.md` | T4 assertionoutline.md | verdict, separation or link change per claim and reason (summary to T8) | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/rev02-link-verdicts.csv` | T4 assertionoutline.md | per-link verdict data | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/rev02-source-audit.md` | T4 assertionoutline.md | verdict, separation or link change per claim and reason (summary to T8) | docs: eng 0, research 2, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev04-manuscript-proposals.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/rev04-x8-disclosure.md` | T3 technical-report.md | detail behind the manuscript (verification, metric validity, limitations, RC1 entry detail) | docs: eng 0, research 3, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev05-manuscript-edits.json` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/rev06-16-internal-paper-plan.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 7, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev06-leftovers-log.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev06-manuscript-edits.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev07-manuscript-edits.json` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev07-matrix-check.csv` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev08-manuscript-edits.json` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/rev08-toulmin.json` | T4 assertionoutline.md | Toulmin fields per reason | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev09-evidence-separation.csv` | T4 assertionoutline.md | per-link verdict data | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/rev09-evidence-separation.md` | T4 assertionoutline.md | verdict, separation or link change per claim and reason (summary to T8) | docs: eng 0, research 1, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev09-manuscript-proposals.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev09-narrowings.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/rev10-fidelity-and-oracles.md` | T3 technical-report.md | detail behind the manuscript (verification, metric validity, limitations, RC1 entry detail) | docs: eng 0, research 5, other 0 | low |
| `research-review-audit/rev10-round8-handoff.md` | Delete (hand-off: engineering / Round 8 study kit; one row in T10) | Round 8 oracle, golden and fixture inputs; named by round8/integ work inputs (not frozen) | docs: eng 0, research 4, other 0 | low: needs an engineering, PM or tests/ home first |
| `research-review-audit/rev11-fill-sheets.md` | T3 technical-report.md | detail behind the manuscript (verification, metric validity, limitations, RC1 entry detail) | docs: eng 0, research 2, other 0 | low |
| `research-review-audit/rev11-limitations-register.md` | T3 technical-report.md | detail behind the manuscript (verification, metric validity, limitations, RC1 entry detail) | docs: eng 0, research 2, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev11-manuscript-proposals.md` | T2 manuscript.md | manuscript text, Figure 1 or Table 1 not yet applied | docs: eng 0, research 1, other 0 | low |
| `research-review-audit/rev12-construct-checks.md` | Delete (hand-off: engineering / Round 8 study kit; one row in T10) | Round 8 oracle, golden and fixture inputs; named by round8/integ work inputs (not frozen) | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `research/paper:docs/lab/research-review-audit/rev12-manuscript-proposals.md` | T2 manuscript.md | manuscript text, Figure 1 or Table 1 not yet applied | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/rev12-metric-validity.md` | T3 technical-report.md | detail behind the manuscript (verification, metric validity, limitations, RC1 entry detail) | docs: eng 0, research 3, other 0 | low |
| `research-review-audit/rev13-reproduction-plan.md` | Pin until X06, then T9 candidate-studies.md | REV-13; section 4 tolerances fixed before any output (deviations.md item 38); sha256 2d81d5ba.. at 44ec59b40 cited by trackA-commands.md | docs: eng 0, research 6, other 0 | medium: named by a frozen or sealed record; delete leaves a locator row (commit + blob) |
| `research-review-audit/rev13-status-2026-12-09.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/rev14-candidate-studies.md` | T9 candidate-studies.md | 400 USD study design, kit or rationale | docs: eng 0, research 1, other 0 | low |
| `research-review-audit/rev14-new-study-protocol-draft.md` | T9 candidate-studies.md (becomes record 8 when frozen) | 400 USD study protocol draft; takes the 8th record slot once registered (rulings §26 item 1) | docs: eng 0, research 2, other 0 | medium: becomes a frozen record when registered; then no edits |
| `research-review-audit/rev15-artifact-manifest.md` | T1 README.md | README body, data and sharing rules, or RC1 closeout record | docs: eng 0, research 1, other 0 | low |
| `research-review-audit/rev15-fixture-scan.md` | Delete (hand-off: engineering / Round 8 study kit; one row in T10) | Round 8 oracle, golden and fixture inputs; named by round8/integ work inputs (not frozen) | docs: eng 0, research 1, other 0 | low: needs an engineering, PM or tests/ home first |
| `research/paper:docs/lab/research-review-audit/rev16-factcheck-fixes.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev16-factcheck-recheck.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev16-finish-log.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev16-new-text.md` | T2 manuscript.md | manuscript text, Figure 1 or Table 1 not yet applied | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev16-pipeline-diagram.md` | T2 manuscript.md | manuscript text, Figure 1 or Table 1 not yet applied | docs: eng 0, research 1, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev16-placement-extra.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev16-placement-factcheck.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev16-placement-log.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev16-split-log.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev16-split-map.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 1, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev17-delta-check.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev17-doi-check.md` | T7 sources.md | literature method, sweep or register fix | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev17-edits.json` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/rev17-findings.csv` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/rev17-leftover-fixes.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/rev17-leftovers.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/rev17-narrowing-count.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/rev17-remaining-checks.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/rev17-tonight-recheck.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/rev18-reconciliation.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 2, other 0 | low |
| `research/paper:docs/lab/research-review-audit/reviews-merge-log.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 1, other 0 | low |
| `research-review-audit/round8-amendments-study400.md` | T9 candidate-studies.md | 400 USD study design, kit or rationale | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/rr-replication-protocol.md` | Pin until X06, then delete | sha256 cited by a deviations.md item on main (36, 43, 44, 45); current bytes equal the cited sha256 | docs: eng 0, research 0, other 0 | **high**: byte-for-byte; sha256 cited in deviations.md; delete only after X06 + amendment, locator row |
| `research-review-audit/rulings-2026-12-10.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 6, other 0 | low |
| `research-review-audit/s6-golden-cases.md` | Delete (hand-off: engineering / Round 8 study kit; one row in T10) | Round 8 oracle, golden and fixture inputs; named by round8/integ work inputs (not frozen) | docs: eng 0, research 0, other 0 | low: needs an engineering, PM or tests/ home first |
| `research-review-audit/s9-s11-protocol-clauses.md` | T9 candidate-studies.md | 400 USD study design, kit or rationale | docs: eng 0, research 1, other 0 | low |
| `research-review-audit/songwriter-guide-edits.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/songwriter-guide-review.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/sources-md-draft.md` | T7 sources.md | literature method, sweep or register fix | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/steer12-6-research-input.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/steer12-new-idea-proposals.md` | T9 candidate-studies.md | study ideas and budget input | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/steer12-new-ideas.md` | T9 candidate-studies.md | study ideas and budget input | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/steer12-opp-01-09.md` | T10 findings-backlog.md | research positions and proposals for engineering (Round 8 asks, opportunities) | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/steer12-opp-10-18.md` | T10 findings-backlog.md | research positions and proposals for engineering (Round 8 asks, opportunities) | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/steer12-opp-19-27-and-sources.md` | T10 findings-backlog.md | research positions and proposals for engineering (Round 8 asks, opportunities) | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/steer12-reaper-automation.md` | T10 findings-backlog.md | research positions and proposals for engineering (Round 8 asks, opportunities) | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/steer12-research-input.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/steer12-state-backlog-questions.md` | T10 findings-backlog.md | research positions and proposals for engineering (Round 8 asks, opportunities) | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/steer13/r2-research-answers.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 1, other 0 | low |
| `research-review-audit/steer13/s0-engineering-input.md` | Delete | engineering's text, quoted in the steering record | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/steer13/s1-rc1-evidence.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/steer13/s13-claude-opening.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 1, other 0 | low |
| `research-review-audit/steer13/s2-midi-lane.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/steer13/s3-optimised-build-O.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/steer13/s4-round8-progress.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/steer13/s5-methods-validity.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/steer13/s6-product-direction.md` | T10 findings-backlog.md | research positions and proposals for engineering (Round 8 asks, opportunities) | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/steer13/s7-process-governance.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/steer13/s8-next-studies-budget.md` | T9 candidate-studies.md | study ideas and budget input | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/steer14/chatgpt-prompt-research-plan.md` | Delete | one-shot prompt; the steering outcome is in T8 | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/study400-brief-source-options-redteam.md` | T8 reviews.md | red team; findings and dispositions | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/study400-brief-source-options-redteam2.md` | T8 reviews.md | red team; findings and dispositions | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/study400-brief-source-options.md` | T9 candidate-studies.md | 400 USD study design, kit or rationale | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/study400-exploratory-design-redteam.md` | T8 reviews.md | red team; findings and dispositions | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/study400-exploratory-design.md` | T9 candidate-studies.md | 400 USD study design, kit or rationale | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/study400-funding-triggers-amendment-001.md` | Pin until the 400 USD study ends | sealed funding-trigger rule or sealed amendment (owner-approved, sealed by commit before A5); live for the 400 USD study after X06; owner preserve list | docs: eng 0, research 0, other 0 | **high**: sealed; byte-for-byte, no edits; live past X06 |
| `research-review-audit/study400-funding-triggers-amendment-002.md` | Pin until the 400 USD study ends | sealed funding-trigger rule or sealed amendment (owner-approved, sealed by commit before A5); live for the 400 USD study after X06; owner preserve list | docs: eng 0, research 0, other 0 | **high**: sealed; byte-for-byte, no edits; live past X06 |
| `research-review-audit/study400-funding-triggers-amendment-003-draft.md` | Delete | superseded draft; amendment 003 names it at ebbacb814 | docs: eng 0, research 0, other 0 | medium: named by a frozen or sealed record; delete leaves a locator row (commit + blob) |
| `research-review-audit/study400-funding-triggers-amendment-003.md` | Pin until the 400 USD study ends | sealed funding-trigger rule or sealed amendment (owner-approved, sealed by commit before A5); live for the 400 USD study after X06; owner preserve list | docs: eng 0, research 0, other 0 | **high**: sealed; byte-for-byte, no edits; live past X06 |
| `research-review-audit/study400-funding-triggers-amendment-004.md` | Pin until the 400 USD study ends | sealed funding-trigger rule or sealed amendment (owner-approved, sealed by commit before A5); live for the 400 USD study after X06; owner preserve list | docs: eng 0, research 0, other 0 | **high**: sealed; byte-for-byte, no edits; live past X06 |
| `research-review-audit/study400-funding-triggers.md` | Pin until the 400 USD study ends | sealed funding-trigger rule or sealed amendment (owner-approved, sealed by commit before A5); live for the 400 USD study after X06; owner preserve list | docs: eng 0, research 1, other 0 | **high**: sealed; byte-for-byte, no edits; live past X06 |
| `research-review-audit/study400-owner-packet-1.md` | T9 candidate-studies.md | 400 USD study design, kit or rationale | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/study400-readiness.md` | T9 candidate-studies.md | 400 USD study design, kit or rationale | docs: eng 0, research 1, other 0 | low |
| `research/paper:docs/lab/research-review-audit/t1-grid-redteam.md` | T8 reviews.md | red team; findings and dispositions | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/t1-report.md` | T5 experiments.md | run inventory, per-entry status, spend or run check | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/t1b-protocol.md` | Pin until X06, then delete | sha256 cited by a deviations.md item on main (36, 43, 44, 45); current bytes equal the cited sha256 | docs: eng 0, research 0, other 0 | **high**: byte-for-byte; sha256 cited in deviations.md; delete only after X06 + amendment, locator row |
| `research-review-audit/t2-order.txt` | Pin until X06, then delete | sha256 cited by a deviations.md item on main (36, 43, 44, 45); current bytes equal the cited sha256 | docs: eng 0, research 1, other 0 | **high**: byte-for-byte; sha256 cited in deviations.md; delete only after X06 + amendment, locator row |
| `research-review-audit/t4-refusal-code-check.md` | T5 experiments.md | run inventory, per-entry status, spend or run check | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/technical-report-assembly.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/technical-report-pass.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/tool-use-pilot-feasibility.md` | T9 candidate-studies.md | 400 USD study design, kit or rationale | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/tr-rev-sync-log.md` | Delete | log of applied edits; one pointer line (commit) in T8 or the README locator table | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/tr-x2-hashscope-proposals.md` | T2 manuscript.md | manuscript text, Figure 1 or Table 1 not yet applied | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/track-c1-record-check.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 1, other 0 | low |
| `research-review-audit/trackA-commands-redteam.md` | T8 reviews.md | red team; findings and dispositions | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/trackA-commands.md` | T5 experiments.md | Track A command list and tolerances (draft rev 2); reproduction record after Track A ends | docs: eng 0, research 5, other 0 | low |
| `research-review-audit/trackA-scripts/ta_files.py` | Pin until Track A ends, then delete | Track A helper scripts; sha256 pinned in trackA-commands.md (TS-2 step); Python under docs | docs: eng 0, research 0, other 0 | **high**: hash-pinned; byte-for-byte until its record closes |
| `research-review-audit/trackA-scripts/ta_json.py` | Pin until Track A ends, then delete | Track A helper scripts; sha256 pinned in trackA-commands.md (TS-2 step); Python under docs | docs: eng 0, research 0, other 0 | **high**: hash-pinned; byte-for-byte until its record closes |
| `research-review-audit/trackA-scripts/ta_paid.py` | Pin until Track A ends, then delete | Track A helper scripts; sha256 pinned in trackA-commands.md (TS-2 step); Python under docs | docs: eng 0, research 0, other 0 | **high**: hash-pinned; byte-for-byte until its record closes |
| `research-review-audit/uncounted-direct-ratings.md` | T8 reviews.md | review, audit, ruling or steering record; summary with dispositions | docs: eng 0, research 0, other 0 | low |
| `research-review-audit/x06-research-closeout-checklist.md` | T1 README.md | README body, data and sharing rules, or RC1 closeout record | docs: eng 0, research 6, other 0 | low |
| `research/paper:docs/lab/research-review-audit/x2-x4-x5-alignment.md` | T5 experiments.md | run inventory, per-entry status, spend or run check | docs: eng 0, research 0, other 0 | low |
| `research/paper:docs/lab/research-review-audit/xc28-literature-scope-question.md` | T7 sources.md | literature method, sweep or register fix | docs: eng 0, research 0, other 0 | low |

### `round6/`

| Path (under `docs/lab/`) | Target | Reason | Readers | Risk |
|---|---|---|---|---|
| `round6/e17-transition-variants/.gitattributes` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 0 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/e17-transition-variants/README.md` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 0 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/e17-transition-variants/main-01.mgl` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 0 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/e17-transition-variants/main-02.mgl` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 0 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/e17-transition-variants/main-03.mgl` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 0 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/e17-transition-variants/main-04.mgl` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 0 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/e17-transition-variants/main-05.mgl` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 0 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/e17-transition-variants/main-06.mgl` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 0 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/e17-transition-variants/main-07.mgl` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 0 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/e17-transition-variants/main-08.mgl` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 0 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/e17-transition-variants/main-09.mgl` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 0 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/e17-transition-variants/main-10.mgl` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 0 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/e17-transition-variants/main-11.mgl` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 0 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/e17-transition-variants/main-12.mgl` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 0 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/e17-transition-variants/main-13.mgl` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 0 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/e17-transition-variants/main-14.mgl` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 0 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/e17-transition-variants/main-15.mgl` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 0 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/e17-transition-variants/main-16.mgl` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 0 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/e17-transition-variants/main-17.mgl` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 0 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/e17-transition-variants/main-18.mgl` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 0 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/e17-transition-variants/main-19.mgl` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 0 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/e17-transition-variants/main-20.mgl` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 0 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/e17-transition-variants/main-21.mgl` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 0 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/e17-transition-variants/main-22.mgl` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 0 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/e17-transition-variants/main-23.mgl` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 0 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/e17-transition-variants/main-24.mgl` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 0 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/e17-transition-variants/manifest.sha256` | Pin until X06, then delete | E17 exploratory secondary plans; registered by the v2/deviation-log.md E17 row; manifest.sha256; read by e17.cpp; engineering moves bytes to tests/ unchanged | docs: eng 0, research 1, other 1 ; folder reader: tools/evidence/entries/e17.cpp, tests/r6/e17/test_e17.py | **high**: hash-pinned; byte-for-byte until its record closes |
| `round6/experiments-path-map.md` | T5 experiments.md | RP-182 old-to-new path table; named by experiments-r6.md line 8 and a v2/deviation-log.md row; delete after readers move | code 1: tests/governance/r7/no_duplicate_checks/moved.txt; docs: eng 13, research 9, other 50 | medium: named by a frozen or sealed record; delete leaves a locator row (commit + blob); readers move first (Round 8) |
| `round6/experiments-r6.md` | Record 1 | Round 6 registration (42 entries); repath.cpp fixed list; frozen.json hashes it | code 46: .claude/skills/r6-new-experiment/SKILL.md, scripts/experiments/README.md, scripts/experiments/evidence_registry.json, scripts/experiments/freeze.py +42 more; docs: eng 17, research 46, other 114 | **high**: registration file; never edited, moved or deleted (repath.cpp) |
| `round6/inventory.md` | T10 findings-backlog.md | RP-158 claims vs code; open gaps only; delete after readers move | code 7: tests/r6/hb/hb_claims_root.cpp, tests/r6/paper/claims/claims_common.py, tests/r6/pipeline/reproduce/reproduce.cpp, tests/r6/pipeline/reproduce/test_reproduce.py +3 more; docs: eng 4, research 11, other 18 | medium: code readers; wait until Round 8 repoints them |
| `round6/ledger-proposal.json` | Delete | RP-160 proposal data; delete after readers move | code 3: tests/ledger_cpp/round_diff.cmake, tools/ledger/round.cpp, tools/repo_check/checks/round6_migration.cpp; docs: eng 4, research 13, other 19 | medium: code readers; wait until Round 8 repoints them |
| `round6/ledger.json` | Delete | research work items; replaced by the README closeout record | docs: eng 0, research 1, other 10 | low |
| `round6/paper-code-mismatches.md` | T10 findings-backlog.md | paper-side fix list, mostly landed; CLAUDE.md research section names it | docs: eng 0, research 18, other 21 | low |
| `round6/power-recheck.md` | T3 technical-report.md | RP-175 power notes per entry | docs: eng 0, research 3, other 5 | low |
| `round6/prompts.md` | Pin until X06, then delete | RP-161 Spec Kit prompts; on the owner preserve list; scope header of CLAUDE.md; many code readers | code 7: tests/cli/studio/catalog/catalog_check.cpp, tests/evidence/registry/keys.txt, tests/evidence/registry/registry.cmake, tests/ledger_cpp/round_diff.cmake +3 more; docs: eng 10, research 16, other 54 | **high**: owner preserve list; byte-for-byte until X06 + amendment; readers move first (Round 8) |
| `round6/round6-plan.md` | Delete | RP-159 plan; engineering keeps its own copy; delete after readers move | code 4: tools/ledger/commands.cpp, tools/ledger/round.cpp, tools/ledger/round_amend6.cpp, tools/repo_check/checks/round6_migration.cpp; docs: eng 12, research 11, other 16 | medium: code readers; wait until Round 8 repoints them |
| `round6/tools/blocks/__init__.py` | Pin until X06, then delete | generators of experiments-r6.md and prompts.md (experiments-r6.md line 3 names r6_experiments.py); owner preserve list (tools/**) | docs: eng 1, research 1, other 0 | **high**: owner preserve list; byte-for-byte until X06 + amendment |
| `round6/tools/blocks/a0_studio_cli.py` | Pin until X06, then delete | generators of experiments-r6.md and prompts.md (experiments-r6.md line 3 names r6_experiments.py); owner preserve list (tools/**) | docs: eng 1, research 2, other 0 | **high**: owner preserve list; byte-for-byte until X06 + amendment |
| `round6/tools/blocks/a10_recorded_llm.py` | Pin until X06, then delete | generators of experiments-r6.md and prompts.md (experiments-r6.md line 3 names r6_experiments.py); owner preserve list (tools/**) | docs: eng 1, research 4, other 2 | **high**: owner preserve list; byte-for-byte until X06 + amendment |
| `round6/tools/blocks/a11_claims_alignment.py` | Pin until X06, then delete | generators of experiments-r6.md and prompts.md (experiments-r6.md line 3 names r6_experiments.py); owner preserve list (tools/**) | docs: eng 1, research 3, other 1 | **high**: owner preserve list; byte-for-byte until X06 + amendment |
| `round6/tools/blocks/a12_end_user_fixes.py` | Pin until X06, then delete | generators of experiments-r6.md and prompts.md (experiments-r6.md line 3 names r6_experiments.py); owner preserve list (tools/**) | docs: eng 1, research 3, other 0 | **high**: owner preserve list; byte-for-byte until X06 + amendment |
| `round6/tools/blocks/a13_cpp_tooling.py` | Pin until X06, then delete | generators of experiments-r6.md and prompts.md (experiments-r6.md line 3 names r6_experiments.py); owner preserve list (tools/**) | docs: eng 1, research 3, other 1 | **high**: owner preserve list; byte-for-byte until X06 + amendment |
| `round6/tools/blocks/a1_evidence_pipeline.py` | Pin until X06, then delete | generators of experiments-r6.md and prompts.md (experiments-r6.md line 3 names r6_experiments.py); owner preserve list (tools/**) | docs: eng 1, research 3, other 2 | **high**: owner preserve list; byte-for-byte until X06 + amendment |
| `round6/tools/blocks/a2_autonomous_production.py` | Pin until X06, then delete | generators of experiments-r6.md and prompts.md (experiments-r6.md line 3 names r6_experiments.py); owner preserve list (tools/**) | docs: eng 1, research 1, other 1 | **high**: owner preserve list; byte-for-byte until X06 + amendment |
| `round6/tools/blocks/a3_replay_toolsafety.py` | Pin until X06, then delete | generators of experiments-r6.md and prompts.md (experiments-r6.md line 3 names r6_experiments.py); owner preserve list (tools/**) | docs: eng 1, research 1, other 0 | **high**: owner preserve list; byte-for-byte until X06 + amendment |
| `round6/tools/blocks/a4_redteam_stats.py` | Pin until X06, then delete | generators of experiments-r6.md and prompts.md (experiments-r6.md line 3 names r6_experiments.py); owner preserve list (tools/**) | docs: eng 1, research 2, other 0 | **high**: owner preserve list; byte-for-byte until X06 + amendment |
| `round6/tools/blocks/a5_metamorphic_validity.py` | Pin until X06, then delete | generators of experiments-r6.md and prompts.md (experiments-r6.md line 3 names r6_experiments.py); owner preserve list (tools/**) | docs: eng 1, research 2, other 1 | **high**: owner preserve list; byte-for-byte until X06 + amendment |
| `round6/tools/blocks/a6_cost_critique.py` | Pin until X06, then delete | generators of experiments-r6.md and prompts.md (experiments-r6.md line 3 names r6_experiments.py); owner preserve list (tools/**) | docs: eng 1, research 3, other 1 | **high**: owner preserve list; byte-for-byte until X06 + amendment |
| `round6/tools/blocks/a8_mgl_theory.py` | Pin until X06, then delete | generators of experiments-r6.md and prompts.md (experiments-r6.md line 3 names r6_experiments.py); owner preserve list (tools/**) | docs: eng 1, research 3, other 1 | **high**: owner preserve list; byte-for-byte until X06 + amendment |
| `round6/tools/blocks/a9_agent_session_harness.py` | Pin until X06, then delete | generators of experiments-r6.md and prompts.md (experiments-r6.md line 3 names r6_experiments.py); owner preserve list (tools/**) | docs: eng 1, research 3, other 2 | **high**: owner preserve list; byte-for-byte until X06 + amendment |
| `round6/tools/build_proposal.py` | Pin until X06, then delete | generators of experiments-r6.md and prompts.md (experiments-r6.md line 3 names r6_experiments.py); owner preserve list (tools/**) | docs: eng 1, research 5, other 29 | **high**: owner preserve list; byte-for-byte until X06 + amendment |
| `round6/tools/power_recheck.py` | Pin until X06, then delete | generators of experiments-r6.md and prompts.md (experiments-r6.md line 3 names r6_experiments.py); owner preserve list (tools/**) | docs: eng 1, research 2, other 6 | **high**: owner preserve list; byte-for-byte until X06 + amendment |
| `round6/tools/r6_experiments.py` | Pin until X06, then delete | generators of experiments-r6.md and prompts.md (experiments-r6.md line 3 names r6_experiments.py); owner preserve list (tools/**) | docs: eng 1, research 7, other 1 | **high**: owner preserve list; byte-for-byte until X06 + amendment |
| `round6/tools/r6_features.py` | Pin until X06, then delete | generators of experiments-r6.md and prompts.md (experiments-r6.md line 3 names r6_experiments.py); owner preserve list (tools/**) | docs: eng 1, research 3, other 7 | **high**: owner preserve list; byte-for-byte until X06 + amendment |
| `round6/tools/r6_themes.py` | Pin until X06, then delete | generators of experiments-r6.md and prompts.md (experiments-r6.md line 3 names r6_experiments.py); owner preserve list (tools/**) | docs: eng 1, research 2, other 0 | **high**: owner preserve list; byte-for-byte until X06 + amendment |
| `round6/tools/validate_round6.py` | Pin until X06, then delete | generators of experiments-r6.md and prompts.md (experiments-r6.md line 3 names r6_experiments.py); owner preserve list (tools/**) | docs: eng 1, research 4, other 34 | **high**: owner preserve list; byte-for-byte until X06 + amendment |

### `round7/`

| Path (under `docs/lab/`) | Target | Reason | Readers | Risk |
|---|---|---|---|---|
| `round7/baseline-readiness-note.md` | T8 reviews.md | readiness note that replaced certificate B | docs: eng 0, research 6, other 0 | low |
| `round7/certificate-b-checklist-2026-12-09.md` | T8 reviews.md | working list; outcome only | docs: eng 0, research 0, other 0 | low |
| `round7/equivalence-review-2026-12-08.md` | T8 reviews.md | MG-962 equivalence check; deviations.md line 210 cites it (resolves by SHA 7528259ff) | docs: eng 1, research 6, other 0 | medium: named by a frozen or sealed record; delete leaves a locator row (commit + blob) |
| `round7/inventory-review.md` | T8 reviews.md | Round 7 review, done | docs: eng 2, research 2, other 0 | low |
| `round7/plan-v3-review.md` | T8 reviews.md | Round 7 review, done | docs: eng 3, research 1, other 3 | low |
| `round7/python-simplification-input.md` | T10 findings-backlog.md | input to Round 7, done | docs: eng 2, research 3, other 0 | low |
| `round7/residual-python-baseline.md` | Delete | test baseline, not prose; CTest governance.r7_residual_python reads it; delete after readers move | code 3: tests/r6/e15/residual_e15.py, tests/r6/r7/residual_template.py, tests/r6/runner/residual_python.cmake; docs: eng 3, research 4, other 58 | medium: code readers; wait until Round 8 repoints them |
| `round7/run-readiness-matrix-2026-12-08.md` | T5 experiments.md | per-entry run status | docs: eng 0, research 10, other 0 | low |
| `round7/study-draft.md` | T9 candidate-studies.md | Round 7 study sketches | docs: eng 1, research 4, other 0 | low |
| `round7/x38-verification-2026-12-08.md` | T5 experiments.md | X38 regenerated-corpus check (deviation items 23-25) | docs: eng 0, research 3, other 0 | low |

### `round8/`

| Path (under `docs/lab/`) | Target | Reason | Readers | Risk |
|---|---|---|---|---|
| `round8/inventory-review.md` | T8 reviews.md | review of the Round 8 inventory draft | docs: eng 2, research 0, other 0 | low |
| `round8/oracle-independence.md` | T3 technical-report.md | verification rules R1-R7, after the Round 8 oracle work | docs: eng 2, research 7, other 0 | low |

### `songs/`

| Path (under `docs/lab/`) | Target | Reason | Readers | Risk |
|---|---|---|---|---|
| `songs/TRIAL.md` | T11 songwriter-guide.md | song trial 1, measured H vs E notes; [SCR] | docs: eng 2, research 4, other 10; [SCR] | medium: song-craft register cites it (governance.round5_research); repoint first |
| `songs/build.py` | Delete | one-off build script | docs: eng 1, research 2, other 3 | low |
| `songs/fit.py` | Delete | metric prototype, ported to C++; provenance strings in src/ and tests/; [SCR] | code 10: include/midigenesis/analysis/metric_registry.h, include/midigenesis/mgl/theme_follow.h, src/analysis/metric_registry.cpp, src/analysis/metric_song.cpp +6 more; docs: eng 11, research 9, other 17; [SCR] | medium: code readers; wait until Round 8 repoints them |
| `songs/folk_hill_road_E.mgl` | Delete (hand-off: tests/fixtures) | X1 census inputs; engineering moves bytes unchanged (hashes_v1/v2.tsv) | code 2: tests/fixtures/x1_census/hashes_v1.tsv, tests/fixtures/x1_census/hashes_v2.tsv; docs: eng 0, research 1, other 0 ; folder reader: tests/cmake/x1_census.cmake | medium: code readers; wait until Round 8 repoints them |
| `songs/folk_hill_road_H.mgl` | Delete (hand-off: tests/fixtures) | X1 census inputs; engineering moves bytes unchanged (hashes_v1/v2.tsv) | code 2: tests/fixtures/x1_census/hashes_v1.tsv, tests/fixtures/x1_census/hashes_v2.tsv; docs: eng 0, research 2, other 0 ; folder reader: tests/cmake/x1_census.cmake | medium: code readers; wait until Round 8 repoints them |
| `songs/lofi_window_seat_E.mgl` | Delete (hand-off: tests/fixtures) | X1 census inputs; engineering moves bytes unchanged (hashes_v1/v2.tsv) | code 2: tests/fixtures/x1_census/hashes_v1.tsv, tests/fixtures/x1_census/hashes_v2.tsv; docs: eng 0, research 1, other 0 ; folder reader: tests/cmake/x1_census.cmake | medium: code readers; wait until Round 8 repoints them |
| `songs/lofi_window_seat_H.mgl` | Delete (hand-off: tests/fixtures) | X1 census inputs; engineering moves bytes unchanged (hashes_v1/v2.tsv) | code 2: tests/fixtures/x1_census/hashes_v1.tsv, tests/fixtures/x1_census/hashes_v2.tsv; docs: eng 0, research 2, other 0 ; folder reader: tests/cmake/x1_census.cmake | medium: code readers; wait until Round 8 repoints them |
| `songs/midi/folk_hill_road_E_s1.mid` | Delete | committed outputs; the census regenerates its own | docs: eng 0, research 1, other 0 | low |
| `songs/midi/folk_hill_road_H_s1.mid` | Delete | committed outputs; the census regenerates its own | docs: eng 0, research 1, other 0 | low |
| `songs/midi/lofi_window_seat_E_s1.mid` | Delete | committed outputs; the census regenerates its own | docs: eng 0, research 1, other 0 | low |
| `songs/midi/lofi_window_seat_H_s1.mid` | Delete | committed outputs; the census regenerates its own | docs: eng 0, research 1, other 0 | low |
| `songs/midi/pop_paper_planes_E_s1.mid` | Delete | committed outputs; the census regenerates its own | docs: eng 0, research 1, other 0 | low |
| `songs/midi/pop_paper_planes_H_s1.mid` | Delete | committed outputs; the census regenerates its own | docs: eng 0, research 1, other 0 | low |
| `songs/midi/synthwave_night_drive_E_s1.mid` | Delete | committed outputs; the census regenerates its own | docs: eng 0, research 1, other 0 | low |
| `songs/midi/synthwave_night_drive_H_s1.mid` | Delete | committed outputs; the census regenerates its own | docs: eng 0, research 1, other 0 | low |
| `songs/pop_paper_planes_E.mgl` | Delete (hand-off: tests/fixtures) | X1 census inputs; engineering moves bytes unchanged (hashes_v1/v2.tsv) | code 2: tests/fixtures/x1_census/hashes_v1.tsv, tests/fixtures/x1_census/hashes_v2.tsv; docs: eng 0, research 1, other 0 ; folder reader: tests/cmake/x1_census.cmake | medium: code readers; wait until Round 8 repoints them |
| `songs/pop_paper_planes_H.mgl` | Delete (hand-off: tests/fixtures) | X1 census inputs; engineering moves bytes unchanged (hashes_v1/v2.tsv) | code 2: tests/fixtures/x1_census/hashes_v1.tsv, tests/fixtures/x1_census/hashes_v2.tsv; docs: eng 0, research 2, other 0 ; folder reader: tests/cmake/x1_census.cmake | medium: code readers; wait until Round 8 repoints them |
| `songs/synthwave_night_drive_E.mgl` | Delete (hand-off: tests/fixtures) | X1 census inputs; engineering moves bytes unchanged (hashes_v1/v2.tsv) | code 2: tests/fixtures/x1_census/hashes_v1.tsv, tests/fixtures/x1_census/hashes_v2.tsv; docs: eng 0, research 1, other 0 ; folder reader: tests/cmake/x1_census.cmake | medium: code readers; wait until Round 8 repoints them |
| `songs/synthwave_night_drive_H.mgl` | Delete (hand-off: tests/fixtures) | X1 census inputs; engineering moves bytes unchanged (hashes_v1/v2.tsv) | code 2: tests/fixtures/x1_census/hashes_v1.tsv, tests/fixtures/x1_census/hashes_v2.tsv; docs: eng 0, research 2, other 0 ; folder reader: tests/cmake/x1_census.cmake | medium: code readers; wait until Round 8 repoints them |

### `songs2/`

| Path (under `docs/lab/`) | Target | Reason | Readers | Risk |
|---|---|---|---|---|
| `songs2/NOTES.md` | T11 songwriter-guide.md | song trial 2; [SCR] | docs: eng 1, research 2, other 8; [SCR] | medium: song-craft register cites it (governance.round5_research); repoint first |
| `songs2/boombap_corner_light_E.mgl` | Delete (hand-off: tests/fixtures) | X1 census inputs; engineering moves bytes unchanged (hashes_v1/v2.tsv) | code 2: tests/fixtures/x1_census/hashes_v1.tsv, tests/fixtures/x1_census/hashes_v2.tsv; docs: eng 0, research 1, other 0 ; folder reader: tests/cmake/x1_census.cmake | medium: code readers; wait until Round 8 repoints them |
| `songs2/boombap_corner_light_H.mgl` | Delete (hand-off: tests/fixtures) | X1 census inputs; engineering moves bytes unchanged (hashes_v1/v2.tsv) | code 2: tests/fixtures/x1_census/hashes_v1.tsv, tests/fixtures/x1_census/hashes_v2.tsv; docs: eng 0, research 2, other 0 ; folder reader: tests/cmake/x1_census.cmake | medium: code readers; wait until Round 8 repoints them |
| `songs2/build.py` | Delete | one-off build script | docs: eng 1, research 1, other 3 | low |
| `songs2/cinematic_first_light_E.mgl` | Delete (hand-off: tests/fixtures) | X1 census inputs; engineering moves bytes unchanged (hashes_v1/v2.tsv) | code 2: tests/fixtures/x1_census/hashes_v1.tsv, tests/fixtures/x1_census/hashes_v2.tsv; docs: eng 0, research 1, other 0 ; folder reader: tests/cmake/x1_census.cmake | medium: code readers; wait until Round 8 repoints them |
| `songs2/cinematic_first_light_H.mgl` | Delete (hand-off: tests/fixtures) | X1 census inputs; engineering moves bytes unchanged (hashes_v1/v2.tsv) | code 2: tests/fixtures/x1_census/hashes_v1.tsv, tests/fixtures/x1_census/hashes_v2.tsv; docs: eng 0, research 2, other 0 ; folder reader: tests/cmake/x1_census.cmake | medium: code readers; wait until Round 8 repoints them |
| `songs2/collide.py` | Delete | one-off; [SCR] | docs: eng 2, research 1, other 1; [SCR] | medium: song-craft register cites it (governance.round5_research); repoint first |
| `songs2/deephouse_after_hours_E.mgl` | Delete (hand-off: tests/fixtures) | X1 census inputs; engineering moves bytes unchanged (hashes_v1/v2.tsv) | code 2: tests/fixtures/x1_census/hashes_v1.tsv, tests/fixtures/x1_census/hashes_v2.tsv; docs: eng 0, research 1, other 0 ; folder reader: tests/cmake/x1_census.cmake | medium: code readers; wait until Round 8 repoints them |
| `songs2/deephouse_after_hours_H.mgl` | Delete (hand-off: tests/fixtures) | X1 census inputs; engineering moves bytes unchanged (hashes_v1/v2.tsv) | code 2: tests/fixtures/x1_census/hashes_v1.tsv, tests/fixtures/x1_census/hashes_v2.tsv; docs: eng 0, research 2, other 0 ; folder reader: tests/cmake/x1_census.cmake | medium: code readers; wait until Round 8 repoints them |
| `songs2/melody.py` | Delete | prototype; comment reader; [SCR] | code 1: tests/unit/test_analysis.cpp; docs: eng 5, research 2, other 6; [SCR] | medium: code readers; wait until Round 8 repoints them |
| `songs2/midi/boombap_corner_light_E_s1.mid` | Delete | committed outputs; the census regenerates its own | docs: eng 0, research 1, other 0 | low |
| `songs2/midi/boombap_corner_light_H_s1.mid` | Delete | committed outputs; the census regenerates its own | docs: eng 0, research 1, other 0 | low |
| `songs2/midi/cinematic_first_light_E_s1.mid` | Delete | committed outputs; the census regenerates its own | docs: eng 0, research 1, other 0 | low |
| `songs2/midi/cinematic_first_light_H_s1.mid` | Delete | committed outputs; the census regenerates its own | docs: eng 0, research 1, other 0 | low |
| `songs2/midi/deephouse_after_hours_E_s1.mid` | Delete | committed outputs; the census regenerates its own | docs: eng 0, research 1, other 0 | low |
| `songs2/midi/deephouse_after_hours_H_s1.mid` | Delete | committed outputs; the census regenerates its own | docs: eng 0, research 1, other 0 | low |
| `songs2/midi/neosoul_slow_hours_E_s1.mid` | Delete | committed outputs; the census regenerates its own | docs: eng 0, research 1, other 0 | low |
| `songs2/midi/neosoul_slow_hours_H_s1.mid` | Delete | committed outputs; the census regenerates its own | docs: eng 0, research 1, other 0 | low |
| `songs2/neosoul_slow_hours_E.mgl` | Delete (hand-off: tests/fixtures) | X1 census inputs; engineering moves bytes unchanged (hashes_v1/v2.tsv) | code 2: tests/fixtures/x1_census/hashes_v1.tsv, tests/fixtures/x1_census/hashes_v2.tsv; docs: eng 0, research 1, other 0 ; folder reader: tests/cmake/x1_census.cmake | medium: code readers; wait until Round 8 repoints them |
| `songs2/neosoul_slow_hours_H.mgl` | Delete (hand-off: tests/fixtures) | X1 census inputs; engineering moves bytes unchanged (hashes_v1/v2.tsv) | code 2: tests/fixtures/x1_census/hashes_v1.tsv, tests/fixtures/x1_census/hashes_v2.tsv; docs: eng 0, research 2, other 1 ; folder reader: tests/cmake/x1_census.cmake | medium: code readers; wait until Round 8 repoints them |

### `docs/lab/` top level

| Path (under `docs/lab/`) | Target | Reason | Readers | Risk |
|---|---|---|---|---|
| `.gitignore` | Delete (hand-off: root .gitignore) | /pdf rule moves to the root .gitignore | docs: eng 0, research 3, other 0 | low: needs an engineering, PM or tests/ home first |
| `README.md` | Delete (hand-off: engineering volume; research rows to T1) | lab-wide index with engineering rows and the MG-255 discovery-lab guide | docs: eng 0, research 8, other 4 | low: needs an engineering, PM or tests/ home first |
| `ai-songwriting-agenda.md` | T9 candidate-studies.md | research agenda; [SCR] | code 1: src/analysis/metric_song.cpp; docs: eng 5, research 2, other 5; [SCR] | medium: code readers; wait until Round 8 repoints them |
| `clean.md` | T8 reviews.md | cleanup proposal of 2026-12-07 and outcome | docs: eng 1, research 3, other 0 | low |
| `engine-cookbook.md` | T11 songwriter-guide.md | measured engine sweep; [SCR] | code 1: src/evolution/melody_guards.cpp; docs: eng 2, research 1, other 5; [SCR] | medium: code readers; wait until Round 8 repoints them |
| `engineering-plan.md` | T10 findings-backlog.md | historical proposals of 2026-12-02 | code 4: include/midigenesis/composer/album.h, include/midigenesis/composer/album_metrics.h, src/analysis/metric_song.cpp, src/evolution/melody_guards.cpp; docs: eng 10, research 7, other 43; [SCR] | medium: code readers; wait until Round 8 repoints them |
| `keep_songs.py` | Delete | becomes mg_evidence keep-songs (R8-50) | docs: eng 1, research 13, other 5 | low |
| `literature-llm-composition.md` | Delete | superseded by the paper's literature records; [SCR] | docs: eng 1, research 12, other 1; [SCR] | medium: song-craft register cites it (governance.round5_research); repoint first |
| `macos.md` | Delete (hand-off: engineering) | Mac session channel; engineering-owned in practice | code 39: .github/macos/known-build-failures.txt, .github/macos/known-test-failures-core.txt, .github/macos/known-test-failures-qt.txt, .github/workflows/macos-ci.yml +35 more; docs: eng 3, research 4, other 0 | medium: code readers; wait until Round 8 repoints them |
| `mcp-trial.md` | T3 technical-report.md | exploratory observations; [SCR] | code 2: src/evolution/melody_guards.cpp, tools/repo_check/checks/round5_research.cpp; docs: eng 2, research 12, other 11; [SCR] | medium: code readers; wait until Round 8 repoints them |
| `pipeline-map.md` | Delete | historical map at a52136ad; [SCR] | docs: eng 1, research 2, other 1; [SCR] | medium: song-craft register cites it (governance.round5_research); repoint first |
| `production-strategy.md` | T11 songwriter-guide.md | song and album strategy; [SCR] | code 2: include/midigenesis/orchestration/batch_campaign.h, tests/tools/real_validation.cpp; docs: eng 5, research 7, other 10; [SCR] | medium: code readers; wait until Round 8 repoints them |
| `promoted.json` | Delete (hand-off: engineering) | MG-255 preset data | code 2: tests/catalog/CMakeLists.txt, tests/tools/lab_tool.cpp; docs: eng 1, research 2, other 5 | medium: code readers; wait until Round 8 repoints them |
| `research-review.md` | T8 reviews.md | advisory review text, quoted as a dated record | docs: eng 0, research 27, other 0 | low |
| `songwriter-guide.md` | T11 songwriter-guide.md (is the topic file) | kept; read by songwriter_guide_check.cpp and prompt_kit.cpp | code 3: include/midigenesis/arrange/register_planner.h, src/orchestration/prompt_kit.cpp, tests/core_standalone/songwriter_guide_check.cpp; docs: eng 1, research 18, other 6; [SCR] | medium: code readers; wait until Round 8 repoints them |

## 5. Where this map differs from the earlier plans

1. **Scope grew.** `research-review-audit/` has 214 tracked files now (84 at f0037281d, when the addendum was written).
   About 130 files are mapped here for the first time: the `agents-1210/` drafts, `steer12-*`, `steer13/`, `steer14/`,
   the `study400-*` and `r14-*` study kit, the RC1 supplement, T1/T1b/T2/RR and Track A files, and the late REV logs.
2. **New byte-preserved files** (section 1). The earlier maps predate deviation items 36 and 43-45 and the sealed
   funding rule. The five deviation-pinned files and the five funding-trigger files must not be edited or merged. Their
   current bytes match the cited sha256 values (checked 2026-12-10).
3. **`round6/prompts.md` and `round6/tools/**`** were "delete after readers move" in the lab map. Here they are pinned
   until X06 per the owner preserve list, and then deleted after readers move.
4. **[SCR] correction.** `engineering-plan.md` is also cited by the song-craft register (the lab map did not mark it).
   Twenty research paths in all; the register must be repointed before any of them goes.
5. **`eng-support/redteam-verification.md`** is not a registration path (section 1), but a frozen contract cites it in
   a sentence and a `v2/deviation-log.md` row names it. Merge into T8 with a locator row.
6. **"Hand off"** of the earlier maps is written here as "Delete (hand-off: X)", to keep to the three target kinds.
   The content and destination are unchanged, except `agents/steering/2026-12-06.md` (owner steering record), which
   goes to T8 rather than to PM role material.

## 6. Open questions

1. **Funding-trigger files during the 400 USD study.** (a) Recommended: when the study protocol is frozen, it quotes
   the sealed rule and amendments 001-004 verbatim with their commits and sha256; with an owner amendment the five files
   then retire (bytes at named commits, locator rows), and research stays at 19. (b) Keep them as files until the study
   ends: 24 research files, packet total 39, at the cap. Amendment 003's draft is deleted either way (superseded;
   amendment 003 names it at ebbacb814).
2. **Deviation-pinned protocols.** Please confirm that rulings §26 item 3 covers `rc1-supplement-spend-plan.md`,
   `midi-lane-studies-protocol.md`, `t2-order.txt`, `t1b-protocol.md` and `rr-replication-protocol.md`. If not, they
   become records and the end state is 24.
3. **The 167 hand-offs** need homes outside the research set. `reference/` (67) and `cycles/` (32) are the largest.
   They do not change research's 19, but they decide whether the whole docs set fits the 39-file cap. Engineering and
   the PM decide.
4. **Live files merge last:** `rulings-2026-12-10.md` (named in `deviations.md` on main), `doc-cut-decision-packet.md`,
   `x06-research-closeout-checklist.md`, `agents-1210/a4-offline-and-closeout-tracker.md`, `study400-readiness.md` and
   the open REV and steering files. They merge at the X06 closeout, not before.
5. **Track A.** `trackA-commands.md` is still a draft ("Not frozen"). If research freezes it before Track A runs, it
   joins the pinned set until the Track A record exists, then merges into T5.
