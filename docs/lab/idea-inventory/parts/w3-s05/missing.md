# Missing and partly done ideas: part w3-s05

Pin: f91f77541. Source folder: docs/lab/research-review-audit/agents-1210b/ (b13 to b17 and the b130 draw fixture).

## Workflow: export

- R-IDEA-10500 (missing): the evidence bundle writer refuses archives past the plain zip limit, so a long run's
  MIDI and records cannot be packed into one verifiable bundle. Needs zip64 or a split archive in mg_evidence.

## Workflow: recover

- R-IDEA-10502 (missing): no written rule says how a quiet-window entry that fails after a clean start is recorded
  (not_run with cause, no further attempt) or whether it counts toward the experiments-done verdict.
- R-IDEA-10521 (partly done): MG-1134 records per-window outcomes, but no report shows failed windows by stage and
  window order, so early-failure cascades between arms stay hidden.

## Workflow: generate

- R-IDEA-10522 (partly done): studio adherence measures brief following, but the study has no published check that
  its adherence features are computed by no generation tool, so it cannot serve as a tool-blind secondary outcome.

## Workflow: edit

- R-IDEA-10524 (partly done): the C05 claim now names CSyMR and ScoreSpeak, but ScoreSpeak's full text is unread, so
  the one music score-editing comparison found cannot be counted.

## Workflow: other (results backup and run scheduling)

- R-IDEA-10501 (missing): files over the 100 MB push limit have no stated route in the private results repository;
  one local exclude line is all that kept a 358 MB bundle from blocking every push.
- R-IDEA-10503 (missing): the 15-minute automatic results backup has no logged pause and restart for quiet windows.

## Workflow: other (research tracking and governance)

- R-IDEA-10516 (missing): the research ledger is still schema v1 with free-text status and no checkable close record
  (commit and file sha256) or MG links, and it sits under docs/ where it counts against the docs cap.
- R-IDEA-10517 (missing): no tool or test reads docs/lab/paper/ledger.json; ids, predecessors and evidence paths are
  checked by hand, and the 12-09 audit found four days of unrecorded work.
- R-IDEA-10518 (missing): MG entries that came from research name their source in free prose; a fixed
  "source: RP-NNN" form checked by mg_ledger lint would make hand-offs traceable both ways.
- R-IDEA-10519 (missing): research checklists lack the nine research items (frozen files with sha256, outcome-blind,
  holdout pruning, primary sources, no fabricated listening, paid cap, exploratory label, evidence per FR, hand-off).
- R-IDEA-10520 (missing): CLAUDE.md's research section still lists "specs" without saying MG specs, so a strict
  reading forbids research's own specs/rp-* folders.
