# Research: MG-3002

1. **Reading of "invalid phrase"**
   - Decision: the refused word as written.
   - Alternatives: a whole statement (rejected: no diagnostic refuses a statement for a value set; much larger scope).
2. **Near instrument names**
   - Decision: keep `did you mean <name>?` exactly.
   - Rationale: src/mgl/fixits.cpp:87-91 reads that exact form to offer the machine fix; the suggested name is a valid
     value; tests/unit/test_mgl_arrangement.cpp:325 compares the hint exactly.
   - Alternatives: append the list after the suggestion (rejected: breaks the fix and the exact-hint test).
3. **Role case**
   - Decision: unchanged (lower case).
   - Rationale: the semantic check sees the stored lower-case role; the hint lists every role.
4. **Fix compatibility**
   - Decision: uppercase quotes are safe; `nearestName` and `findWord` compare without case.

## Built on 2026-12-31 (from commit 96e5dbcc2d, not yet compiled into a program)

- US2 (the word as written) is already in the product: MG-2695 quotes the written word in `enumOf` and in DEVELOPMENT. So
  T005 needed no change and T006 (new `mgl.parse.bad_enum` template) falls away; the new test guards both.
- The older commit also quoted the ROLE word as written, through a new field of the plan tree. That is against the
  assumption of the spec (the role stays in lower case) and was left out.
- The test also checks that the role line lists every role, not only that each listed role is accepted. It does not find
  an accepted enum word that is missing from its hint: those lists stand inside the parser.
- F3 is now a change of MG-2695's line in the parser.
