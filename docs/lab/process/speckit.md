# Spec Kit process (MG-005)

Spec Kit is a tool that turns a feature idea into a written specification, a plan and a task list before any code is written. Fixed version: **specify-cli 1.2.4** (`specify --version`), integration **claude** (skills mode: each step is a named command, a skill, of Claude Code), scripts
**python** (`.specify/scripts/python`). It was set up with
`specify init --here --force --non-interactive --integration claude --script py`
(log: `.autonomy/logs/mg-005-specify-init.log`). The existing README/LICENSE/.gitignore were verified unchanged
in a scratch dry run first. The constitution (the project's basic rules) was v1.0.0 at initialization; now v2.3.0 (last amended 2026-12-07) in
`.specify/memory/constitution.md`. Every feature runs all eight skills in order (specify, clarify, plan, checklist,
tasks, analyze, implement, converge) before its gate, the check before a merge into main (CLAUDE.md, "Spec Kit").

## Command map (AutoCreator logical step → installed command)
| AutoCreator | Installed skill | Script(s) it runs |
|---|---|---|
| /speckit.constitution | /speckit-constitution | resolve_template.py constitution-template |
| /speckit.specify | /speckit-specify | resolve_template.py spec-template; writes `.specify/feature.json` |
| /speckit.clarify | /speckit-clarify | check_prerequisites.py --json --paths-only |
| /speckit.plan | /speckit-plan | setup_plan.py --json |
| /speckit.checklist | /speckit-checklist | check_prerequisites.py --json --template checklist-template |
| /speckit.tasks | /speckit-tasks | setup_tasks.py --json |
| /speckit.analyze | /speckit-analyze | check_prerequisites.py --json --require-spec --require-tasks --include-tasks |
| /speckit.implement | /speckit-implement | check_prerequisites.py --json --require-tasks --include-tasks |
| converge | /speckit-converge | check_prerequisites.py (installed; used for gap re-assessment) |

## Feature binding
`mg_ledger bind MG-XXX` creates `specs/NNN-mg-xxx-slug/` via
`create_new_feature.py --number NNN --short-name <slug>`, writes `.specify/feature.json`, and runs
`setup_plan.py`/`setup_tasks.py`. Spec Kit creates no git branches. Since Round 3, feature agents work on their own
branch in a separate checkout (a worktree or build slot) and the lead merges it into `main` (CLAUDE.md). Originally work was committed on
`main` directly.

## Execution record
- MG-001: every skill invoked through Claude Code (`/speckit-specify` → `/speckit-implement`).
- Skills installed mid-session became usable after a reload. Before that point the constitution was executed by
  following the installed SKILL.md steps (recorded here as the mapping).
- From MG-002 on, the skill instructions loaded in the session are applied per feature (same
  scripts, templates and set of files). Questions with a reversible answer are answered with documented defaults
  under the owner's autonomy instruction. Checklists that belong to a reviewer stay unchecked for human review.
- This was replaced on 2026-12-03: feature agents now evaluate and tick every checklist item. They fix the spec or plan where
  an item is not met. They do this after `/speckit-checklist` and before `/speckit-analyze`. `mg_ledger set ... pass` refuses
  unchecked items.
