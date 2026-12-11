# Research: RP-223 consolidation waves

## Decision 1: wave-1 selection
- Decision: 6 sources into 3 targets (T11 songwriter guide: prompt-kit README and test protocol, songs TRIAL; T9
  candidate studies: researchquestions; T5 experiments: p1 PLAN, v2 reproduction-C).
- First draft had 9; three were dropped after a whole-repository fixed-string search found readers the inventory
  missed: songs2/NOTES.md is named in include/midigenesis/arrange/register_planner.h (a code reader outside the
  inventory's code folders); round6/power-recheck.md is the report that docs/lab/round6/tools/power_recheck.py
  reproduces; v2/reproduction-plan.md is named as the owner of the hash-pinned reproduction-rules.md and in the
  registration file deviations.md, and the reproduction lane is live. They wait for a later wave or for engineering.
- Rationale: these are all research-owned "living" rows with action merge, code_readers 0 and no protected reason, and
  their targets have few sources, so a wave fully empties several small source groups. A fixed-string search of code
  folders found no reader of any path. The folders prompt-kit and songs have other files that code reads, but
  code there reads only `.mgl` files or named prompt files (prompt_kit.cpp names `0N-*.md`, not README or
  test-protocol), so the chosen `.md` files are safe.
- Alternatives: T4 or T8 sources (hundreds of rows; too large for a first wave); round6/e17-transition-variants README
  (its folder has a hash manifest in the allow-list; skipped); round6/paper-code-mismatches.md and rulings (allow-list
  or excluded); x06 checklist and round7 study draft (dated records in kept folders).

## Decision 2: where content goes in a target
- Decision: append one section per source at the end of the target.
- Rationale: code cites experiments.md X6 and pins the songwriter guide as a lab source by path; appending leaves every
  existing section and anchor unchanged.
- Alternatives: weaving content into existing sections (riskier; left to RP-224).

## Decision 3: link rewriting
- Decision: relative links inside copied content are rewritten for the target's folder; readers' links point to the
  target file with the new section anchor.
- Rationale: keeps 0 broken links (FR-009).

## Decision 4: readers not updated
- Decision: mentions in frozen or dated records, the allow-list kept folders (research-review-audit, round7, round8,
  process/cleanup-2026-12, paper/archive, literature evidence), engineering-owned files, specs and owner notes stay
  as they are and are listed in the record.
- Rationale: those files are records or not research's to edit; the pointer line in each source keeps old links
  useful.
