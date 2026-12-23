# Research: MG-4274

Read on main at 496b67fb6a. The places come from the research session's pages `engine-swap-in-results.md` and `false-success-mcp.md`
(branch research/paper); each was looked up again, because the line numbers there are older.

## Decision 1: read the rows, not the warning text

- **Decision**: build the list from the compiler's fallback rows (`FamilyCounts::fallbacks`) and from `ComposeReport::fallbacks`. Add to a row
  what is missing: the bars and the reason text.
- **Rationale**: the rows are made in the same line of code as the warning, so they cannot differ from it, and no text has to be cut apart.
- **Alternatives considered**: reading the warning text (breaks with every change of words); passing on all warnings (an answer without a swap
  would change, and other warnings are not false success).

## Decision 2: the field is absent without a swap

- **Decision**: one writer adds `engine_swaps` only when the list is not empty.
- **Rationale**: old answers and records stay byte for byte the same. The fields `heard` and `flags` do the same.
- **Alternatives considered**: always an empty list (changes every answer and record).

## Decision 3: an edit owns only the bars it wrote

- **Decision**: `regenerate_phrase` compiles the whole plan again and copies some bars. Only the swaps in these bars are kept, cut to them. A
  later step of the same edit writes over the entry of an earlier one.
- **Rationale**: else an edit of the lead would report the bass.
- **Alternatives considered**: all swaps of the internal compile (names parts the edit never touched).

## Decision 4: the evolution takes swaps along

- **Decision**: a crossing takes each section with its notes and its swaps from the same parent. The change "write this part again" runs the
  named engine itself, without a replacement, so it removes the swap in its section. Other changes keep it.
- **Rationale**: the list then always describes the notes that are there.
- **Alternatives considered**: marking only the first batch (wrong after the first crossing).

## Decision 5: what is saved in a song stays

- **Decision**: the song's own text `engine.<track>` keeps the asked engine. The report's `engines` names the one that played.
- **Rationale**: the text is part of the hash of a saved song. A change needs a ruling of the research session. The report is not saved.
- **Alternatives considered**: changing the text, or adding a second one (both change the hash of new songs with a swap). Reported as open.

## Decision 6: which places are real

| Place | Finding |
| --- | --- |
| tools that compile or edit | real: open_project, create_song, revise_song, commit_song, candidate.create, edit.preview, edit.apply, generator.apply, rhythm.apply, mgl.compile_candidate (it gave a number of warnings only) |
| generator.apply with `context` | not affected: this way runs the named engine directly and gives an error when it cannot |
| arrangement.apply, harmony.apply, melody.apply_motif | not affected: they let no engine write notes |
| best of n (`studio auto run`) | real |
| the search tool (`evolve.search`) | real; its own file, not evolution.cpp |
| evolution.cpp | real in the first batch; the change "write again" runs the engine directly and is not affected |
| comparative_benchmark.cpp | real for the arms A0 and A3; the compile calls (A1, A2 and the model arms) turn the replacement off and are not affected |
| lab_commands.cpp | real |
| song.cpp, the report's `engines` | real |

## Decision 7: pinned files

- The committed benchmark report is checked by its cells' note hash, outcome values and number of evaluations. None of them changes, and the
  report is written again from itself without the new field, so its bytes stay.
- None of the 60 presets has a swap at the seeds 1 and 2026 (run with the shared build of 9ad061f557). The pinned songs of the presets stay.
- The list of tool descriptions (`tools.catalog.txt`) holds a hash for each tool, with its answer description. The eleven tools with the new field
  change there. It is renewed with `cmake/goldens_update.cmake`, class `mcp`, as for every earlier change of a tool; that needs a build.
