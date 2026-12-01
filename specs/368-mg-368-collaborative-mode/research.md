# Research: MG-368 Collaborative mode

Note: `docs/round3/research/mg-368-collaborative-mode.md`. Sources S682 (new) and S681 (MG-367).

## Decision 1: main is a protected branch; merge only by the person

- **Decision**: In a collaborative session only the person's explicit merge writes main, after every milestone is
  approved; the merge is compare-and-commit against the main version the person saw.
- **Rationale**: S682 (GitHub Docs, protected branches) describes protecting important branches by requiring approving
  reviews before a merge and by restricting who may push; a reviewer's request for changes blocks the merge. MidiGenesis
  applies the same pattern: agents may write only drafts (already enforced by the workspace service), and the merge needs
  the person's approval of every milestone.
- **Alternatives**: merging automatically when the last milestone is approved (rejected: a merge is its own decision in
  autocreator.md section 6, "merge explicitly").

## Decision 2: automation level per step

- **Decision**: staging onto the draft is automated for safe candidates; selection of milestones, held candidates and the
  merge are the person's.
- **Rationale**: S681 separates decision selection from action implementation; collaborative mode automates
  implementation on an isolated draft but not the canonical decision.

## Decision 3: "safe" means base equals draft head and the workspace checks pass

- **Decision**: a candidate is staged only when it was prepared against the current draft head; otherwise it is held.
- **Rationale**: compare-and-commit never rebases silently (MG-365 owns explicit rebases); this keeps the person's
  later draft edits from being overwritten.
- **Alternatives**: automatic rebase of disjoint changes (deferred to MG-365's explicit resolution path).
