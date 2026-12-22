# Research: MG-1713
- Decision: change errorOutcome's text, not issuesOutcome. Rationale: validation errors carry distinct issue lines;
  only the single-message helper duplicated. No test or golden asserts the "(root):" line (searched tests/, fixtures).
- Decision: the hint is a server option, not a ws-only server fork. Rationale: one refusal path; default keeps the
  general server's text byte-identical. Alternative: post-process the text in the host (rejected: the host has no hook).
- Decision: AC-3 test runs the real host as a child process via mg_test_harness. Rationale: argument parsing lives in
  main(); registered only when the Qt host target exists.
