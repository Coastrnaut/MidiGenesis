# Steer 12.2 review: repository state, backlog and owner questions (research)

Scope: steer.md 12.2.1, 12.2.2 and 12.2.5. Snapshot round8/integ 463505914, backlog 2df1d91f6.
Read-only checks with `git show`, `git ls-tree` and `gh api`. No builds, tests or binaries.
Status: written under an owner deadline. Parts marked PARTIAL were not finished.

## 1. 12.2.1 Repository state

### Size table: correct
Recount with `git ls-tree -r -l 463505914 -- <tree>` (suffixes cpp, cc, cxx, h, hpp, c):

| Tree | Blobs | C/C++ blobs | C/C++ bytes | Verdict |
|---|---:|---:|---:|---|
| src | 942 | 925 | 12,826,062 | correct |
| include | 502 | 502 | 2,366,740 | correct |
| tools | 342 | 334 | 5,898,328 | correct |
| tests | 6,418 | 1,319 | 16,202,944 | correct |
| scripts | 66 | 0 | 0 | correct |

- Ratios 1.066 and 0.768: correct.
- Top src groups (gui 2,270,642 down to mcp 711,594): all eight correct.
- Six largest files: all byte sizes correct.
- tests/r6 3,250/297 and tests/r7 96/18: correct.
- tools/repo_check: 132 C/C++ blobs and 3,090,279 bytes correct. tools/evidence: 153 and 2,313,046 correct.
  Minor: the totals are 134 and 155 blobs. The review gives only C/C++ counts, so no error.
- scripts/experiments 65 blobs: correct.

### Direct add_test sites: correct
All 18 suite counts match `add_test(NAME` in tests/<suite>/CMakeLists.txt with comments removed
(core 188, cli 123, governance 66, workspace 34, evidence 30, generators 29, ledger_cpp 25, qt 24, mcp 21,
mgl 19, catalog 15, playback 15, orchestration 13, regression 13, evaluation 5, policy 3, fluidsynth 3,
repo_check 0).
- Qt "24 mg_add/mg_register call sites": correct (23 `mg_add_qtest` calls plus 1 `mg_add_repo_tool_check`;
  the function definition line is not a call).
- repo_check "two": correct (two `mg_add_repo_check` calls; batches come in by `include`).
- Note: two of the qt direct sites are `governance.*` Python oracles, so a qt count is not a qt-only count.

### Ledger counts: correct, with one framing gap
At 463505914 `.autonomy/ledger.json` has 1,104 records: 931 pass, 170 pending, 3 blocked
(MG-010, MG-135, MG-876). MG-1000..1110 are all 111 pending. The other 59 pending are MG-770..827 (58) and MG-896.
- Partly correct framing: this is the round8/integ branch-local pending ledger (CLAUDE.md, owner 2026-12-09).
  Main's ledger holds the 993 baseline records and no Round 8 entries until the merge after the experiments.
  The review calls it "the authoritative integration ledger" without saying it is branch-local.

### CI table: correct, with framing gaps
All nine run ids, workflows, SHAs and conclusions match `gh api .../actions/runs/<id>`. `head_sha=463505914`
returns 0 runs. Gaps:
- The three rows are main commits, not round8/integ. 3190b5597 is the MG-769 freeze candidate. 244efc807 is the
  MG-769 pass record. 6834610c2 is the MG-769 re-record (2026-12-09 20:25 EST). The table does not say so.
- The zero runs at 463505914 are by design: windows-ci and linux-ci push triggers list only `main` and
  `integ/platforms`. round8/* pushes never start CI. "Not a failure or a success" is right, but the reason is missing.
- macos-ci failure at 3190b5597: job "compile shard 1/3" was cancelled; both macOS full-tree and core jobs passed.
  Windows failure at 244efc807: test shards 4, 5 and 8 failed. Causes not checked here (PARTIAL).

### Other V citations
- src/CMakeLists.txt:38-48 (mg_platform at 40, mg_core at 48 linking mg_platform only): correct.
- src/CMakeLists.txt:153-185 (midigenesis, mg_mcp, midigenesis_mcp, mg_studio_cli, midigenesis_studio_core): correct.
- constitution :7-23 (Windows record platform, Linux/macOS development) and :19-23 (offline core): correct.
- constitution :72-73 (one transaction path, durable acknowledgment): correct.
- PARTIAL: smf.cpp, production_midi.cpp, edit.cpp, workspace/service.cpp, gui/document.cpp, role_tool_session.cpp,
  variant_jobs.cpp, album.cpp, studio_album_export.cpp, studio_core.cpp, root CMakeLists.txt:65-89,
  tests/CMakeLists.txt:23 and scripts/experiments/README.md:24-46 line citations were not checked.

## 2. 12.2.2 Backlog reconciliation: PARTIAL

Not checked against round8-plan.md, round8-master-plan.md or ledger-append.json: the MG-1043/1078 cycle and
the other later-ID orderings, and the post-experiments sweep table line numbers.

Facts known to research that the review lacks or that change it:
- Python policy: the review is right that the backlog wording was stale. CLAUDE.md 547e7db7f records the narrow
  docs Python exception (steer 11.10 Q2), effective from Wave 0. MG-1084's wording must separate Spec Kit
  scripts, experiment Python and the docs environment.
- fullsong --dry-run: the owner chose "Wrapper guard now (Recommended)" on 2026-12-09. A guard already exists for
  the current runs. OPP-01 should treat that as done for the wrapper and still require the product-side
  refuse-before-transport contract (MG-1078/1081). The sweep row should cite the owner decision.
- Deviation item 42: not reflected in the sweep table. Exact text not re-read here (PARTIAL).
- "i dont want any manual steps in ableton" and "automate daw work with reaper scripts" (owner, 2026-12-09):
  OPP-14 as written (manual Live import, edit and export, with manual steps logged) is out. The DAW round trip
  becomes a scripted REAPER import, edit and export, checked by an independent parser. Research already dropped
  OPP-14's manual form and the owner-edit idea (9590557a3; N2 is now a scripted edit round trip).

## 3. 12.2.5 Owner questions: research recommendations

| Q | Research pick | Reason |
|---|---|---|
| Q1 Safety and creative priority | A | Fail-closed dry-run and preflight protects spend; scoped regeneration is the core user value. The wrapper guard (owner 2026-12-09) covers only the current runs. |
| Q2 Backlog allocation | A | Most opportunities fit existing MG-1000..1110 scope; folding avoids duplicate features and keeps one ledger. |
| Q3 Ableton delivery | Settled, none of A-C as written | Owner: no manual Ableton steps, automate DAW work with REAPER scripts. Use the SMF pack plus a scripted REAPER round trip checked by an independent parser. A's manual Live qualification is moot. |
| Q4 FluidSynth | A | Adapter exists; rights and packaging feasibility first; no bundle or download until a separate amendment. |
| Q5 Creative workflow | A | Reuses the existing workspace; tests the first-song path before album scale. |
| Q6 Album truncation | A | The AB 4096 truncation is a real defect; a versioned compact stage contract tested on mock and DEV first, frozen stage table untouched. |
| Q7 Offline experiments | A (research already gave this) | Metrics must be falsified on planted cases before any later study relies on them. |
| Q8 Future paid research | A (research already gave this) | No spend now; a separate dated USD 20 pilot decision only if the offline feasibility shows it is useful; the $400 study stays distinct. |
| Q9 Engineering throughput | A | Gate wall time dominates; selection must keep the fixture graph and mutation coverage, with periodic full runs. |
| Q10 Platforms | A, partly settled | Run-of-record policy is fixed (Windows only). Reproduction order Windows, Linux (WSL), macOS matches the owner order in 12.1. Packaging qualification on all three can follow later. |

## 4. Summary of wrong or partly wrong claims
- No wrong numbers were found in 12.2.1 (size table, add_test sites, ledger counts, CI rows all match).
- Partly correct: the ledger is called authoritative without saying it is the round8/integ branch-local ledger.
- Partly correct: the CI table does not say its rows are main commits (freeze candidate, MG-769 record and
  re-record), and does not say round8/* never triggers CI.
- Stale against owner decisions: OPP-14 and Q3 (manual Ableton steps; now scripted REAPER), and the fullsong
  dry-run row (the wrapper guard is already approved).
