# Spec Kit process (MG-005)

Pinned: **specify-cli 1.2.4** (`specify --version`), integration **claude** (skills mode), scripts
**python** (`.specify/scripts/python`). Initialized with
`specify init --here --force --non-interactive --integration claude --script py`
(log: `.autonomy/logs/mg-005-specify-init.log`; existing README/LICENSE/.gitignore verified unchanged
in a scratch dry run first). Constitution v1.0.0 at initialization; now v2.2.0 (last amended 2026-12-01) in
`.specify/memory/constitution.md`. Every feature runs all eight skills in order (specify, clarify, plan, checklist,
tasks, analyze, implement, converge) before its gate (CLAUDE.md, "Spec Kit").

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
`python -I scripts/speckit_feature.py MG-XXX` creates `specs/NNN-mg-xxx-slug/` via
`create_new_feature.py --number NNN --short-name <slug>`, writes `.specify/feature.json`, and runs
`setup_plan.py`/`setup_tasks.py`. Spec Kit creates no git branches. Since Round 3, feature agents work on their own
branch in a worktree or build slot and the lead merges it into `main` (CLAUDE.md); originally work was committed on
`main` directly.

## Execution record
- MG-001: every skill invoked through Claude Code (`/speckit-specify` → `/speckit-implement`).
- Skills installed mid-session became invocable after a reload; the constitution was executed by
  following the installed SKILL.md steps before that point (recorded here as the mapping).
- From MG-002 on, the skill instructions loaded in the session are applied per feature (same
  scripts, templates and artifact set); reversible questions are answered with documented defaults
  under the owner's autonomy instruction, and reviewer-owned checklists stay unchecked for human review.
- Superseded 2026-12-03: feature agents now evaluate and tick every checklist item (fixing the spec or plan where
  an item is not met) after `/speckit-checklist` and before `/speckit-analyze`; `ledger.py set pass` refuses
  unchecked items.
