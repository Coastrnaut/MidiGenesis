# Status: RP-177 new engineering directions from the evidence corpus

- State: planned. Spec Kit steps done: specify, clarify (5 questions answered with documented defaults), plan,
  checklist (items evaluated and fixed before ticking), tasks, analyze. Implement and converge not run (lead runs the
  theme agents).
- Spec artifacts: spec.md, plan.md, research.md, data-model.md, contracts/opportunity-entry.md, quickstart.md,
  tasks.md, checklists/requirements.md (16/16), checklists/evidence.md (32/32); 0 unticked.
- Analyze: 0 CRITICAL, 0 HIGH. Fixed MEDIUM: task ids now in execution order (ranking moved to T011 after dedup T009
  and constraint review T010); SC-003 wording aligned with the mechanical checker; FR-010 boundary check added to
  T014. Remaining LOW: none.
- Theme agent tasks: T003 (A symbolic generation, constraint and search), T004 (B LLM agents, tools, verification,
  cost), T005 (C evaluation, metrics, statistics), T006 (D HCI, co-creation, DAW, accessibility, provenance, privacy);
  all [P], disjoint files `docs/lab/eng-support/opportunities-{a,b,c,d}.md`.
- Before the theme agents: T001 (stubs, tree commit) and T002 (checker
  `docs/lab/eng-support/tools/check_opportunities.py`).
- After: T007 theme checks, T008 merge, T009 dedup, T010 constraints, T011 ranking, T012 handoff (top 8), T013 checker
  + spot checks, T014 final status.
- Deliverable outputs: not yet written.
- Not done here (lead): run T001-T014, update RP-177 evidence in docs/lab/paper/ledger.json, commit, send the
  handoff to the engineering session.
