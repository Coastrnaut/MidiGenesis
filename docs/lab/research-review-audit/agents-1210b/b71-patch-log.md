# b71: patch log for the pre-result entries of b44 (2026-12-10)

Doc-only research agent, research/paper. Applied the pre-result entries of
`agents-1210b/b44-manuscript-patch-queue.md` that wait on no merge, number, decision or ruling. Nothing was built, run,
sent or committed. Outcome-blind: no RC1 or post-RC1 value was inserted. No frozen or registered file was edited
(deviations.md, v2/*, frozen.json, multiplicity_registry.json, experiments-r6.md, preregistration.json, protocols,
tools/**, scripts/** untouched).

Method: each old text was checked to occur exactly once (CRLF normalised to LF; for JSON, exactly once inside the named
live field, never in `wording_log` or `revised_claim_before_*` history strings), then replaced. Line endings kept:
manuscript.md and C18.json CRLF; technical-report.md, experiments.md, argument-nodes/C18.md and C05.json LF. JSON files
were edited structurally and written back with the file's own format (round-trip of the unedited files was byte
identical before editing). Q70 and Q72 paragraphs rewrapped as b44 Block 6 asks, words unchanged.

## Counts

- Pre-result entries in b44: 66 (Q01-Q58, Q58b, Q67-Q73).
- **Applied: 42.** Manuscript 20 (Q12-Q15, Q17, Q18, Q20-Q23, Q25, Q28, Q29, Q33-Q37, Q42, Q67); technical-report 8
  (Q57, Q58, Q68-Q73); experiments.md 1 (Q58b); argument-nodes/C18.md 1 (Q56); C05.json 11 (Q43-Q53); C18.json 1 (Q54).
- **Skipped: 24.** Waiting on a merge or number (PRE-1..PRE-4): 9 (Q01-Q09). Depending on a skipped entry per b44's
  Dependency column: 14 (Q10, Q11, Q16, Q19, Q26, Q27, Q30, Q31, Q32, Q39, Q40, Q41 need Q01; Q24 needs Q08; Q38 needs
  Q09). Regeneration step, not a text patch: 1 (Q55).
- Post-result and conditional entries Q59-Q66: not in scope, not touched (Q66: the 400 USD primary is not decided in
  rulings-2026-12-10.md, so the "see Q66" entries were applied as written).
- Old text missing or not unique: 0. Conflicts between entries applied here: 0 (Q67 and Q24 touch different lines of
  Slot E; Q57 and Q72 touch different lines of technical-report Section 7.2; Q70 then Q71 in order).

## Log

| Q | File | Result | Note |
|---|---|---|---|
| Q01 | manuscript.md | skipped | waits on PRE-1 (deviation items 43-45 not on research/paper; deviations.md stops at item 41 and is frozen for this agent) and PRE-2 (protocol O item number) |
| Q02 | manuscript.md | skipped | waits on PRE-1 (rows 42-46 cite items not on research/paper) |
| Q03 | manuscript.md | skipped | waits on PRE-3 (E31/E52 item numbers <n1>-<n4>) and Q02 |
| Q04 | manuscript.md | skipped | waits on PRE-1/PRE-3 (value <last>) |
| Q05 | manuscript.md | skipped | waits on PRE-1, PRE-3 and Q01 |
| Q06 | manuscript.md | skipped | waits on PRE-1 (item 46) |
| Q07 | manuscript.md | skipped | waits on PRE-1 (item 45) and Q01 |
| Q08 | manuscript.md | skipped | depends on Q06 (its Slot E pointer), which waits on PRE-1 |
| Q09 | manuscript.md | skipped | waits on PRE-4 (CS-12 row not in candidate-studies.md) |
| Q10 | manuscript.md | skipped | depends on Q01 (cites Section 6.4, not yet created) |
| Q11 | manuscript.md | skipped | depends on Q01 |
| Q12 | manuscript.md | applied | once |
| Q13 | manuscript.md | applied | once (two-line old text as in b7 M4) |
| Q14 | manuscript.md | applied | once |
| Q15 | manuscript.md | applied | once (two-line old text as in b7 M6) |
| Q16 | manuscript.md | skipped | depends on Q01 |
| Q17 | manuscript.md | applied | once |
| Q18 | manuscript.md | applied | once |
| Q19 | manuscript.md | skipped | depends on Q01 |
| Q20 | manuscript.md | applied | once; trailing space kept (figure width) |
| Q21 | manuscript.md | applied | once |
| Q22 | manuscript.md | applied | once |
| Q23 | manuscript.md | applied | once |
| Q24 | manuscript.md | skipped | depends on Q08 (Slot H text it points to), skipped |
| Q25 | manuscript.md | applied | once |
| Q26 | manuscript.md | skipped | depends on Q01 |
| Q27 | manuscript.md | skipped | depends on Q01 |
| Q28 | manuscript.md | applied | once |
| Q29 | manuscript.md | applied | once |
| Q30 | manuscript.md | skipped | depends on Q01 |
| Q31 | manuscript.md | skipped | depends on Q01 |
| Q32 | manuscript.md | skipped | depends on Q01 |
| Q33 | manuscript.md | applied | once (two-line old text as in b7 M30) |
| Q34 | manuscript.md | applied | once; K5 ruled in rulings §53 (scope C18-R2 and shared-bible comparison); b38 text already within that scope, applied as source |
| Q35 | manuscript.md | applied | once |
| Q36 | manuscript.md | applied | once; its "(below)" points to Q37's text |
| Q37 | manuscript.md | applied | once; b44 lists no Q01 dependency, but the new text ends "(Section 6.4)", a forward reference that resolves only when Q01 lands. Flag for the pass |
| Q38 | manuscript.md | skipped | depends on Q09 (CS-12 named) |
| Q39 | manuscript.md | skipped | depends on Q01 |
| Q40 | manuscript.md | skipped | depends on Q01 |
| Q41 | manuscript.md | skipped | depends on Q01 |
| Q42 | manuscript.md | applied | once |
| Q43 | evidence/literature/C05.json | applied | `revised_claim` live field only |
| Q44 | C05.json | applied | `reasons[C05-R1].note` |
| Q45 | C05.json | applied | `reasons[C05-R1].argument_note` live field only |
| Q46 | C05.json | applied | `reasons[C05-R2].argument_note` live field only |
| Q47 | C05.json | applied | `reasons[C05-R4].argument_note` live field only |
| Q48 | C05.json | applied | `counterargument` live field only |
| Q49 | C05.json | applied | `gaps`, both replacements, live field only |
| Q50 | C05.json | applied | CSyMR link (`doi:10.1145/3805712.3809923`) `limitations` |
| Q51 | C05.json | applied | ScoreSpeak contrary entry appended to `reasons[C05-R2].contrary` (W7165984335 absent before) |
| Q52 | C05.json | applied | AB-01 and AB-02 appended to `review_response` |
| Q53 | C05.json | applied | b17 3.3 line appended to `wording_log` |
| Q54 | evidence/literature/C18.json | applied | `revised_claim` live field only, with the K5 scope of rulings §53: "...so C18's coherence contrast (C18-R2) and its shared-bible comparison were not evaluated in RC1; the duplicate guard (C18-R4) keeps RC1 E32 as its route (an LLM-planned arm needs a provider cap; RQ19 deferred)." (replaces b38's unscoped "so C18 was not evaluated in RC1"); `wording_log` line appended with the old text, dated 2026-12-10 |
| Q55 | assertionoutline.md, SOURCES.md | skipped | generated files; PRE-5 regeneration (`integrate.py`, `build_sources.py --offline`) is a tool run, not a text patch, and was not run by this agent. **Owed before any merge**: the outline and SOURCES.md are now stale against C05.json and C18.json |
| Q56 | argument-nodes/C18.md | applied | once, with the K5 scope of rulings §53: "- **Experiments:** No experiment tests C18's coherence contrast (C18-R2) or its shared-bible comparison: RC1 E31 ran the offline album arms, but its primary and its B vs C comparison have no source on the frozen build (rulings §42). The duplicate guard (C18-R4) keeps RC1 E32 as its route (rulings §53); RQ19 deferred." The rest of the line (X6 sentence) unchanged |
| Q57 | technical-report.md | applied | once |
| Q58 | technical-report.md | applied | once |
| Q58b | experiments.md | applied | once |
| Q67 | manuscript.md | applied | once (CRLF) |
| Q68 | technical-report.md | applied | once |
| Q69 | technical-report.md | applied | once |
| Q70 | technical-report.md | applied | once; paragraph rewrapped, words unchanged |
| Q71 | technical-report.md | applied | once (after Q70) |
| Q72 | technical-report.md | applied | once; paragraph rewrapped, words unchanged |
| Q73 | technical-report.md | applied | once |

## Follow-ups for the research lead

1. PRE-5: run `docs/lab/paper/tools/integrate.py` and `build_sources.py --offline` once, then check the C05 and C18
   outline lines named in Q55.
2. PRE-6: governance/docs ctest through the build token on the merged result before any merge request (C05/C18 outputs
   and the manuscript are governed).
3. Remaining 23 text entries (Q01-Q11, Q16, Q19, Q24, Q26, Q27, Q30-Q32, Q38-Q41) apply in one pass once PRE-1..PRE-4
   are done; their old texts were not touched by this pass (none of the applied entries edits their lines).
4. Q37 carries a forward reference to Section 6.4 until Q01 is applied.
