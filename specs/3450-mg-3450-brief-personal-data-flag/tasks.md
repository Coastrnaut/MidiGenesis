# Tasks: Flag personal details in the free-text brief before sending (MG-3450)

**Input**: specs/3450-mg-3450-brief-personal-data-flag/ (spec, plan, research, data-model, contracts/brief-personal.md, quickstart)
**Tests**: requested (spec SC-001..SC-005).

## Phase 1: Setup

- [ ] T001 [P] Write the made-up fixtures tests/fixtures/brief_personal/planted.txt (one sentence per line, `<kinds>\t<sentence>`, at least 8 lines, each kind at least twice, invented names, streets and addresses only) and tests/fixtures/brief_personal/clean.txt (at least 12 musical briefs, including "Detroit techno", "Memphis soul", "a song called Midnight Run", section and key names)

## Phase 2: Foundational

- [ ] T002 Create include/midigenesis/ai/brief_personal.h with Kind (name|health|place|contact), Finding (kind, offset, length, words, suggestion), Review (sentenceSha256, findings, flagged()), Choice (keep|sanitise|edit|cancel), kUnreviewedCode "brief.personal_unreviewed", and the functions of contracts/brief-personal.md
- [ ] T003 Implement src/ai/consent/brief_personal.cpp: cue scanning without regular expressions (relationship cues, titles Mr/Mrs/Ms/Dr, "named"; not "called"), health lexicon, places after "live(s) in"/"living in"/"born in"/"from my home in" and street addresses (number + capitalised words + street word), e-mail and phone (7+ digits in one run of digits and separators; shorter runs such as tempos, bar ranges and years never; analyze U1); spans sorted, overlaps resolved longer-first; sanitise; checkSend; summaryLine; rowRecord; questionText (names the cue-based limitation)

## Phase 3: User Story 1 + 2 - Scan, show and choose; clean briefs untouched (P1)

- [ ] T004 [US1] Write tests/ai/brief_personal_check.cpp (core.brief_personal): planted lines flagged with their kinds, clean lines 0 findings, sanitise changes only flagged spans and re-scans to 0, summaryLine and rowRecord hold none of the planted words; register it in tests/core/CMakeLists.txt with PASS_REGULAR_EXPRESSION "brief_personal_check: OK"
- [ ] T005 [US1] In include/midigenesis/orchestration/sentence_song.h add `ai::personal::Review personal` to PreparedSend and `std::vector<std::string> personalKept` to Run; in src/orchestration/sentence_song.cpp set `p.personal = scan(sentence)` in prepareBrief and `scan(approved.sentence)` in prepareWrite
- [ ] T006 [US1] In src/gui/brief_editor.{h,cpp} add `setPersonalChoice(std::function<ai::personal::Choice(const QString&)>)` and ask at prepareAiBrief and at the AI path of write when flagged and not kept: Keep (sha into run_->personalKept), Sanitise (box or brief sentence replaced, prepared again), Edit (focus sentence, nothing prepared), Cancel (nothing prepared); default dialog with Keep/Sanitise/Edit/Cancel buttons, default and Escape Cancel, accessible name "Personal details in the brief"; status names counts and the choice only
- [ ] T007 [US1] Write tests/gui/test_brief_personal_gui.cpp (offscreen, scripted mock transport): Keep sends byte-identical text, Sanitise sends only placeholder changes, Edit and Cancel send nothing, a clean sentence asks nothing; the default box has the accessible name, Cancel as default and as Escape button (analyze C1)

## Phase 4: User Story 3 + 4 - Send check and records (P2)

- [ ] T008 [US3] In sendOnce (src/orchestration/sentence_song.cpp) run `checkSend(send.personal, run.personalKept)` first: refusal leaves no sent event, no transport call and `run.sends` unchanged; a passing flagged send adds `row["personal"] = rowRecord(review, "kept")`
- [ ] T009 [US3] Extend tests/ai/brief_personal_check.cpp with a workspace run and a counting mock transport: unreviewed brief and write sends refused with 0 calls; Keep for another sentence refused; Keep for this sentence sends once and the step row holds counts only; planted modes `nocheck` (the check skipped) and `noscan` (prepare leaves the review empty) must each make the refusal case fail (analyze C2)
- [ ] T010 [US4] Assert in tests/ai/brief_personal_check.cpp that the run record (sentence::runRecord or the steps JSON) holds none of the planted words

## Phase 5: Polish

- [ ] T011 Add the core-step dropped-list row for core.brief_personal if the core filter drops it (tests/governance/gate_core_step/core-step-dropped-tests.tsv) and regenerate the interface index if a new schema or code literal requires it
- [ ] T012 Build `mg_core_tests mg_studio_tests` and run `^(core\.brief_personal|test_brief_personal_gui|test_proof_e_gui|governance\.(interface_index|r6_test_honesty))$`; record results in plan.md

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T008 -> T009/T010; T006 -> T007 after T005; T011, T012 last.

## Parallel

T001 beside T002. T006/T007 (GUI) beside T009/T010 (core) once T005 is done.

## Implementation strategy

MVP: scanner and core test (T001-T004); then the send check (T005, T008-T010); then the window (T006-T007).
