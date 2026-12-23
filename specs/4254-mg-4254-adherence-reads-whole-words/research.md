# Research: MG-4254

- **Decision**: a `reading` mark on the adherence brief, absent = 1, allowed 2..newest.
  **Rationale**: the same contract as the song brief's MG-3948 mark, so one rule for both and stored files keep bytes.
  **Alternatives**: read every brief with the newest reading (rejected: changes recorded results, against the lead's
  rule); a new schema version `midigenesis.brief/2` (rejected: one optional field does the same with no migration).
- **Decision**: typed texts (`adherence --prompt`, the studio adherence card) are new briefs, read with the newest.
  **Rationale**: they are written now, as `studio song create --brief` marks a new text (MG-3948 FR-006).
  **Alternatives**: mark only when the readings differ (as markNewBrief does) — not needed, no file is stored here, and
  the report names the reading either way.
- **Decision**: the note reuses `ai::earlierReadingDifferences` and the wording of `composer::readingNote`.
  **Rationale**: one wording for the same fact across the program.
- **Decision**: refusals use the existing code `adherence.brief.value`. **Rationale**: no new public code.
- **Who reads the adherence reader** (base ac0b4c1225): `adherence` CLI, MCP `evaluate.adherence`, the shell
  adherence card (studio Compose page), `studio adherence`, `studio auto`, the autonomy loop spec, `studio song`
  (sidecar only), `studio lab attributes` (sidecar only). Recorded evidence: e02 and e56 use sidecars, e57 has no brief,
  so none changes. Existing tests that type a prompt: tests/cli/adherence_unmeasured.cmake, tests/scripts/
  adherence_cli_check.cpp, tests/gui/test_failure_class_card.cpp (card and CLI move together), tests/cmake/
  score_check.cmake, tests/cli/repeated_option_rule.cmake; their texts hold no word inside another word, so their
  expectations stay (checked again in the targeted run).
