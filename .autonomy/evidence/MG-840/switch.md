# MG-840 (R6-264) switch steps for the lead (prepared, not applied)

MG-840 moves the ledger workflow to mg_ledger and switches CLAUDE.md, CONTRIBUTING.md and docs/guides/build.md. Four
Python tools stay because live callers outside this feature's files still name them (plan A1-A3, parity.md). Each step
below is reversible with `git revert`; apply between gates (a running gate keeps its pinned commit).

`mg_ledger` = `build/windows-msvc/Release/mg_ledger.exe` (Release build, or
`cmake --build --preset windows-msvc-release --target mg_ledger`).

## 1. Commands, before and after

| Before | After |
|---|---|
| `python -I scripts/speckit_feature.py MG-NNN` | `mg_ledger bind MG-NNN` |
| `python -I scripts/premerge_check.py check --branch HEAD --base main [--feature MG-NNN]` | `mg_ledger premerge check --branch HEAD --base main [--feature MG-NNN]` |
| `python -I scripts/premerge_check.py order B1 B2 ...` / `frozen ...` | `mg_ledger premerge order B1 B2 ...` / `mg_ledger premerge frozen ...` |
| `python -I scripts/generated_files.py list\|check [--all]` (deleted) | `mg_ledger generated-files list\|check [--all]` |
| `python -I scripts/round6_bootstrap.py amend-map\|amend-section\|amend-apply\|amend-dry-run ...` | `mg_ledger round amend map\|section\|apply\|dry-run ...` |
| `python -I scripts/round6_bootstrap.py map\|plan-section\|dry-run ...` | `mg_ledger round bootstrap map\|plan-section\|dry-run ...` |
| `python scripts/ledger.py amend-round6 ...` | `mg_ledger amend-round6 ...` |
| `python scripts/ledger.py validate\|record\|set\|wording\|lint\|extend\|owner-review` | `mg_ledger validate\|record\|set\|wording\|lint\|extend\|owner-review` |
| `python -I scripts/feature_evidence.py [--check]` | `mg_ledger evidence [--check]` |

## 2. Slot pre-merge hook (MG-842)

`mg_ledger premerge` accepts the hook arguments unchanged (`check --repo <slot> --branch HEAD --base <BASE>
[--feature MG-NNN]`); governance.r6_premerge_freshness runs cmake/agent_slot.cmake with
`-DPREMERGE_COMMAND=<mg_ledger>;premerge` on a planted stale slot (check refused, release refused and branch kept,
check passes after revert, release detaches). To switch:
`cmake -DSLOT=N -DACTION=check "-DPREMERGE_COMMAND=C:/GIT/MidiGenesis/build/windows-msvc/Release/mg_ledger.exe;premerge" -P cmake/agent_slot.cmake`
(or make that the default in cmake/agent_slot.cmake in a new MG id).

## 3. Retire the remaining Python tools (later commits, new MG ids)

1. scripts/speckit_feature.py: change Step 0 of the lead's agent brief to `mg_ledger bind`, and ask the research session
   to change `docs/lab/round6/prompts.md` P3 (research-owned, rendered by docs/lab/round6/tools/build_proposal.py);
   then delete the file (bind_diff keeps its mg_ledger-only cases; give it golden expected outputs first).
2. scripts/premerge_check.py: after agent_slot.ps1 is replaced by the MG-842 wrapper and the hook default is mg_ledger,
   delete it (the premerge drivers already run without Python).
3. scripts/round6_bootstrap.py and scripts/ledger.py: after round6_migration_check.py, final_reconcile.py,
   handoff_check.py, release_readiness.py and research_check.py are ported or retired, and ledger.py's init, summary,
   current, real and amend-round4 are ported or dropped; the differential drivers then need golden outputs.
4. scripts/feature_evidence.py: oracle of governance.r6_ledger_cpp_evidence_diff; delete with step 3.

## 4. Note for the research session

docs/lab/process/cleanup-2026-12/scripts-inventory.md and docs/lab/process/scripts-consolidation-plan.md (research-
owned): generated_files.py is deleted; bind, premerge, generated-files, round bootstrap/amend and amend-round6 are in
mg_ledger. prompts.md P3 Step 0 can name `mg_ledger bind`.
