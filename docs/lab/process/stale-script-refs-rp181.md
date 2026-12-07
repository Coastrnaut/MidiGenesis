# Stale script references in research-owned docs/lab (RP-181)

Date: 2026-12-05. Spec: `specs/rp-181-stale-script-refs/`. Scan: engineering's list of 1086 lines in research-owned
files (everything under `docs/lab` except `docs/lab/engineering`) that name one of 204 scripts deleted by the C++/CMake
tooling consolidation (MG-836..869).

## Result

| Class | Lines |
|---|---:|
| history (kept as written) | 845 |
| updated (command replaced by its successor) | 0 |
| noted (dated note added) | 0 |
| protected (classified, never edited) | 241 |
| gone (line no longer names the script) | 0 |
| **Total** | **1086** |

No research-owned line tells a reader to run a deleted script today, so no document was edited. Every scanned line was
compared with research/paper commit 882619313: all 1086 lines are unchanged (the six files whose bytes differ from the
blob differ only by checkout line endings; `git diff 882619313` is empty for them).

Where the lines are:

- `docs/lab/round6/tools/**` (197): string literals and docstrings in the Round 6 plan generator; they are plan text
  (feature path lists, design text proposing a tool or recording a port). Editing them would change the generated plan.
- `docs/lab/round6/*.md` (190): Round 6 feature prompts (`Files:` lists, design text, clarification answers), two
  preregistered experiment designs, one plan line and one dated mismatch record. 62 of the scanned names
  (`scripts/r6/*` and others) were planned but never existed on main.
- `docs/lab/process/**` (408): the rename map, dated inventories and one plan row.
- `docs/lab/eng-support/**` (49) and `docs/lab/paper/baseline.md` (1): audit findings, trace tables, the RP-174
  validator spec and research tools where script names are data or descriptive comments.
- Protected (241): manuscript, `docs/lab/paper/evidence/literature/`, `docs/lab/paper/exp/`, JSON/CSV/text data and fixtures.

## Rule

- A run-instruction is text written as a step for a future reader: an imperative "run X", a command in a how-to,
  quickstart, usage or check block, or a tool's printed usage line. Past-tense records, inventories, survey tables,
  plans, prompts and specs describing the port, and logs are history.
- A name in a Round 6 plan, prompt or preregistered design is plan text (history), also when the script was never built.
- Script names inside research-tool code are history; code behaviour is not edited.
- When unsure, history (a record must not be rewritten).
- Successors, had any been needed, would come from `docs/lab/process/cpp-tooling-renames.md`, the parity records
  `tests/repo_check/parity/*.json` at origin/main 19af21125 and MG-869 (157ad8dca).

## Closest calls (kept as history)

- `docs/lab/eng-support/source-register-validator-spec.md:99`: the usage block of the RP-174 spec proposing the port;
  the same document's status lines already record that MG-854 replaced it (CTest `governance.source_register_duplicates`).
- `docs/lab/eng-support/bug-audit/area-7-coverage.md:199`: a proposed fix naming `tests/scripts/expect_exit.py`,
  which was planned but never built.
- Round 6 plan-generator and prompt lines with command-shaped text such as `python -I scripts/r6/...` (for example
  `docs/lab/round6/tools/blocks/a1_evidence_pipeline.py:114`, the R6-181 operator-guide design in `docs/lab/round6/prompts.md`):
  planned interfaces of proposed features, not usage of a script that once existed.

## Updated and noted lines

None.

## Checks

- Classification: `python -I out/rp181/rp181_classify.py --check` (gitignored helper): total 1086 = scan total,
  unresolved 0.
- Byte identity against 882619313: 1086 of 1086 lines identical.
- Successor existence: not applicable (no line names a successor).
- `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8`: not run. This research worktree has no Release
  build, and research does not build the product; no tracked file outside this report and the RP-181 records changed.

## Per-file counts

| File | history | updated | noted | protected | gone | total |
|---|---:|---:|---:|---:|---:|---:|
| `docs/lab/eng-support/bug-audit/area-1-first-run.md` | 1 | 0 | 0 | 0 | 0 | 1 |
| `docs/lab/eng-support/bug-audit/area-3-midi-render.md` | 1 | 0 | 0 | 0 | 0 | 1 |
| `docs/lab/eng-support/bug-audit/area-7-coverage.md` | 1 | 0 | 0 | 0 | 0 | 1 |
| `docs/lab/eng-support/bug-audit/area-8-docs.md` | 3 | 0 | 0 | 0 | 0 | 3 |
| `docs/lab/eng-support/cli-scriptability.md` | 1 | 0 | 0 | 0 | 0 | 1 |
| `docs/lab/eng-support/process-friction.md` | 1 | 0 | 0 | 0 | 0 | 1 |
| `docs/lab/eng-support/r5-traceability.md` | 1 | 0 | 0 | 0 | 0 | 1 |
| `docs/lab/eng-support/rp167-data.json` | 0 | 0 | 0 | 21 | 0 | 21 |
| `docs/lab/eng-support/rp173-data.json` | 0 | 0 | 0 | 46 | 0 | 46 |
| `docs/lab/eng-support/source-register-validator-spec.md` | 19 | 0 | 0 | 0 | 0 | 19 |
| `docs/lab/eng-support/tools/rp169_report.py` | 1 | 0 | 0 | 0 | 0 | 1 |
| `docs/lab/eng-support/tools/rp172_hygiene_probe.py` | 3 | 0 | 0 | 0 | 0 | 3 |
| `docs/lab/eng-support/tools/rp172_run.py` | 16 | 0 | 0 | 0 | 0 | 16 |
| `docs/lab/eng-support/tools/rp173_trace.py` | 1 | 0 | 0 | 0 | 0 | 1 |
| `docs/lab/paper/baseline.md` | 1 | 0 | 0 | 0 | 0 | 1 |
| `docs/lab/process/cleanup-2026-12/docs-inventory.md` | 170 | 0 | 0 | 0 | 0 | 170 |
| `docs/lab/process/cleanup-2026-12/scripts-inventory.md` | 95 | 0 | 0 | 0 | 0 | 95 |
| `docs/lab/process/cpp-tooling-renames.md` | 142 | 0 | 0 | 0 | 0 | 142 |
| `docs/lab/process/scripts-consolidation-plan.md` | 1 | 0 | 0 | 0 | 0 | 1 |
| `docs/lab/round6/experiments-r6.md` | 2 | 0 | 0 | 0 | 0 | 2 |
| `docs/lab/round6/ledger-proposal.json` | 0 | 0 | 0 | 174 | 0 | 174 |
| `docs/lab/round6/paper-code-mismatches.md` | 1 | 0 | 0 | 0 | 0 | 1 |
| `docs/lab/round6/prompts.md` | 186 | 0 | 0 | 0 | 0 | 186 |
| `docs/lab/round6/round6-plan.md` | 1 | 0 | 0 | 0 | 0 | 1 |
| `docs/lab/round6/tools/blocks/a10_recorded_llm.py` | 4 | 0 | 0 | 0 | 0 | 4 |
| `docs/lab/round6/tools/blocks/a11_claims_alignment.py` | 3 | 0 | 0 | 0 | 0 | 3 |
| `docs/lab/round6/tools/blocks/a12_end_user_fixes.py` | 1 | 0 | 0 | 0 | 0 | 1 |
| `docs/lab/round6/tools/blocks/a13_cpp_tooling.py` | 96 | 0 | 0 | 0 | 0 | 96 |
| `docs/lab/round6/tools/blocks/a1_evidence_pipeline.py` | 22 | 0 | 0 | 0 | 0 | 22 |
| `docs/lab/round6/tools/blocks/a4_redteam_stats.py` | 22 | 0 | 0 | 0 | 0 | 22 |
| `docs/lab/round6/tools/blocks/a5_metamorphic_validity.py` | 10 | 0 | 0 | 0 | 0 | 10 |
| `docs/lab/round6/tools/blocks/a6_cost_critique.py` | 4 | 0 | 0 | 0 | 0 | 4 |
| `docs/lab/round6/tools/blocks/a8_mgl_theory.py` | 3 | 0 | 0 | 0 | 0 | 3 |
| `docs/lab/round6/tools/blocks/a9_agent_session_harness.py` | 19 | 0 | 0 | 0 | 0 | 19 |
| `docs/lab/round6/tools/build_proposal.py` | 4 | 0 | 0 | 0 | 0 | 4 |
| `docs/lab/round6/tools/r6_experiments.py` | 1 | 0 | 0 | 0 | 0 | 1 |
| `docs/lab/round6/tools/r6_features.py` | 7 | 0 | 0 | 0 | 0 | 7 |
| `docs/lab/round6/tools/validate_round6.py` | 1 | 0 | 0 | 0 | 0 | 1 |
