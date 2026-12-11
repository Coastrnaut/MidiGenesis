# b107 terminology log: rounds to backlog (b103 part 3 §B)

Research, 2026-12-10. Wording-only edits in place, no change of substance and no result value. Line endings kept
(manuscript.md, opportunities.md, candidate-studies.md CRLF; findings-backlog.md mixed, unchanged per line;
technical-report.md and rc1-disclosure-register.md LF). Not committed. CLAUDE.md and the b98/400 USD study drafts
(§B rows 7-8) were out of scope for this pass.
Total: 126 edits in 6 files.


## docs/lab/paper/manuscript.md: 7 edits

- (after the Status paragraph's last line) Section 9 lists the claims this report does not make. → + new line: **Terminology.** Rounds were the project's former planning batches; work is now tracked in one living backlog.
- with a Round 8 fix that writes non-finite values → with an engineering backlog fix that writes non-finite values
- a planned exploratory rerun on a Round 8 build after the album-route fix (MG-1111) → a planned exploratory rerun on a later development build after the album-route fix (backlog item MG-1111)
- 9. **The listening packet uses a Round 8 build.** → 9. **The listening packet uses a newer development build.**
- It is a new Round 8 feature, and the packet → It is a new backlog feature, and the packet
- and their test and the Round 8 oracle repeat → and their test and the engineering backlog's stats oracle repeat
- knows the planned Round 8 changes → knows the planned engineering backlog changes

Left unchanged:
- l.53 "the 42 Round 6 entries" (past round, already past tense)
- l.1365 "beside paid lines and Round 8 agents" (past event)
- l.1388 label text "exploratory listening; round8 build, not main" (fixed label string)
- paths under docs/lab/engineering/rounds/round6/ (paths stay, b103 §B risk note)

## docs/lab/paper/technical-report.md: 1 edits

- (after the Numbering paragraph's last line) This report has no reference list of its own. → + new line: **Terminology.** Rounds were the project's former planning batches; work is now tracked in one living backlog.

Left unchanged:
- l.1910 "(archive/review-wave1/claim-strength.md, Round 2)" (past round, already past)
- round6/ and review-roundNN file paths (paths stay)

## docs/lab/paper/findings-backlog.md: 35 edits

- ("rev10") and its Round 8 brief → ("rev10") and its backlog brief
- (a Round 8 row on round8/integ, an owner-approved new Round 8 id, or an open Round 6 id) → (a backlog row on round8/integ, an owner-approved new backlog id, or an open id first raised in Round 6)
- N4 calls it a Round 8 item → N4 called it a Round 8 item
- MG-807 (Round 6, pending; → MG-807 (first raised in Round 6, pending;
- deferred by the PM to Round 7 (queue:158-159); no Round 7 or Round 8 row. → deferred by the PM to Round 7 (queue:158-159); no Round 7 row and no backlog row.
- - **Placement.** A new Round 8 id after X06. → - **Placement.** A new backlog id after X06. (×2)
- must not land before the freeze); no Round 8 row. → must not land before the freeze); no backlog row.
- Deferred by the PM to Round 7; no Round 8 row. → Deferred by the PM to Round 7; no backlog row.
- FB-030 stays in the backlog for a later round. → FB-030 stays in the backlog for later work.
- - Round 8 now has 109 ids. → - Round 8 then had 109 ids.
- Round 8 rows are cited from round8/integ at e8fadff6d → Backlog rows first raised in the Round 8 plan are cited from round8/integ at e8fadff6d
- - **Placement.** New Round 8 id for the lead to allocate → - **Placement.** New backlog id for the lead to allocate
- - **Placement.** Round 8 wave 2, G9. → - **Placement.** Backlog wave 2, G9. First raised in: Round 8 plan.
- - **Placement.** Round 8, G11 after MG-1037. → - **Placement.** Backlog, G11 after MG-1037. First raised in: Round 8 plan.
- - **Placement.** Round 8 wave 2, G10. → - **Placement.** Backlog wave 2, G10. First raised in: Round 8 plan.
- - **Placement.** Round 8 wave 2, G11. → - **Placement.** Backlog wave 2, G11. First raised in: Round 8 plan.
- - **Placement.** Round 8 wave 2, G11. Before P06. → - **Placement.** Backlog wave 2, G11. Before P06. First raised in: Round 8 plan.
- - **Placement.** Round 8 wave 2, G10. → - **Placement.** Backlog wave 2, G10. First raised in: Round 8 plan.
- - **Placement.** Round 8, after MG-1102; P1 after MG-1059 (r8plan:271-273). → - **Placement.** Backlog, after MG-1102; P1 after MG-1059 (r8plan:271-273). First raised in: Round 8 plan.
- - **Placement.** Round 8 kit (G10), with FB-006. → - **Placement.** Backlog kit (G10), with FB-006. First raised in: Round 8 plan.
- - **Placement.** Round 8 wave 4, G18, start X06. → - **Placement.** Backlog wave 4, G18, start X06. First raised in: Round 8 plan.
- - **Placement.** Round 8 wave 1, G3. → - **Placement.** Backlog wave 1, G3. First raised in: Round 8 plan.
- - **Placement.** Round 8 (F41 release checklist or F46 kit records). → - **Placement.** Backlog (F41 release checklist or F46 kit records). First raised in: Round 8 plan.
- - **Placement.** Round 8 kit, G10. → - **Placement.** Backlog kit, G10. First raised in: Round 8 plan.
- - **Placement.** Round 8 qualification or the study plan. → - **Placement.** Backlog qualification or the study plan. First raised in: Round 8 plan.
- - **Placement.** Round 8 (F40 platform work) or later. → - **Placement.** Backlog (F40 platform work) or later. First raised in: Round 8 plan.
- - **Placement.** Round 8 wave 4, G18, start X06, never on the frozen build. → - **Placement.** Backlog wave 4, G18, start X06, never on the frozen build. First raised in: Round 8 plan.
- - **Placement.** Round 8 (F27 timing, MG-1008/1009) or the sweep. → - **Placement.** Backlog (F27 timing, MG-1008/1009) or the sweep. First raised in: Round 8 plan.
- - **Placement.** Round 8 wave 2, G7. → - **Placement.** Backlog wave 2, G7. First raised in: Round 8 plan.
- - **Placement.** Round 8 wave 4, G18. → - **Placement.** Backlog wave 4, G18. First raised in: Round 8 plan.
- - **Placement.** Round 8 wave 3, G13. → - **Placement.** Backlog wave 3, G13. First raised in: Round 8 plan.
- - **Placement.** Round 8 wave 3, G13. → - **Placement.** Backlog wave 3, G13. First raised in: Round 8 plan.
- - **Placement.** Round 8 (F13 metrics group) or later. → - **Placement.** Backlog (F13 metrics group) or later. First raised in: Round 8 plan.
- - **Placement.** Round 8 (F13 metrics group) or later. → - **Placement.** Backlog (F13 metrics group) or later. First raised in: Round 8 plan.

Left unchanged:
- l.417 owner quote "Defer past Round 6" (verbatim quote)
- §8 closed table, Placement cells "Round 5", "Round 5-6", "Round 6" (past rounds where the fix landed; the table is grouped by topic, not by round)
- l.547 FB-059 "Round 5 code merged but not gated ... Round 5 recorded 32/32" (past round, the finding itself)
- l.604 kept the name in past tense ("Round 8 then had 109 ids")
- round8/integ, round8-plan.md, rev10-round8-handoff.md (branch and file names)
- FB rows with no round tag got no new note (nothing to move)

## docs/lab/eng-support/opportunities.md: 63 edits

- placement: 25 Round 7 backlog proposals, → placement: 25 backlog proposals (first raised for Round 7),
- - Placement: Round 7 backlog proposal unless a product-scope choice is needed (owner decision); nothing here is a Round 6 change. → - Placement: backlog proposal (first raised for Round 7) unless a product-scope choice is needed (owner decision); nothing here was a Round 6 change.
- - Placement: owner decision (a second paid step → - Placement: owner decision, first raised for Round 7 (a second paid step
- Round 6 improves MGL diagnostics → Round 6 improved MGL diagnostics
- Round 6 measures afterwards → Round 6 measured afterwards
- development is only measured in Round 6; → development was only measured in Round 6;
- checked at ingestion are not in Round 6 or → checked at ingestion were not in Round 6 or
- Round 6 measures exploitation in one experiment (R6-051, E10) and audits tool schemas → Round 6 measured exploitation in one experiment (R6-051, E10) and audited tool schemas
- Round 6 segments realised notes → Round 6 segmented realised notes
- Round 6 has none either → Round 6 had none either
- Round 6 builds PROV lineage → Round 6 built PROV lineage
- Round 6 redacts tool results → Round 6 redacted tool results
- Round 6 detects repetition and development after the fact (R6-016, R6-019, R6-099) and caps recurrence → Round 6 detected repetition and development after the fact (R6-016, R6-019, R6-099) and capped recurrence
- Round 6 has no surprisal → Round 6 had no surprisal
- Round 6 diversity work (R6-095, R6-102) selects or guards → Round 6 diversity work (R6-095, R6-102) selected or guarded
- Round 6 reports what export drops → Round 6 reported what export drops
- Round 6 checks CLI parameters for no-effect (R6-015) and runs parameter → Round 6 checked CLI parameters for no-effect (R6-015) and ran parameter
- Round 6 re-checks constraints after the fact (R6-017) and repairs them → Round 6 re-checked constraints after the fact (R6-017) and repaired them
- Round 6 freezes folds and seals a holdout → Round 6 froze folds and sealed a holdout
- (R6-020, R6-105, R6-245) but never checks splits → (R6-020, R6-105, R6-245) but never checked splits
- Round 6 tests export fidelity (R6-027) and an export-reimport note comparison (R6-028) but never lets a person → Round 6 tested export fidelity (R6-027) and an export-reimport note comparison (R6-028) but never let a person
- and Round 6 has no accessibility feature. → and Round 6 had no accessibility feature.
- every Round 6 entry uses `Stopping rule: Fixed n` → every Round 6 entry used `Stopping rule: Fixed n`
- Round 6 has no sequential method → Round 6 had no sequential method
- Round 6 handles provider-side retries → Round 6 handled provider-side retries
- Round 6 measures seed variance in an experiment (R6-050, E09) and adds equivalence testing → Round 6 measured seed variance in an experiment (R6-050, E09) and added equivalence testing
- but leaves the product compare unchanged. → but left the product compare unchanged.
- Top 8 by score, as Round 7 backlog task briefs, → Top 8 by score, as backlog task briefs (first raised for Round 7),
- Placement stays a proposal until the owner starts Round 7. → Placement was a proposal until the owner started Round 7; each brief now stays a backlog proposal.
- Round 6 measures development after the fact but never plans it. → Round 6 measured development after the fact but never planned it.
- - Placement: Round 7 backlog proposal → - Placement: backlog proposal (first raised for Round 7) (×25)
- Suggested placement: Round 7 backlog proposal. → Suggested placement: backlog proposal (first raised for Round 7). (×5)
- Suggested placement: Round 7 [line break] backlog proposal. → Suggested placement: backlog proposal (first raised for Round 7). (×3)

Left unchanged:
- "Round 6 feature" nouns in Score, Dedup and Method lines, the "Strengthens Round 6" heading, the dedup and rejected tables (past round named as such)
- l.232 "stored Round 5 role results" (past round)
- round6/ paths

## docs/lab/research-review-audit/rc1-disclosure-register.md: 12 edits

- A per-request reservation journal is in the Round 8 backlog (lead). → A per-request reservation journal is in the engineering backlog (lead).
- This is allowed: Round 8 runs in parallel with the paid lanes. → This was allowed: Round 8 work ran in parallel with the paid lanes.
- and the canonical writer refuses a non-finite number. A Round 8 fix → and the canonical writer refuses a non-finite number. A backlog fix
- 25. **E32 exploratory rerun after the Round 8 album-route fix (planned).** → 25. **E32 exploratory rerun after the album-route fix, backlog item MG-1111 (planned).**
- the album-route fix is a Round 8 feature under its own id (MG-1111 → the album-route fix is a backlog feature under its own id (MG-1111
- The Round 8 stats oracle (round8/integ-next, → The engineering backlog's stats oracle (round8/integ-next,
- C++ with the §36 goldens, and replace the Round 8 oracle goldens. → C++ with the §36 goldens, and replace the backlog stats oracle's goldens.
- - **Status:** closed. Round 8 follow-ups: → - **Status:** closed. Backlog follow-ups:
- The plan-token fix is Round 8 MG-1128 → The plan-token fix is backlog item MG-1128
- it is a separate Round 8 fix. → it is a separate backlog fix.
- add method 10 with the §36 goldens, replace the Round 8 oracle goldens, → add method 10 with the §36 goldens, replace the backlog stats oracle's goldens,
- Tracked as Round 8 backlog, not counted here: → Tracked in the engineering backlog, not counted here:

Left unchanged:
- l.637 "slot-8's Round 8 test binary", l.640 "A Round 8 build slot was running", l.771 "copied out of the Round 8 build", l.1471 "6 Round 8 agents running" (past events, past tense)
- l.843 label "E32 rerun on Round 8 build <sha> ..." (fixed label string from the rulings)
- l.1124 quoted operator-log text "Round 8 agents active: 6" (verbatim log)
- l.24 round7/ path; l.142 grammar name `round1`

## docs/lab/paper/candidate-studies.md: 8 edits

- independent oracle (Round 8 oracle rules R1-R7) → independent oracle (the engineering backlog's oracle rules R1-R7)
- Round 8 rows are proposals; no MG id is allocated here. → Backlog rows are proposals; no MG id is allocated here.
- | Item | What | Round 8 home | Owner | → | Item | What | Backlog home | Owner |
- owner-approved Round 8 rows not yet built) → owner-approved backlog rows not yet built)
- ### 8.3 Routes and new Round 8 rows → ### 8.3 Routes and new backlog rows
- No product route or Round 8 row sent → No product route or backlog row sent
- templates becomes a Round 8 feature now; → templates becomes a backlog feature now;
- templates) becomes a Round 8 feature now. → templates) becomes a backlog feature now.

Left unchanged:
- l.164 "The Round 8 master plan section 7.3" and l.591-592 "Round 8 §2.3" (citations of the named plan document)
- rev10-round8-handoff.md, round8-plan.md, round8/integ (file and branch names)
- b103 §B mentions "after Round 8": that phrase does not occur in the file
