# Loop s: reproducibility, study files, hashing and fixtures

15 items, one row each in `rp-loop-s.tsv`: covered 4, duplicate 3, needs-run 2, needs-engineering 2, not-worth-it 2,
owner 1, met 1. Code was read on origin/main 39b9708eaf, papers and records on research/paper da46149ae2. No product
program was run. Gaps already in `rp-loop-handoff.md` are not repeated.

## 1. Real gaps

1. **Half of the "lost" X8 record is in the repository.** `tests/fixtures/r6/spend_safety/mg286/cells.jsonl` has sha256
   `838bf158...99941bb`, the hash that `paper/exp/x8-results.json:2730` gives for the Claude input. Recounted from it:
   Claude direct 54 accepted (12 after one repair, 42 after two) and 2 failed; Claude with tools 55 accepted (14 with no
   repair, 41 after one); 6 of those 14 made tool calls; 86 tool calls in all. Every number equals the paper. Only the Qwen
   half is lost. `manuscript.md:792-796, 812-814` says none of it can be re-checked. Deviation 23 also missed this file.
   That file must not be edited; an appended item is for the research lead.
2. **A decimal tempo can change with the user's language settings on Linux and macOS** (task E1). No id found.
3. **No recorded rebuild with equal bytes and no recorded 132-output run on a second machine** (protocols P1 and P2).
4. **Four of 12 script hashes in `paper/artifact-manifest.json` differ at HEAD** (`x12_run.py`, `x3_run.py`, `x567_run.py`,
   `posthoc_x3_levels.py`, changed 2026-12-05). At 8bd57d25e5 all 12 scripts and both inputs match. The manifest should name
   that commit. All 11 X1-X7 output hashes were found in the private results repository (`paper-cited/paper-exp`).

## 2. Engineering tasks

**E1 (RP-720): numbers must not depend on the locale.** Qt sets the C locale from the user's settings on Linux and macOS
(from memory of Qt's documentation, not tested here). No source file sets it back after the application object:
`src/cli_ws/main.cpp:54`, `src/cli_ws/mcp_main.cpp:86`, `src/gui/main.cpp:19`, `src/visualhost/main.cpp:134`. With a decimal
comma, `strtod` would read "92.5 BPM" as 92 with no message (`src/composer/brief.cpp:297`; `--tempo` at
`src/cli_ws/ws_cli.cpp:1990` and `:2017`). Change: call `setlocale(LC_NUMERIC, "C")` directly after each application object.
*Acceptance test (Linux CI):* `midigenesis_ws compose` with "92.5 BPM" gives the same tempo and MIDI hash under de_DE.UTF-8
and under C. Planted failure: without the call the tempo is 92 and the test fails. If the locale is not installed, the test
reports not run. If the planted case does not fail, the premise is wrong and the task closes.

**E2 (RP-481): the run manifest names the machine type.** `runEnvironment` (`tools/evidence/run.cpp:169-215`) records Python,
Git and variables, but no operating system, processor type or C runtime. The paper says output depends on the C runtime
(limitation 10). `runtimeRecord` (`tools/evidence/bundle.cpp:244`) already reads it for bundles and the freeze record.
Change: add the system name and version, processor type and that runtime record to `run_environment`, which reproduction
comparisons already leave out. Record no computer name. *Acceptance test:* a new manifest has the four fields; a planted
unreadable runtime is written as unknown, not left out; two runs that differ only there still compare equal; old manifests are
read as before. Related but different: MG-1747 (freeze record), MG-3486 (build record).

## 3. Run protocols (offline, no paid calls)

**P1 (RP-438), two clean builds.** Input: one main commit that passed the gate. Start the manual `windows-ci` job with
`repro = true` (job `repro-release`, 2-4 hours). Count: 1 run, 2 builds; no seed. Pass: the job's compare step finds both
manifests equal. If not, list each differing file. Keep `compare.txt` and both manifests; CI deletes them after 30 days.

**P2 (RP-541), second machine.** Input: the same commit built on the Mac (arm64) and on Linux. Command:
`cmake -DMG=<midigenesis> -DROOT=<source> -DTABLE=<source>/tests/fixtures/x1_census/hashes_v2.tsv -DWORK=<empty folder>
-P tests/cmake/x1_census.cmake`. Count: 132 outputs, seeds 1-3. Run the planted check `x1_census_negative.cmake` first; it
must pass. Pass: `OK 132 outputs`. Otherwise report the number of mismatches and the first different event of each. Record
commit, compiler, system and processor type. Linux on the same PC counts as another toolchain, not another machine. The table
belongs to the current main build, so this says nothing about the paper's pinned build.

## 4. Wrong or stale paper sentences (manuscript not edited)

| Where | Old text | New text |
|---|---|---|
| manuscript 44 | "by a record since lost, 58 needed a second validator-guided repair" | "58 needed a second validator-guided repair (the 42 Claude cases re-checked, the 16 Qwen cases from a record since lost)" |
| manuscript 793-796 | "The raw MG-286 record was found missing from disk on 2026-12-07 (deviation 23). No committed result file holds these counts, so they can no longer be re-verified." | "The raw MG-286 record was found missing from disk on 2026-12-07 (deviation 23). A byte-identical copy of its Claude half is committed as a test fixture (`tests/fixtures/r6/spend_safety/mg286/cells.jsonl`), and the Claude counts were re-checked from it. The Qwen counts can no longer be re-verified." |
| manuscript 796-797 | "Those cannot be recomputed either, because their inputs are gone." | "Those cannot be recomputed in full either, because 183 of their 187 inputs are gone." |
| manuscript 812-814, last column | "lost raw record only; cannot be re-checked" | "Claude: re-checked from the committed copy; Qwen: lost raw record only" |
| manuscript 914, 1537 | "58 (a count from the raw record, which was lost and cannot be re-checked)" | "58 (42 Claude, re-checked; 16 Qwen, from a lost record)" |
| manuscript 1596 | "(a count from the lost raw record; Section 5.8)" | "(the Claude count re-checked, the Qwen count from the lost record; Section 5.8)" |
| manuscript 1607-1608 | "counts from the lost raw record" | "Claude counts re-checked, Qwen counts from the lost raw record" |
| manuscript 1793-1795 | "The repair-turn split (48, 77, 58), the tool-call counts, the 125 (48 + 77) accepted within the product's one-turn limit and the reasons for the 37 failures without a diagnostic came only from the raw file and cannot be re-verified." | "The Claude part of the repair-turn split and tool-call counts was re-checked from a committed copy. The Qwen part, and the reasons for the 37 Qwen failures without a diagnostic, cannot be re-verified." |
| manuscript 2240-2242 | "Source, scripts, briefs, both analysis plans, the deviations file, the manifest and the run logs are in the repository (internal; no public URL for this report) at pinned commit `f30c9b8d`" | "The product source is in the repository (internal; no public URL for this report) at pinned commit `f30c9b8d`. The scripts, briefs, analysis plans, deviations file and manifest were added later; at commit `8bd57d25e5` every script and input matches the manifest. The run logs are in the private results repository" |
| manuscript 2257-2258 | "The main branch leaves them out by the owner's rule, so the evidence commands run there show every entry as not run." | "Since 2026-12-12 the main branch holds the same files, and its registry shows the recorded outcomes." |
| manuscript 2279-2280 | "the Linux step now comes first" | "the Linux step came first" |
| manuscript 2284 | "Linux Track A (deviation item 38) would run on the same host" | "Linux Track A (deviation item 38) ran on the same host" |
| manuscript 2085 | "every planned step (W, Linux Track A, macOS A-ind) would be run by the same team" | "every step (Linux Track A, done; W and macOS A-ind, planned) is run by the same team" |
| technical report 2232-2233 | "adds the first independent host; none of its steps has run." | "adds the first independent host only with its macOS step, which has not run; the Linux step, on the same PC, was reviewed on 2026-12-15." |
| technical report 1468 | "86 (lost raw record; deviation 23)" | "86 (re-checked from the committed copy of the Claude record)" |
| experiments.md 254 | "The repair-turn split is from the lost record and cannot be re-checked." | "The Claude part of the repair-turn split was re-checked from a committed copy; the Qwen part is from the lost record." |

`reviews.md:46, 141` repeat the "lost" statement as review history; a dated note is enough.

**Missing from the Linux outcome (manuscript 2263-2275).** Add: "*Offline entries, recomputed from stored outputs:* 35 of 35
results are byte-identical, 34 at the first attempt and E41 in a labelled rerun, because earlier attempts read copies of three
input files with other line endings (rulings §217, §220). Ten of the 35 have no estimate." Ruling §220 says E41 is always
reported with that history. The other Linux numbers agree with rulings §212, §213, §220, §221, §235, §237 and §257.

## 5. Ledger search words and what was not checked

Words tried in names and scopes. E1: locale, decimal comma, decimal point, decimal separator, LC_NUMERIC, LC_ALL (only the
unrelated MG-538 and MG-2475). E2: run manifest, run_environment, hardware, CPU, host record, ucrtbase, C runtime, runtime
library (nearest: MG-1747, MG-3866).

Not checked: any CI run or its result; Qt's locale behaviour; every fixture named in RP-410; shortened log tails (RP-481); the
raw Linux files (only the rulings were read); whether lost Qwen files survive as unnamed Git objects.
