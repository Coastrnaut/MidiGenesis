# Research: No include loop between the arrange and analysis modules

## R1 Where the definitions go

- **Decision**: the theory module.
- **Rationale**: arrange and analysis both already include theory (3 and 9 files), so no new edge is recorded.
  `bandText` prints note names through `theory::midiPitchName`.
- **Alternatives considered**: core (would need a core-to-theory include or a second note-name function); copying the
  three functions into analysis (two definitions can drift apart).

## R2 How old names stay valid

- **Decision**: `using theory::RegisterBand;` and the same for the three functions, inside namespace `mg::arrange`.
- **Rationale**: the names then mean the same entity, so types mix freely and no caller changes.
- **Alternatives considered**: wrapper functions (extra code); editing every caller (about 30 places, no benefit).

## R3 Which check covers the acceptance text

- **Finding**: `governance.r8_dep_graph_fixture` builds a made-up project to test the changed-file tool. It never reads the
  module edges. `governance.r8_module_edges` compares the real includes with `module-edges.tsv`: an unrecorded edge fails,
  a row without an include only warns, so the row has to be deleted by hand.

## R4 Loops that remain

- The table marks direct pairs only. Pairs such as analysis and composer, or analysis and theory, stay marked. The longer
  path analysis, mgl, arrange, analysis is not marked by the table and is unchanged.
