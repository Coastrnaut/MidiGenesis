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
