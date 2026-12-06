# Research: MG-738

- Decision: the checker is C++ (an mg_core_tests program), not a `python -I` script. Rationale: owner rule 2026-12-04
  (tooling is C++/CMake; Python only for the experiment pipeline). Alternatives: Python checker as the R6 proposal
  said (rejected by the owner rule). Reversible lead decision.
- Decision: guide in `docs/cli/README.md`, cookbook in `docs/lab/reference/cli/cookbook-experiments.md`, no separate
  exit-codes page. Rationale: the README already holds the unified exit table checked by `core.r6_exit_table_unified`;
  non-standard docs live under docs/lab (RP-186). Alternatives: docs/cli/cookbook-experiments.md and
  docs/cli/exit-codes.md (proposal; would duplicate the table). Reversible.
- Decision: recipes are command lines inside fenced blocks, run as written by the test. Rationale: the reader copies
  exactly what the test ran (Pineau et al. 2021: complete, runnable procedures). Alternatives: separate script files
  referenced from the docs (the docs would then not show the procedure).
- Decision: lines that need a revision id use script mode (`studio run --script` with `$ref`) because ids are not known
  in advance. Rationale: a static line cannot name a fresh revision; script mode is the documented way.
- Decision: the provider fault grid uses `studio lab retry` on the existing mock scripts (ok, ratelimited, timeout,
  uncertain). Rationale: offline, labelled mock, 0 USD.
- Verified by hand on the Release build (2026-12-06): lab arm A0/A1, critic-ablation, plant/detect, rank on the R6
  songs folder, retry on four mock scripts, script mode with a lock refusal (exit 7) and an allowed edit plus restore,
  run --atomic then replay (outcome identical), album create/add-track/order/check on an imported song folder.
