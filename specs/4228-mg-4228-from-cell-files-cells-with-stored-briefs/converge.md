# Outside converge: MG-4228

- date 2026-12-24
- commit fc642405e1
- batch batch-01
- outcome converged (0 gaps)

The author's converge table stays in tasks.md ("## Converge", read against ca46a299a6); its code line numbers still hold on
fc642405e1.

Entry point E: `midigenesis factory record from-cell --run RUN --cell N --song DIR [--pool POOL.json] [--sent-briefs FILE]`:
src/cli/main.cpp:3730-3735 -> src/cli/factory_cli.cpp:593 `runFactoryCommand` -> :361 `cmdRecord` -> :364 -> :328 `cmdFromCell`
(option :330, :340-342) -> :349 `factory::recordFromCell` (src/orchestration/factory_from_cell.cpp) ->
`readStoredBriefs` src/orchestration/factory_cells.cpp:68. Abbreviations: ffc = factory_from_cell.cpp,
cell = tests/cli/factory_from_cell.cmake, brief = tests/core_standalone/factory_sent_brief_check.cpp.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 | E -> ffc:186-200 list read, :202-208 `assembleContinuity` from the stored text | cli.factory_from_cell (cell:444, :452); tier_gate; Passed | n/a | no |
| FR-002 | E -> ffc:388-389 brief.txt saved and listed in the send files | cli.factory_from_cell (cell:462-465 bytes and send event); tier_gate; Passed | n/a | no |
| FR-003 | E -> ffc:289 header brief sha = stored; :330-334 source plan, file, sent_briefs_sha256, pool_brief_sha256, twist when not 0 | cli.factory_from_cell (cell:452-461; twist cell:518-522); tier_gate; Passed | n/a | no |
| FR-004 | E -> ffc:186 (`--sent-briefs` or `sent-briefs.json` beside the run), :190-191 hash vs plan | cli.factory_from_cell (named cell:444, beside cell:472, not found cell:443); tier_gate; Passed | "...the plan's list was not found (...); name it with --sent-briefs FILE"; yes (cell:443 words) | no |
| FR-005 | E -> ffc:190-191 (list hash), readStoredBriefs (brief hash, both named) | cli.factory_from_cell (cell:496, :500); core.factory_sent_brief; tier_gate; Passed | message names cell and both hashes; yes | no |
| FR-006 | E -> ffc:183-184 (plan without stored briefs), :187-189 (missing list), :196 (no entry) | cli.factory_from_cell (cell:526, :443, :502); tier_gate; Passed | "has no stored briefs; leave the option out", "has no entry for cell 1: use the run folder and the list as they were planned"; yes | no |
| FR-007 | E -> ffc:193 `readStoredBriefs(list, in.cell)` -> factory_cells.cpp:68 (`only`) | core.factory_sent_brief (brief:231, :240); tier_gate; Passed | n/a | no |
| FR-008 | E -> ffc:214-219 (request sha vs plan row and vs list's prompt_sha256) | cli.factory_from_cell (cell:502 `(user)`); tier_gate; Passed | "the re-assembled prompt differs from the plan (user)"; yes | no |
| FR-009 | every refusal returns before the writes; "nothing was written" | cli.factory_from_cell (`refuse_stored` cell:428-437: whole-tree hash before/after, no songs folder); tier_gate; Passed | "nothing was written"; yes | no |
| FR-010 | E -> ffc:330 branch only when stored; :388 only when stored | cli.factory_from_cell (cell:530 no new field, no brief.txt; MG-3771 header field checks cell:85-96 unchanged); tier_gate; Passed. Byte-for-byte across builds: T010 log mg4228-t010-699e55b8f9.log (outside the gate) | n/a | no |
| FR-011 | E: ffc has no sender or process start (read) | cli.factory_from_cell starts only midigenesis; no own assertion | n/a | no |
| FR-012 | n/a (doc only): docs/cli/README.md:3022, :3037-3052 | docs.jargon_check; docs,tier_fast,tier_gate; Passed | n/a | no |
| FR-013 | n/a (test data): cell:373-396 made-up CRLF briefs; brief:212 | n/a | n/a | no |
| FR-014 | E -> ffc:156-162 pool file sha vs plan's `pool_sha256` | cli.factory_from_cell (cell:486, :488); tier_gate; Passed | "...not the plan's ...; name the pool that the plan was made with (--pool FILE)"; yes | no |
| SC-001 | as FR-001, FR-003 | cli.factory_from_cell; tier_gate; Passed | n/a | no |
| SC-002 | as FR-002, FR-003 | cli.factory_from_cell; tier_gate; Passed | n/a | no |
| SC-003 | as FR-009 | cli.factory_from_cell; tier_gate; Passed | n/a | no |
| SC-004 | as FR-010 | cli.factory_from_cell; tier_gate; Passed (absence checks); byte comparison across builds in the T010 log | n/a | no |

## Gaps

None. Note: the cross-build byte comparison of SC-004 is by its nature a one-time log, not a gate test; the gate test
checks that a pool-brief cell gets no new field and no brief.txt, and the MG-3771 header checks still pass.
