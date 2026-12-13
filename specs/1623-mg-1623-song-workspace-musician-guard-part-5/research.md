# Research: Warn when the harmony changed under a prepared part

## R1 What exists

- `contextFindings(base, head, context)` (MG-1238, `src/workspace/stale_proposal.cpp`) lists changed chords, key, meter, form and
  notes per bar. `checkProposalContext` and `acceptWithContext` use it through the workspace service. No studio code calls
  any of them, so the person never sees the bars. Confirmed by a search of `src/`.
- `DevelopIdeaPanel::acceptProposal` compares revision tokens and shows `shell::staleMessage`, the same text for any change.

## R2 Where the base song comes from

- **Decision**: from the window that prepared the part. The proposal keeps its base; the register planner keeps its base; the
  composer session keeps a copy of the song at its base version; a restored session reads the saved change's parent version.
- **Rationale**: works with and without a song workspace and needs no new service call.
- **Alternatives considered**: `acceptWithContext` in the windows. It would move three commits from the document to the
  service directly and change how undo and autosave see them.

## R3 Which bars

- **Decision**: the declared bars of a scoped proposal; otherwise from the first to the last changed note.
- Key findings of MG-1238 start at bar 1, because an earlier key is inherited. Only bars of the part are named here.

## R4 Wording

- **Decision**: the existing refusal text is unchanged and one sentence is added: "The harmony under this part changed
  after it was prepared: chords bars 3; key bars 2-4." The list is written by the existing `describeFindings`.
