# Specification Analysis Report: MG-4133 (before implement, 2026-12-22)

Read-only report of /speckit-analyze over spec.md, plan.md, tasks.md and the constitution, kept as the feature's record.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| I1 | Inconsistency | MEDIUM | spec US2; tasks T009 | In the panel a reply that changes nothing is refused earlier by the reply check (`ai.verb.no_op`, src/ai/verbs.cpp), so the store's `candidate.unchanged` is reached only by the core test and by `studio chart patch` | Spec US2: name both codes (panel ai.verb.no_op, store candidate.unchanged) |
| U1 | Underspecification | LOW | tasks T010 | A second identical reply may not be a duplicate if the call record id differs per call | At implement, if the ids differ, use another store refusal that the panel can reach and record which |
| D1 | Dependency | LOW | plan | Relies on MG-4132 T002/T003 and MG-4132 U1 (reload rule) | Implement MG-4132's foundation first |

No constitution conflict: mock transport only, no resend, mg_core Qt-free.

## FR / SC / AC table (where each is changed today, and its test)

| Item | Ledger AC | Code today (file:line) | Test (task) |
|------|-----------|------------------------|-------------|
| FR-001 | AC-1, AC-2 | src/generators/candidate_record.cpp:69 (unchanged by note hash) | candidate_record_check.cpp (T003, T008), chart_patch_check.cpp (T005) |
| FR-002 | AC-1 | src/generators/candidate_record.cpp:49-60 (recordText) | T003 |
| FR-003 | AC-1 | src/orchestration/candidates/candidate_flow.cpp:93-180 (JSON), :272 (reload) | T003, T004 |
| FR-004 | AC-1 | src/gui/ai_verb_panel.cpp:558 (kept line) | test_ai_verbs_gui.cpp (T004) |
| FR-005 | AC-3 | src/gui/ai_verb_panel.cpp:559-564 (clears the reply); src/gui/ai_verb_preview.cpp:124-151 | T010 |
| SC-001 | AC-1 | as FR-001 | T003, T004 (2 of 2) |
| SC-002 | AC-2 | as FR-001 | T008, T009 |
| SC-003 | AC-1 | planted P3 | T015 |
| SC-004 | (stored ids) | as FR-002 | MG-4132 T010 |
| SC-005 | AC-3 | as FR-005 | T010, planted P5 |

Coverage: 5/5 FR and 5/5 SC have tasks; 16 tasks; 0 critical issues.

## Next actions

Fix I1 in the spec wording (no FR/SC id change), then implement.

## After implement (2026-12-22): where each FR, SC and AC is met

| Id | AC | Code (file:line) | Test (file:line, CTest name) |
|----|----|------------------|------------------------------|
| FR-001 | AC-1, AC-2 | src/generators/candidate_record.cpp:173 (unchanged only when songChanges is empty), :78 songChanges | tests/core_standalone/candidate_record_check.cpp:412 keepsEveryChange (core.candidate_records); tests/mgl/chart_patch_check.cpp:370 (core.chart_patch), :1014 (cli.studio.chart_patch) |
| FR-002 | AC-1 | candidate_record.cpp:174 (resultContent set when a kind besides notes differs), :161 (recordText writes it only when set) | candidate_record_check.cpp:412 (distinct ids for controller-only and bend-only), :369 recordsKeptBefore |
| FR-003 | AC-1 | src/orchestration/candidates/candidate_flow.cpp:110, :153-155 (resultContent written when set, read as optional); candidate_record.cpp:226, :300 (altered check) | tests/core/test_candidate_flow.cpp:280 everyChange (core.candidate_flow: kept, reopened with the same id, applied, undone) |
| FR-004 | AC-1 | src/gui/ai_verb_panel.cpp:562 ("Kept as candidate <id> (changes: <kinds>)"); src/gui/candidate_flow_panel.cpp:154 ("Changes: <kinds>" in the Apply preview); candidate_record.cpp:124 (chart text keys follow the musical kinds) | tests/gui/test_ai_verbs_gui.cpp:459 controllerOnlyEditIsKept (test_ai_verbs_gui: kept, "(changes: controllers)", applied, undone in the Kept candidates tab) |
| FR-005 | AC-3 | ai_verb_panel.cpp:571 (preview kept with "Not kept (<code>): <reason>", request dropped), :654 (Cancel adds no second outcome); src/gui/ai_verb_preview.cpp:152 (Apply off when not kept) | test_ai_verbs_gui.cpp:514 notKeptReplyStaysReadable (reply readable, Apply off, Cancel on, one "refused" outcome, sent count stays 1) |
| SC-001 | AC-1 | as FR-001/FR-004 | test_ai_verbs_gui.cpp:459 (controller and bend, 2 of 2) |
| SC-002 | AC-2 | candidate_record.cpp:173; the panel refuses a no-op earlier (ai.verb.no_op, unchanged) | test_ai_verbs_gui.cpp:492 nothingChangedStillRefused; candidate_record_check.cpp:412 (id-counter-only refused candidate.unchanged) |
| SC-003 | AC-1 | planted P3 and P5 (research.md R4) | caught: core.candidate_flow:320, core.chart_patch:370, cli.studio.chart_patch:1015, test_ai_verbs_gui (P3); notKeptReplyStaysReadable (P5) |
| SC-004 | (stored hashes) | candidate_record.cpp:161, :174 | candidate_record_check.cpp:369 recordsKeptBefore (literal record text of today's format, id = its SHA-256) |
| SC-005 | AC-3 | ai_verb_panel.cpp:571 | test_ai_verbs_gui.cpp:514 |

Open points: AC-3 names MG-3939; this change keeps the reply readable in the panel and does not change MG-3939's
storage of call records. Final run: 47 of 47 pass (MidiGenesis-tmp/slot6-4132-4133-final.log).

After convergence (T017-T019): the unchanged rule is now at src/generators/candidate_record.cpp:183, the whole-result
hash decision at :187 (chart text through chartTextDiffers at :77); FR-002's test adds the chart-text pair in
keepsEveryChange (core.candidate_records). Final run 47 of 47 (MidiGenesis-tmp/slot6-4133-converge.log).

