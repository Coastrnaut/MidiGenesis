# Research: Evidence C20-R3 (Phase 0)

## D1 Candidate identity and version

- Decision: identity via OpenAlex (arXiv 1306.1461) plus one OpenAlex title search for a peer-reviewed version; if an
  open-access published version of the same study exists, key by it and state the read version; else keep
  `arxiv:1306.1461` with `version: "preprint"`.
- Rationale: matrix convention keys by published identifier; counting a preprint is the re-reviewer's call.

## D2 Entailment for a benchmark-fault study

- Decision: the entailment must say which hypothesis the negative finding removed (that results on the faulty
  benchmark are comparable and rank systems reliably), using the locator's figures (accuracy drops, changed ranking).
- Rationale: R3 is about delimiting hypotheses; a fault report alone would not entail it.

## D3 Contrary search design

- Decision: at least 6 queries over OpenAlex and Crossref, logged with hit counts, for evidence that negative results
  failed to narrow beliefs: e.g. "negative results ignored citations replication failure continued citation",
  "failed replication citation persistence", "retracted or refuted findings continue to be cited", "benchmark negative
  result not adopted", "null results publication bias computer science", "reproducibility crisis machine learning
  negative results impact". Top hits screened by title/abstract; plausible contrary works read in full.
- Rationale: the note's "no contrary study" needs a logged search (lead rule for any closure claim); RP-157 will probe.
- Alternatives: remove the sentence without searching (loses an honest negative-search statement).

## D4 Classification of publication-bias evidence

- Decision: frequency evidence (negative results published less) is context, conceded in the note only if read; not a
  contrary entry. Evidence that refuted findings kept being cited as if valid is contrary (negative findings did not
  delimit in practice).

## D5 Note revision

- Decision: `argument_note_revision` 2; note names the three counted studies plus Sturm (if merged, provisional),
  states the hypotheses they removed, reports the contrary search outcome, and concedes publication bias and
  benchmark-bound scope.

- Design-file refresh (2026-12-03): plan.md Target Platform refreshed to match delivery: the research worktree C:/GIT/MidiGenesis/.claude/worktrees/research-paper (branch research/paper).
