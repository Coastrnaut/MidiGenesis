# Research: Evidence C20-R2 (Phase 0)

## D1 Cache state

- Decision: both PDFs present in `docs/pdf/` (repro-mirdata-ismir2019.pdf, repro-six-replication-tismir2018.pdf);
  sha256 recomputed at implement.
- Rationale: standing lead decision (docs/pdf cache).

## D2 Which half of the reason a link supports

- Decision: each merged entailment names "confound" (differences in data, loader or setup changed or blocked a
  comparison) or "isolation" (a fixed shared interface removed such differences). mirdata is expected to show the
  confound (loader/data-copy variants changed metric values) and to propose, not test, a shared loader; Six et al. to
  show the confound in a replication.
- Rationale: the round-2 review rejected MARBLE as evidence of isolation; the same standard applies to new links.
- Alternatives: count only isolation evidence (would leave R2 at 2 and discard relevant measured confounds).

## D3 Directness

- Decision: both direct under the C20 rule (measured on music-computing instruments); Six et al.'s scout label
  "indirect" is overridden with a log line. MARBLE's round-2 "indirect" stays; the inconsistency is reported.

## D4 Conditional search

- Decision: only if fewer than 3 supporting links remain: at least 6 RP-115 queries (OpenAlex, Crossref), terms such as
  "shared evaluation framework same data comparison reimplementation differences", "benchmark harness fixed
  evaluation protocol ablation", "MIREX evaluation reproducibility implementation differences". A hit must be read in
  full text and verified like a scout candidate.
- Alternatives: always search (spends calls when the target is met).

## D5 Note revision

- Decision: `argument_note_revision` 3; note structure: (1) mir_eval and Musgrave carry isolation; (2) merged music
  links show the confound in MIR; (3) MARBLE only illustrates; (4) concession: fixed interface fixes its own choices
  and biases (mir_eval Sec 5; MARBLE Sec 5).

- Design-file refresh (2026-12-03): plan.md Target Platform refreshed to match delivery: the research worktree C:/GIT/MidiGenesis/.claude/worktrees/research-paper (branch research/paper).
