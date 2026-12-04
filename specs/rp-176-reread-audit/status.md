# Status: RP-176 full re-read audit of every counted evidence link

- State: specified, tasks ready. Spec Kit steps done: specify, clarify (5 questions answered with documented
  defaults), plan, checklist, tasks, analyze. Not yet run: implement, converge (lead).
- Checklists: requirements.md 16/16 and audit.md 32/32 ticked (0 unticked).
- Analyze: 0 CRITICAL; 1 HIGH fixed (round-14 reviewer rejecting a reader's fix: lead reverts with a wording_log
  entry, summary records it; spec FR-011, task T030); requirement coverage 100% (FR-001..FR-017, SC-001..SC-007).
- Tasks: T001-T037. T001 pins the existing lead manifest docs/lab/paper/audit/manifest.json (adds `_pin`); T002
  writes docs/lab/paper/tools/reread_audit.py (cites, check, counts, pin-check); T004 reader brief; T005-T024 the 20
  claim readers [P] (C01..C20); T025 hash-failure re-fetch; T026 coverage check; T027 merge manuscript fixes;
  T028-T029 lead fixes with wording_log; T030 review-round14 [P] where changes_counted; T031 integrate.py; T032
  build_sources.py --offline --pdf-dir C:/GIT/MidiGenesis/docs/lab/pdf; T033-T034 reread-summary.md (incl. RP-177
  hand-off); T035 ledger; T036 this file; T037 checklist grep.
- Contracts: contracts/manifest.md, contracts/reread-file.md, contracts/reread-audit-cli.md.
