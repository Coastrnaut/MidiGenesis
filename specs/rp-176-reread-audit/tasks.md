# Tasks: Full re-read audit of every counted evidence link (RP-176)

**Input**: specs/rp-176-reread-audit/ (spec.md, plan.md, research.md, data-model.md, contracts/manifest.md,
contracts/reread-file.md, contracts/reread-audit-cli.md, quickstart.md)

**Roles**: Lead = research lead session (serialises every shared edit and all commits). Reader CXX = one agent per
claim, writes only `docs/lab/paper/archive/reread-audit/reread-CXX.json`. Reviewer = independent agent for round-14 reviews (never the
reader of the same claim). All commands run from the worktree root `C:/GIT/MidiGenesis/.claude/worktrees/research-paper`
unless stated.

## Phase 1: Setup (lead)

- [x] T001 T-manifest: add `_pin` {commit, register_sha256, counted_links, built, refetched: []} to docs/lab/paper/archive/reread-audit/manifest.json (claim arrays C01..C20 already present with reason, work_key, title, authors, year, pdf, pdf_exists, sha256, sha_ok); confirm 373 entries, all `pdf_exists` and `sha_ok` true (contracts/manifest.md)
- [x] T002 Implement docs/lab/paper/tools/reread_audit.py with commands `cites CXX`, `check [CXX ...] [--complete]`, `counts [--markdown]`, `pin-check` per contracts/reread-audit-cli.md and the 10 rules of contracts/reread-file.md (standard library, `python -I`, offline, stdout only, sorted deterministic output; citation matcher of research.md R4: first-author surname NFKD-folded to ASCII, case-insensitive, within 40 characters of the year with optional a/b suffix)
- [x] T003 Run `python -I docs/lab/paper/tools/reread_audit.py pin-check` (exit 0, 373 counted pairs) and `cites C01` .. `cites C20` once each to confirm the matcher returns lines for cited works; run `check` on a hand-made two-link sample file in the session scratchpad (not in the repo) to confirm each contract rule fires

## Phase 2: Foundational (lead)

- [x] T004 Write the reader brief docs/lab/paper/archive/reread-audit/READER-BRIEF.md: feature RP-176, task id, claim, manifest and pin, link records at the pin (`git show <pin>:docs/lab/paper/evidence/literature/CXX.json`), hash re-verification (FR-003), `pdftotext -layout -f N -l N` per page (research.md R2), the checks of spec FR-004 and FR-008, verdict rules (FR-005, FR-007, Clarifications: rounding, number scope, manuscript scope), exact-fix rule (FR-006), quotation limit "at most 25 words per quotation" (FR-017), write boundary (FR-009: only reread-CXX.json; no edits to lit/, reviews, manuscript, registers; no commits), offline rule (FR-015), up to 3 engineering opportunities (FR-014), and the self-check `python -I docs/lab/paper/tools/reread_audit.py check CXX` exit 0 before reporting

**Checkpoint**: manifest pinned, tool and brief ready; readers may start.

## Phase 3: User Story 1 + 2 - every counted link and every citing sentence re-read (P1)

**Goal**: 20 claim audit files covering 373/373 counted links, each with hash, identity, locator, numbers, quotations,
entailment, directness, music domain, manuscript checks, reference entry, defects with exact fixes, verdict.
**Independent test**: `python -I docs/lab/paper/tools/reread_audit.py check --complete` prints
`covered=373/373 missing=0 duplicated=0 extra=0 files=20/20` and exits 0 (SC-001, SC-002, SC-006).

- [x] T005 [P] [US1] Reader C01: audit all 17 counted links of C01 and their manuscript citations; write docs/lab/paper/archive/reread-audit/reread-C01.json; `check C01` exit 0
- [x] T006 [P] [US1] Reader C02: audit all 18 counted links of C02 and their manuscript citations; write docs/lab/paper/archive/reread-audit/reread-C02.json; `check C02` exit 0
- [x] T007 [P] [US1] Reader C03: audit all 21 counted links of C03 and their manuscript citations; write docs/lab/paper/archive/reread-audit/reread-C03.json; `check C03` exit 0
- [x] T008 [P] [US1] Reader C04: audit all 22 counted links of C04 and their manuscript citations; write docs/lab/paper/archive/reread-audit/reread-C04.json; `check C04` exit 0
- [x] T009 [P] [US1] Reader C05: audit all 16 counted links of C05 and their manuscript citations; write docs/lab/paper/archive/reread-audit/reread-C05.json; `check C05` exit 0
- [x] T010 [P] [US1] Reader C06: audit all 21 counted links of C06 and their manuscript citations; write docs/lab/paper/archive/reread-audit/reread-C06.json; `check C06` exit 0
- [x] T011 [P] [US1] Reader C07: audit all 16 counted links of C07 and their manuscript citations; write docs/lab/paper/archive/reread-audit/reread-C07.json; `check C07` exit 0
- [x] T012 [P] [US1] Reader C08: audit all 15 counted links of C08 and their manuscript citations; write docs/lab/paper/archive/reread-audit/reread-C08.json; `check C08` exit 0
- [x] T013 [P] [US1] Reader C09: audit all 15 counted links of C09 and their manuscript citations; write docs/lab/paper/archive/reread-audit/reread-C09.json; `check C09` exit 0
- [x] T014 [P] [US1] Reader C10: audit all 24 counted links of C10 and their manuscript citations; write docs/lab/paper/archive/reread-audit/reread-C10.json; `check C10` exit 0
- [x] T015 [P] [US1] Reader C11: audit all 15 counted links of C11 and their manuscript citations; write docs/lab/paper/archive/reread-audit/reread-C11.json; `check C11` exit 0
- [x] T016 [P] [US1] Reader C12: audit all 29 counted links of C12 and their manuscript citations; write docs/lab/paper/archive/reread-audit/reread-C12.json; `check C12` exit 0
- [x] T017 [P] [US1] Reader C13: audit all 27 counted links of C13 and their manuscript citations; write docs/lab/paper/archive/reread-audit/reread-C13.json; `check C13` exit 0
- [x] T018 [P] [US1] Reader C14: audit all 15 counted links of C14 and their manuscript citations; write docs/lab/paper/archive/reread-audit/reread-C14.json; `check C14` exit 0
- [x] T019 [P] [US1] Reader C15: audit all 15 counted links of C15 and their manuscript citations; write docs/lab/paper/archive/reread-audit/reread-C15.json; `check C15` exit 0
- [x] T020 [P] [US1] Reader C16: audit all 18 counted links of C16 and their manuscript citations; write docs/lab/paper/archive/reread-audit/reread-C16.json; `check C16` exit 0
- [x] T021 [P] [US1] Reader C17: audit all 17 counted links of C17 and their manuscript citations; write docs/lab/paper/archive/reread-audit/reread-C17.json; `check C17` exit 0
- [x] T022 [P] [US1] Reader C18: audit all 17 counted links of C18 and their manuscript citations; write docs/lab/paper/archive/reread-audit/reread-C18.json; `check C18` exit 0
- [x] T023 [P] [US1] Reader C19: audit all 17 counted links of C19 and their manuscript citations; write docs/lab/paper/archive/reread-audit/reread-C19.json; `check C19` exit 0
- [x] T024 [P] [US1] Reader C20: audit all 18 counted links of C20 and their manuscript citations; write docs/lab/paper/archive/reread-audit/reread-C20.json; `check C20` exit 0
- [x] T025 [US1] Lead: for any link with a `full_text` major defect from a hash failure, re-fetch an open-access copy of the same version into out/paper-cache, verify it, record it in `_pin.refetched` and the entry's `sha256` in docs/lab/paper/archive/reread-audit/manifest.json, and have that claim's reader re-audit the link (spec Edge Cases); no copy available -> the defect stands (not needed: 0 hash failures across 373 links)
- [x] T026 [US1] Lead: run `python -I docs/lab/paper/tools/reread_audit.py check --complete`; resolve every violation with the responsible reader until exit 0 with covered=373/373 and files=20/20 (done 2026-12-04: covered=373/373 missing=0 duplicated=0 extra=0 files=20/20)
- [x] T027 [US2] Lead: collect all manuscript defects across the 20 files by manuscript line; merge fixes for sentences cited by several works or claims (stricter fix wins; conflicts listed for the summary) into a working list in the session scratchpad

**Checkpoint**: US1 and US2 complete and independently testable.

## Phase 4: User Story 3 - fixes applied, counting kept honest, registers regenerated (P1)

**Goal**: every major fix applied, every minor fix applied or declined with a reason, round-14 reviews for counted
changes, registers regenerated and consistent with the summary.
**Independent test**: integrate.py and build_sources.py run without error; register counted total equals the summary
total; `counted_links_hash_verified == counted_links` in docs/lab/paper/sources.json (SC-003..SC-005).

- [x] T028 [US3] Lead: apply every link-record fix (fields identity, locator, finding, entailment, directness, music_domain, limitations, counterevidence) to docs/lab/paper/evidence/literature/CXX.json; before each fix compare the current text with the pinned text and record applied / adapted / obsolete; add one `wording_log` entry per applied change naming link (reason, work_key), old text, new text and the audit file; decline a minor fix only with a written reason
- [x] T029 [US3] Lead: apply the merged manuscript fixes from T027 to docs/lab/paper/manuscript.md (and reference-list fixes); add a `wording_log` entry in the claim record of each cited link naming the manuscript line, old and new sentence and the audit file
- [x] T030 [P] [US3] Reviewer per claim with any `changes_counted` defect (independent of that claim's reader): re-read the cached full text of each affected link against the corrected record and write docs/lab/paper/evidence/literature/review-round14-CXX.json in the existing review format (reviewer, date, scope, method, full_text, links with identity, locator_checked, finding_accurate, verdict, directness, full_text, notes; reasons, argument_notes, claims, totals); skip when no claim has such a defect; where a reviewer rejects a reader's fix the lead reverts it to the reviewed text with a wording_log entry and notes the disagreement for the summary (spec FR-011)
- [x] T031 [US3] Lead: from docs/lab/paper run `python -I tools/integrate.py`; confirm no error and record counted total, per-claim counts and any reason whose countable count changed
- [x] T032 [US3] Lead: from docs/lab/paper run `python -I tools/build_sources.py --offline --pdf-dir C:/GIT/MidiGenesis/docs/lab/pdf`; confirm sources.json summary `counted_links_hash_verified == counted_links`
- [x] T033 [US3] Lead: write docs/lab/paper/archive/reread-audit/reread-summary.md: pin; per-claim and total table from `python -I docs/lab/paper/tools/reread_audit.py counts --markdown`; hash failures and resolution; every applied, adapted, obsolete and declined fix (declined with reason); every manuscript change with line, old and new text; round-14 outcomes; counted totals before (373) and after (from T031); links counted after the pin noted as out of scope

**Checkpoint**: US3 complete.

## Phase 5: User Story 4 - engineering opportunities (P3)

**Independent test**: each audit file has 0..3 opportunities, each with >= 1 work_key and locator (`check` rule 9).

- [x] T034 [US4] Lead: list all `engineering_opportunities` from the 20 audit files (title, claim, sources) in a section of docs/lab/paper/archive/reread-audit/reread-summary.md headed "Handed to RP-177", deduplicated by title, without acting on them

## Phase 6: Polish (lead)

- [x] T035 Update RP-176 in docs/lab/paper/ledger.json (status, evidence: the 20 audit files, reread-summary.md, regenerated register digest)
- [x] T036 Write specs/rp-176-reread-audit/status.md (state, outputs, checks: check --complete line, counted totals, hash verification, checklist counts, tasks done)
- [x] T037 Run `grep -c "\- \[ \]" specs/rp-176-reread-audit/checklists/*.md` and confirm 0 for every file

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005..T024 (parallel) -> T025 (only if a hash failed) -> T026 -> T027 -> T028 -> T029
-> T030 (only if any `changes_counted`) -> T031 -> T032 -> T033 -> T034 -> T035 -> T036 -> T037.
US1 and US2 are produced by the same reader tasks; US3 depends on both; US4 depends only on T026.

## Parallel examples

- T005-T024: launch the 20 readers in one batch, each with READER-BRIEF.md, its claim id and its task id.
- T030: one reviewer per affected claim in parallel (disjoint review-round14-CXX.json files).

## Implementation strategy

MVP = Phases 1-3 (a complete, validated audit with exact fixes). Phase 4 makes it land in the paper; Phase 5 feeds
RP-177; Phase 6 closes the feature.

## Phase 7: Convergence

- [x] T038 Add every manuscript change with its old and new sentence (merged list, line at the pin) to docs/lab/paper/archive/reread-audit/reread-summary.md per FR-013 (partial)
- [x] T039 Add a consolidated per-fix list (claim, reason, work_key, field, outcome) from audit/fixes-C01..C20.md to docs/lab/paper/archive/reread-audit/reread-summary.md per FR-013 (partial)
