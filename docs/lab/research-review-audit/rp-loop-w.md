# Loop w: consolidating, renaming and rewording documents

17 items, one row each in `rp-loop-w.tsv`: covered 12, duplicate 3, needs-engineering 1, not-worth-it 1. Exact replacement
texts are in `rp-loop-w-patches.tsv` (W-01 to W-12). main was read at 4ed0625108, research/paper at cebf57e1d4. Everything
is by reading and by text search; nothing was built or run, and no document was moved, renamed, deleted or reworded.

## 1. Real gaps

1. **The limit on the number of documents is no longer checked.** Commit cf1b87619f (2026-12-15, "Phase 2 D3") removed the
   test `governance.r8_docs_count_live` and its two self-tests. `tests/repo_check/batches/r8-g12.cmake` still prepares their
   arguments but registers nothing. My own count with the project's rule file gives **523** documents against the limit of
   **480**: 67 are new since the record of 2026-12-14 and 18 are gone. Of the new ones, 25 are expected-output files in
   `tests/cli/expected` that only need a rule, 16 are in `resources/factory/guides` and 5 in `docs/lab/engineering`. MG-1126
   is pending, and its work now has no guard.
2. **The wording check is gone too.** The same commit removed `governance.no_round_wording`. MG-1185 is still recorded pass.
   The checks for typed patterns (`governance.r8_regex_census`) and for reads of moved paths
   (`governance.r8_moved_paths_unread`) left with it. The owner approved removing history checks (CLAUDE.md, fast gate rule).
   Whether these four were meant is a question for the lead.
3. **"Under 40" waits for the owner.** `specs/3459-mg-3459-docs-wave-2-pages/amendments/009.md` lists seven decisions, among
   them writing the manuals now and letting the research papers leave main. I found no recorded answer in the ledger notes or
   research records I searched. Research pages are 133 of the 523.
4. **MG-1164 (named test groups) misses pages.** Its list of pages to scan leaves out `scripts/experiments/README.md` and
   `docs/lab/engineering/fast-gate-plan.md`, and most of the ten lab pages it does name have left main. It also plans a new
   page, `docs/reference/test-groups.md`; a section in `docs/guides/build.md` would not add a document.
5. **One documented command names tests that no longer exist.** `scripts/experiments/README.md:134` asks for the claim-table
   and stored-critique tests; I found no registration for either on main. Patch W-07 cures it.

## 2. Engineering tasks

**E1 (RP-295, under MG-1126): register the document count again.** Restore the live count test and its self-test from the
parent of cf1b87619f. Add rules for test data, each naming its reader. Then either lower the count to 480 or write a new
record that names each added page, the reason and the owner's words, as `docs-count-max.txt` demands. *Acceptance test:* the
test passes on main; a planted extra page makes it fail; a planted expected-output file with a rule does not.

**E2 (RP-441, under MG-1164): widen the page list.** Add the two pages of gap 4, drop the pages that are gone, and land
patches W-01 to W-04 and W-06 to W-08 in the same commit as the preset or label. *Acceptance test:* a planted `-R "^docs\."`
in `scripts/experiments/README.md` is reported.

## 3. Leftovers on main, and who reads them

*No program, test or live page found as reader (11).* Each has the same bytes on research/paper. All are in
`docs/lab/research-review-audit/`: `agents-1210b/b63-e31-round8-proposals.md`, `agents-1210b/b9-fullsong-route-handoff.md`,
`agents-1210b/h1-staging/wall_ms-trace.md`, `agents-1210b/q9-q11/q10-cases.md`, `agents-1210b/q9-q11/q10-rule.md`,
`g21d-key-profile.md`, `r08-register-integration.md`, `rev08-toulmin.json`, `rev13-status-2026-12-09.md`,
`rev17-findings.csv`, `uncounted-direct-ratings.md`. Spec folders and the ledger name them as history. Two of them
(`r08-register-integration.md`, `uncounted-direct-ratings.md`) are also named in change notes inside
`tests/fixtures/style-bands/literature/C13.json:2489-2492`; that text stays true through Git.

| Still read | Readers to change in the same commit |
|---|---|
| `agents-1210b/q9-q11/q9-rule-v2.md` | comments in `include/midigenesis/analysis/reference_guard.h:5` and `include/midigenesis/mcp/domain_screen.h:3` |
| 8 pages in `paper/argument-nodes/` (C01, C02, C05, C10, C11, C16, C17, C18) | `tools/repo_check/checks/research_proposals.cpp:18` (whole folder), `paper-package-manifest.md:123-140`; the page they should merge into is not on main |
| `paper/scope.md` | `tools/repo_check/checks/research_ledger.cpp:354` |
| 4 agent prompts in `docs/lab/agents/` | `agents/README.md:9-12`, `macos.md:47`, `process/cleanup-2026-12/lab-inventory.csv` |
| `clean.md`, `p1/PLAN.md`, `mg621-sentence/README.md` (one-line pointers) | `docs/lab/README.md:15` and `paper/reviews.md`; `paper/experiments.md:841, 843`; `technical-report.md:2126, 2128` |
| `pipeline-map.md` | `docs/lab/README.md:25`, `engineering-plan.md:14, 31`, `studio-research-notes.md:2098` |
| `round6/inventory.md`, `prompts.md`, `round6-plan.md`, `ledger-proposal.json` | `tools/evidence/` (claims.h:17, reproduce.cpp:40, experiments.h:19) and `tools/ledger/` (round.cpp, commands.cpp:897, migration_audit.cpp) |
| `round6/e17-transition-variants/` (27 files) | `tools/evidence/entries/e17.cpp:51`, `tests/r6/e17/test_e17.py:195`, `docs-count-rules.tsv` |
| `round7/residual-python-baseline.md`, `round8/oracle-independence.md` | 5 tests; `tests/oracles/lock/PROTOCOL.md:5` |

`round6/experiments-r6.md` is a registration and stays where it is.

## 4. RP-441: typed patterns in living documents

Ten places, with old and new text in `rp-loop-w-patches.tsv`. The label `governance_docs` does not exist yet; its name comes
from MG-1164's contract.

| When | Places |
|---|---|
| Works today | W-05 `docs/README.md:261`; W-09 `fast-gate-plan.md:87`; W-10 `macos.md:20` (the Mac session owns it) |
| Only with MG-1164 | W-01 `README.md:110`; W-02 `CONTRIBUTING.md:25`; W-03, W-04 `docs/README.md:196, 233`; W-06 `docs/guides/build.md:391`; W-07 `scripts/experiments/README.md:134`; W-08 `fast-gate-plan.md:12` |

CLAUDE.md:132 and :474 also show patterns. They need the owner's words, through the lead (RP-236, RP-329). Dated posts, old
plans, generated pages and reproduction command lists keep their text. On main, `technical-report.md:2639` still has a
pattern that research/paper has already replaced. Research/paper is no longer merged into main, so that line needs its own
small commit. The stale "Python checks" sentence in `docs/README.md:229-230` is already in `rp-guides-limits.tsv`.

## 5. Search words and what was not checked

*Engineering ledger, titles:* regex, pattern, test command, readme, doc, round, rename, lab guide, spec folder, retire,
consolidat; the 17 RP ids in the full text.

*Not checked:* the document count was not run with the project's own tool; it follows the rule file, leaves out every path
the brief forbids, and can differ by a few files. Reader searches see full paths and relative links, not paths that code
puts together; two files over 8 MB were skipped. Readers were not recounted on research/paper. Test registrations were found
by text, not by listing the tests of a build. Release candidates were looked for only as tags on the remote.
