# Research: MG-960

## R1. Where the check lives
- Decision: cmake -P script under tests/governance/r7/, registered in the existing r7 foreach.
- Rationale: CLAUDE.md "Tooling is C++ and CMake"; a Markdown structure check needs no compiled code; the r7 foreach
  already sets PASS/FAIL regular expressions.
- Alternatives: an mg_repo_check subcommand (needs a C++ build for a text check); Python (not allowed for tooling).

## R2. Verdict vocabulary
- Decision: pass, pending, different, deviation.
- Rationale: checklist section 4 uses identical / within tolerance / different per field; the row verdict adds pending
  (not yet proven) and deviation (M-4 applies, with its deviation-log row).
- Alternatives: pass/fail only (hides unproven rows as fail without the deviation link).

## R3. Planted minimums per row
- Decision: O1 4, O2 3, O3 10, O4 5, O5 per listed rule + per banned wording, O6 2, O7 4, O8 4, O9 per listed exit code.
- Rationale: counted from equivalence-checklist.md section 5.2 planted column.

## R4. Record identity sources
- Decision: consolidate the 5.3 declarations from each delivering spec's "Record identity" section and MG-907's default
  exclusions (`scripts_r6_sha256`, `driving_clean`).
- Rationale: rule 5.3 lists only fields declared before merge; the section copies, never adds.

## R5. Condition 10 and condition 5 tables
- Decision: copy each delivering feature's required/optional key table (with emitter citations) and raise map; the
  section adds nothing and flags gaps as open items.
- Rationale: classification belongs to the feature that reads the key, from the product emitter, never to the
  consolidator.

## R6. Registration safety
- Decision: the feature edits no file under scripts/experiments and no deviation-log or frozen file.
- Rationale: owner 2026-12-07 "dont touch the experiment regrestration".
