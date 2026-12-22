# Guides, stated limits and old plan text: RP-756, RP-766, RP-774, RP-693, RP-658 (2026-12-22 EST)

Checked against `origin/main` at 39b9708eaf (3,922 ledger records) and `research/paper` at 6b94e0db2. This was a reading check: no build, test
or program was run. A test named below exists and is registered; "passed" is only used for an MG id whose ledger state is `pass`. One row per
finding is in [rp-guides-limits.tsv](rp-guides-limits.tsv). Line numbers are those of `origin/main` unless a research file is named.

| Item | Result | Short reason |
|---|---|---|
| RP-756 stale guides | needs an edit (2, engineering files); 2 covered by MG-1869 and MG-2338 (both pending) | MG-3530 passed, but both sentences it was meant to settle are still wrong |
| RP-766 historical records | met, with one gap in an engineering file | the papers give the count and call the trial exploratory; records state pin and "not a commitment" |
| RP-774 product limits | met | all seven limits are still stated; the deletion test exists and MG-3533 passed |
| RP-693 old plan text | needs an edit (engineering files); the research index is corrected here | 294 of 350 states in the old plan differ from the ledger |
| RP-658 scope, hard and soft rules | needs engineering; the scope part is covered by MG-1869 (pending), whose own text is out of date | the rule report for engines exists in the core but no command, tool or window calls it |

## Statements that are false on main today, with new text

All these files belong to engineering. Nothing here was edited.

1. **`docs/guides/troubleshooting.md:125-126` and `:260-261`** (RP-756). Old: "Fewer tests than expected (no `governance.*` or `oracle.*` tests), only
   when you build MidiGenesis from source: CMake did not find Python 3.10 or newer when it configured, so those optional developer checks were not
   registered." Only part of the `governance.*` tests sit behind the Python condition (`tests/governance/CMakeLists.txt:8`); the `oracle.*` tests do not
   (`tests/catalog/CMakeLists.txt:87-91`, `tests/oracles/CMakeLists.txt:91`). New: "Fewer `governance.*` tests than expected, only when you build
   MidiGenesis from source: CMake did not find Python 3.10 or newer when it configured, so the checks that need Python were not registered. The other
   `governance.*` tests and the `oracle.*` tests need no Python."
2. **`docs/guides/professional.md:598`** (RP-756). Old: "Paths with non-ASCII characters may not be accepted by FluidSynth's SoundFont loader on Windows."
   Since MG-1429 (passed) the studio tries the path as given, its short form and the system code page (`src/qt/fluidsynth_loader.cpp:369-403`). New:
   "On Windows the studio tries several spellings of a SoundFont path with non-ASCII characters. If FluidSynth opens none of them, the studio names the
   character that caused it (`soundfont.path_encoding`); move the file to a folder with plain letters."
3. **`docs/guides/ai-composer.md:467`** (RP-756). Old: "The guide describes main as of 2026-12-01. Per-edit undo changes (MG-342 amendment) are not covered
   here." The page was last changed on 2026-12-21. New: "Every edit you make in the studio is its own undo step, even when several edits are saved together."
   (`src/gui/document.h:279-281`). The undo part is MG-1869 AC-5; no open id covers the date.
4. **`docs/architecture/threat-register.json`, T01 and T20** (RP-756). MG-150, MG-159 and MG-166 are "planned" there and `pass` in the ledger. MG-2338 is open for
   this. Candidate tests to cite: `test_mgl_semantic::manifestCases`, `test_mgl_patch::locksRefuseAndLeaveScoreUnchanged`, `test_mgl_patch::parserFuzz`,
   `cli.mgl_fuzz_corpus`. Engineering must judge whether they prove the full mitigation.
5. **`README.md:45-46`** (found on the way). Old: "3597 records" and "2317 backlog". New: "3922 records" and "2642 backlog". The check `claims-docs readme-status`
   exists, but no CMake test file registers it.
6. **`docs/README.md:78, 106-116, 126`** (found on the way). It says 292 strategies, Round 6 as the latest and 869 records. Line 306 of the same page says 299.
   New: delete this copied status text and link to `README.md#status`. The count check does not read this page (`docs_check.cpp:65-68`).
7. **`CONTRIBUTING.md:8-9, 30` and `docs/README.md:209-210`** (found on the way). Old: "MidiGenesis targets native Windows x64 only" and "WSL, MinGW and 32-bit kits are
   refused at configure." `CMakeLists.txt:18-39` accepts Linux x64 and macOS arm64 as development platforms and refuses only MinGW and 32-bit. New:
   "Native Windows x64 is the primary platform. Linux x64 and macOS arm64 are development platforms. MinGW and 32-bit kits are refused at configure."
8. **`docs/README.md:229-230`** (found on the way). Old: "Most repository rules are Python checks registered in CTest." Lines 245-247 of the same page say they are
   `mg_repo_check` subcommands. New: "Most repository rules are C++ checks (`mg_repo_check`) registered in CTest; a few need Python 3.10+."
9. **`docs/lab/engineering/autocreator.md:5` and its state column (99-448)** (RP-693). Old: "This is the active Round 6 engineering specification". New: "This is the
   Round 6 engineering specification of 2026-12-06. Its state column is not updated; `.autonomy/ledger.json` holds the current state."
   `docs/lab/engineering/README.md:16, 31` also call it active.
10. **`docs/lab/engineering/release/quality-gate.md:33, 36`** (RP-693). O1 (real-model runs) and O4 (DAW imports) read "blocked (no owner evidence)" or similar, while MG-181,
    MG-298, MG-375, MG-496 and the REAPER import (MG-104, MG-295) are recorded. The page is generated and has a base revision but no date. New: add "Recorded at base
    revision 1a4694c; later runs are not counted here."

## Old plan text, labelled (RP-693)

- **Implemented:** drum energy responds from 0.1 to 0.4 (`core.r6_energy_response`, MG-653 passed); fractional values are not cut silently
  (`cli.r6_param_integrity`); semantic merge check (`core.r6_semantic_merge`, MG-745 passed); operator replay (MG-740 passed). The requested energy and density
  runs exist as these tests. They were not run for this check.
- **Intent only:** the nightly Debug proposal. `windows-ci.yml:7, 454, 510` still builds Debug on every push.
- **Superseded or historical:** native inference (its page is no longer on main) and the final-reconciliation page (dated header, not on main).
- **Counts:** 299 strategies and 59 genre profiles today (`README.md:28`, `strategies.md:647`); the papers' 292 and 52 are correct for the pinned build.
- **Still a limit:** a valid MIDI export can drop controls (MG-2118 and MG-3916, pending).

## Scope and rules (RP-658)

- **Rules.** `include/midigenesis/generators/engine_rules.h` labels rules hard or soft with counts (MG-2128, passed), but only its test uses it. People see such
  counts only in the counterpoint tool with `show_rules` (`melody_tools.cpp:418-437`). **Ask for engineering:** show the report in `midigenesis catalog ID`
  and in the MCP generator result. Test: a planted out-of-scale note raises the soft count by one and leaves the hard count at zero. No open id was found.
- **Named failure.** `melody.constrained` without anchors names the smallest set of clashing limits (MG-2239, passed). It does not say what to relax, and the anchored
  route and other engines give one general sentence.
- **Traditions.** An unknown genre word is announced (`preset_alias.cpp:180`), and the scope is stated (`engines.md:1117`, `midigenesis aliases`). No guide says that keys and
  engines use twelve-tone scales. MG-1869 AC-3 should ask for that, with 59 profiles instead of 52, and should mention `TUNING`: since MG-1424 (passed) a plan can
  name a tuning and the exported MIDI plays it (`docs/mgl/README.md:294-309`). The finding "only hand-drawn pitch bend leaves 12-TET" is no longer true.

## Proposed for the paper lead (not edited)

Manuscript limitations 3 and 9 are right for the pinned build. Technical report Table T2 lacks two later changes: the announced preset fallback (MG-634, MG-3743) and
the tuning table (MG-1424). Neither changes a result. Exact rows are in the TSV.

## Changed and not checked

- Changed: `docs/lab/README.md`, two places that called `autocreator.md` the active plan. The copy on main has the same two sentences.
- Not checked: whether any test passes today, FluidSynth on a real non-ASCII path, the other guide sections, and records outside this repository.
